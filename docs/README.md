Hybrid Input development
========================

Building the DLL
----------------

On Linux or WSL, install Make, `curl`, `sha256sum`, `tar`, `gzip` and
the mingw-w64 C and C++ compilers for 64-bit Windows. From the
repository root, run:

```sh
make -C native
```

The first build downloads [MinHook](https://github.com/TsudaKageyu/minhook)
at the commit pinned in `native/Makefile`, checks the archive's SHA-256
before extracting it and caches the source in `native/build/deps/minhook/`.
Subsequent builds work offline.

- `make -C native clean` removes build outputs but keeps the cache.
- `make -C native distclean` removes the entire build directory.

To use a specific toolchain, include the trailing slash on its `bin/` path:

```sh
make -C native TOOLCHAIN=/path/to/llvm-mingw/bin/
```

The build produces `native/build/dinput8.dll` and
`native/build/MinHook-LICENSE.txt`. Include the license whenever you
distribute the DLL.

Packaging and releases
----------------------

Install `zip` alongside the build tools above. From the repository root,
run `make -C native dist` to build the DLL and package it with the INI,
scripts and MinHook license. Install `dist/HybridInput-dev.zip` using
the [installation instructions](../README.md#installation)
starting at step 2.

For a versioned archive, run `make -C native dist VERSION=v1.0.0`.
Git ignores `dist/`, and both clean targets leave packaged ZIPs there.

To publish manually, draft a new release on GitHub. Select or create
the matching tag (e.g. `v1.0.0`) at the commit you built, attach
`dist/HybridInput-v1.0.0.zip`, add release notes and publish.

Native settings
---------------

Edit `hybridinput.ini` next to `dinput8.dll`, then restart the game.

| Setting | Default | Effect |
| ------- | ------- | ------ |
| `Enabled` | `1` | Enable the native fixes. |
| `ForceXInput` | `1` | Select XInput for all gamepads. Set to `0` to let the game choose. |
| `Log` | `1` | Write startup messages to `hybridinput.log` next to the DLL, replacing the previous log. |
| `KeepGamepadKeys` | `MouseX,MouseY,MouseWheel` | Keep gamepad mode for these inputs. Accepts the listed names, `MouseZ` (wheel) or numeric `EInputKey` values such as `0xE4`. |
| `KeepGamepadWindowMs` | `250` | How long after a gamepad event to keep gamepad mode for those inputs. `0` removes the time limit and can cause menu cursor flicker. |

The DLL and scripts have independent switches. `Enabled=0` disables both
native fixes but leaves logging and the scripts alone. To disable just
the script overrides, set `HybridInput_Enabled` to `false` in the
[script settings](#script-settings).

Native mouse camera fix
-----------------------

The game resets all input actions when it detects a device change.
Holding a stick and moving the mouse can trigger two resets per frame,
wiping the mouse camera input. By default, if the game is in gamepad
mode and received a gamepad event in the last 250 ms, the DLL keeps
mouse movement and scrolling from switching modes. After that window,
mouse input can switch modes normally. See
[the reverse-engineering notes](NOTES.md) for the details.

With `Log=1`, look for `InputManager::ProcessInput: MH_EnableHook: MH_OK` in
`hybridinput.log` to confirm the camera hook was enabled.

Steam Controller and XInput
---------------------------

The Steam DX12 executable imports `DINPUT8.dll` at startup. With
`Enabled=1` and `ForceXInput=1` (the defaults), the proxy changes the
gamepad backend selection in memory before the game initializes its
controller reader. This affects all gamepads. The game still initializes
GameInput, but selects its XInput reader instead. `ForceDisablePad` still
skips both readers.

The DLL matches the GameInput check through the XInput allocation,
including the branch displacement. It changes only the conditional
jump to an unconditional jump. An already patched branch is left alone,
so disabling the option won't undo a prior on-disk patch. Missing,
ambiguous or unexpected code skips this fix independently of the camera
hook. Check `hybridinput.log` for `ForceXInput` at startup.

To verify with an unmodified executable, temporarily map the right
stick's **Output** to **Left Joystick** in Steam Input. In free
exploration, moving only the right stick should move Geralt without
turning the camera. Restore **Right Joystick**, check that horizontal
inversion and a large inner deadzone take effect, then restore your
usual layout. Confirm mouse aiming still works while walking.

Script settings
---------------

Edit `mods/modHybridInput/content/scripts/local/hybridInputSettings.ws`,
then restart the game.

| Function                             | Default | Effect                        |
| ------------------------------------ | ------- | ----------------------------- |
| `HybridInput_Enabled`                | `true`  | Enable script overrides.      |
| `HybridInput_LockFlashControlScheme` | `false` | Lock gamepad prompts in Flash. |
| `HybridInput_KeepMenuCursor`         | `true`  | Show the cursor on mouse use. |

With `HybridInput_LockFlashControlScheme` off, pressing a keyboard key
or a mouse back/forward button switches menu prompts to keyboard/mouse.
Turning it on prevents that switch but disables some mouse interactions,
such as clicking inventory tabs.

With `HybridInput_KeepMenuCursor` on, menus that request a cursor show it
while the last device is `keyboardmouse`. Turning it off always hides
the menu cursor while the script overrides are enabled.

Script overrides
----------------

In 5.x, `LockControlScheme` uses `1` for gamepad and `2` for
keyboard/mouse, the opposite of older guides.

The engine functions `LastUsedGamepad()` and `LastUsedPCInput()` can't be
overridden: the game only allows that for mods installed through mod.io.
Instead, the mod patches the script functions that use the device state:

| File                     | Overrides                                |
| ------------------------ | ---------------------------------------- |
| `hybridInputDevice.ws`   | `CInputManager.GetLastUsedGamepadType`   |
|                          | `CR4GuiManager.GetLockedControlScheme`   |
| `hybridInputUi.ws`       | `SetControllerType`                      |
|                          | `CR4ScriptedHud.UpdateInputDevice`       |
|                          | `UpdateControlSchemeLock`                |
|                          | `CR4TutorialSystem.OnInputDeviceChanged` |
| `hybridInputCursor.ws`   | `CR4OverlayPopup.UpdateCursorVisibility` |
| `hybridInputGameplay.ws` | `CR4Player.IsPCModeEnabled`              |

- **Device:** Always reports `IDT_Xbox1` and returns `LCS_None` for the
  control scheme lock, overriding `hidden.ini` so device-change updates
  and the cursor keep working.
- **UI:** `SetControllerType` forces gamepad prompts on `CR4MenuBase`,
  `CR4PopupBase` and `CR4HudModuleBase`, including the hint bar.
  `UpdateInputDevice` does the same for the HUD root. When
  `HybridInput_LockFlashControlScheme` is on, `UpdateControlSchemeLock`
  sends `LCS_Gamepad` to Flash on `CR4MenuBase`, `CR4PopupBase` and
  `CR4ScriptedHud`. `OnInputDeviceChanged` stops open tutorials from
  reloading with keyboard prompts.
- **Cursor:** With `HybridInput_KeepMenuCursor` on, checks the real device
  name and `m_cursorRequested` but ignores `m_cursorHidden`.
- **Gameplay:** `IsPCModeEnabled` always returns false so targeting,
  lock-on switching and vehicles stay controller-style.

Limitations and behavior
------------------------

- Gameplay checks that call `LastUsedPCInput()` directly (sprint, horse
  call, alternate sign casting) aren't patched. They mostly run on a
  controller button press, when the engine already reports a gamepad.
- While locked onto a target, switching targets reads the right stick,
  so the mouse won't switch targets.
- **Unconfirmed:** Tutorial text, glossary entries and some item info
  may show keyboard icons if the mouse was the last device used when
  `localizedContent.ws` built the text.
