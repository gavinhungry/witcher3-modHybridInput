# Reverse-engineering notes (witcher3.exe 5.x, Steam, DX12)

Image base `0x140000000`. Addresses below are virtual addresses in that
build. The DLL locates functions by byte signature, not by address.

## CName

`CName` hash: FNV-1a 32 over the ASCII bytes **including** the
terminating NUL. Globals are initialised from the hash
(`mov edx, <hash>; lea rcx, [global]; call 0x1426b58d0`).

| Global        | Name                   |
| ------------- | ---------------------- |
| `0x145c7770c` | `GI_MouseDampX`        |
| `0x145c77964` | `GI_MouseDampY`        |
| `0x145c76efc` | `GI_AxisLeftX`         |
| `0x145c76e44` | `GI_AxisLeftY`         |
| `0x145c05b3c` | `OnInputDeviceChanged` |
| `0x145c05bc4` | `keyboardmouse`        |
| `0x145c05b60` | `FakeAxisInput`        |
| `0x145c77270` | `Exploration`          |

## Input pipeline

```
Engine::ProcessInput            0x1423285f0  (engine input object)
  devMgr->Update(buffer)        vtable+0x18 -> 0x141e66b90
    for each device: device->Update(buffer)  (vtable+0x08)
      last device that added events -> devMgr+0x49c (device name CName)
  key state bookkeeping
  for listener in listeners[+0x914 .. count +0x91c], last to first:
      if listener->Process(buffer) (vtable+0x00) returns true: stop
```

Buffered event (20 bytes): `{ int key; int action; float value; int; int }`.
`action`: 1 press, 2 release, 3 axis. The buffer is `{ data*, uint32 size, uint32 cap }`.

### CInputDeviceManagerWin32 (vtable `0x143824468`)

- `+0x18` Update (`0x141e66b90`): if the `+0x4a0` reset flag is set,
  calls every device's reset (vtable+0x10) first.
- `+0x28` RequestReset (`0x141e66b70`): sets `+0x4a0 = 1`.
- `+0x30` GetLastDeviceName (`0x141e65d60`): returns `+0x49c`.
- Devices: array at `+0x490`, count `+0x498`.

### CInputDeviceMouseRawInput (vtable `0x1438247c0`, raw-input vtable `0x1438247f8`)

- Raw input handler (`0x141e6e330`) accumulates deltas into `+0x40` (X),
  `+0x44` (Y) and wheel into `+0x48`. No filtering.
- Update (`0x141e6e990`): if `+0x58` (reset) is set, emits releases and
  zero axis events and clears state; otherwise emits button events and
  `IK_MouseX/Y/Z` axis events from the accumulators, then zeroes them.
- Reset (vtable+0x10, `0x141e6e6b0`): sets `+0x58 = 1`.

### CInputManager (primary vtable `0x14399ac48`)

- Listener sub-object at `+0x58` (vtable `0x14399ac28`); its slot 0 is
  `ProcessInput` (`0x14240c240`). Always returns false.
- `+0x15c` last input type: 0 pad, 1 keyboard, 2 mouse, 3 none.
  Set per event in `ProcessInput` from the key code:
  - pad: `0x88..0x9b`, `0xff..0x10f`
  - mouse: `1..3`, `0xc1..0xc5`, `0xe4..0xe7`
  - keyboard: letters, digits, common keys
  - not written for other keys
- `+0x160` last device name. When type or name changes, calls
  `0x142409fd0` and raises the `OnInputDeviceChanged` script event.
- Mouse/gyro/Joy-Con axes (`0xe4`, `0xe5`, `0x109..0x10c`) with
  action 3 only update bindings to `GI_MouseDampX/Y`, scaled by
  sensitivity and invert settings.
- Script natives: `LastUsedGamepad` `0x1424065f0` (type == 0, or global
  flag `0x14515ada8`), `LastUsedPCInput` `0x142406620` (type 1 or 2),
  `GetLastUsedDeviceName` `0x142405c70` (from the device manager).
- `GetActionValue` (`0x14240ed60`): special case for `GI_AxisLeftX/Y`
  when the type is PC (keyboard movement).

- `0x142409fd0` resets every action with a non-zero value to 0. It's
  called from `ProcessInput` whenever the last input type or device changes.

## Why the controller "wins" (confirmed by the diagnostic DLL)

There's a single engine listener (vtable RVA `0x36EADC0`). It calls
`CInputManager::ProcessInput` once per event. The device order in a frame
is mouse first, then pad. With the stick held and the mouse moving:

1. Mouse X event: type pad -> PC, so actions reset, then `GI_MouseDampX` is set.
2. Mouse Y event: `GI_MouseDampY` is set.
3. Pad event: type PC -> pad, so actions reset again (mouse values lost),
   then the stick action is set.

The mouse events reach `ProcessInput` intact; the per-event type flip and
action reset is what discards them. `OnInputDeviceChanged` also fires
twice per frame. The device name stays `steampad`, because the pad is the
last device in the list that produces events.

A camera input routine (`0x141e025ca`) reads `GI_MouseDampX/Y` through an
inlined `GetActionValue` with no type check (only `GI_AxisLeftX/Y` are
special-cased). With the fix in place, mouse movement turns the camera
while the stick moves Geralt, as confirmed in-game.

## Mouse camera fix

Hook `ProcessInput`. If the type is pad and the event contains only keys
from `KeepGamepadKeys` (mouse axes and wheel by default), set the type
to keyboard (1) before calling the original and back to pad (0) after.
Mouse types are normalised to 1 inside `ProcessInput`, so no change is
detected and nothing is reset.

This only applies while the pad is in use: a pad event must have arrived
within `KeepGamepadWindowMs` (default 250 ms). A held stick sends an
event every frame. Setting the window to `0` removes the time limit
and can make the menu cursor flicker, probably because engine-side
cursor handling hides it while the type is pad.

## XInput backend selection

The game checks the GameInput pointer at `[rdi+0x4b0]` before allocating
the controller reader. If the pointer is null, a short `JE` skips the
GameInput reader and jumps to the XInput fallback.

`ForceXInput()` in `native/src/main.cpp` matches this check through the
XInput allocation in `.text`. At offset `+19` from the match, it changes
`74 37` (`JE`) to `EB 37` (`JMP`) in memory. The displacement stays
`0x37`, so the target is still `+76` (`19 + 2 + 0x37`). This selects
the XInput reader without disabling GameInput initialization.

The signature leaves the branch opcode and relative call addresses
variable. The DLL requires a unique match, treats `EB` as already
patched and skips any opcode other than `74`. The camera hook uses
a separate signature and can still install if this check fails.
