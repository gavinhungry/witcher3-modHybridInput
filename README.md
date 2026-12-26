Hybrid Input
============

Hybrid Input lets you move with the left stick while turning the camera
with a mouse, trackpad or gyro in The Witcher 3. Xbox button prompts
stay on screen as you look around, and targeting and riding still work
as they do with a controller.

In menus, move the mouse to show the cursor and use the controller to
hide it. Keyboard keys and the mouse back and forward buttons can still
switch menu prompts to keyboard and mouse icons.

When locked onto an enemy, use the right stick to switch targets.

The mod uses XInput by default for **all gamepads**. On Steam Controllers,
this prevents duplicate stick movement and lets Steam Input handle
remapping, deadzones and response curves. You can keep both sticks set to
**Joystick**. The DLL patches the game in memory only. It doesn't modify
`witcher3.exe` on disk.

Installation
------------

These instructions are for The Witcher 3 (Remastered / 5.x) on Windows
with DirectX 12.

1. **[Download the latest release](../../releases/latest)**. Under
   **Assets**, choose `HybridInput-vX.Y.Z.zip`, not a source archive.
2. Open `bin\x64_dx12\` in the game folder. If it already contains a
   `dinput8.dll` from another mod or an ASI loader, **don't overwrite
   it**. The two DLLs conflict.
3. Extract the ZIP into your Witcher 3 installation folder so its `bin`
   and `mods` folders merge with the game's folders. `dinput8.dll` should
   end up next to `bin\x64_dx12\witcher3.exe`.
4. If you use Steam Input, set the right trackpad, gyro or both to
   **Mouse**. Set the rest of the controller to **Xbox Gamepad**.
5. Launch the game in DirectX 12 mode. The game compiles the scripts
   automatically. You don't need to edit `LockControlScheme`.

Building from source? See the [packaging instructions](docs/README.md#packaging-and-releases).

Configuration
-------------

To let the game choose its usual controller input method, set
`ForceXInput=0` in `hybridinput.ini` and restart the game. This keeps
simultaneous mouse and controller input enabled.

See [native settings](docs/README.md#native-settings) for mouse input
and logging options, and [script settings](docs/README.md#script-settings)
for menu prompts and cursor behavior.

Uninstallation
--------------

Close the game and delete `mods/modHybridInput`. From `bin\x64_dx12\`,
remove this mod's `dinput8.dll`, `hybridinput.ini` and `hybridinput.log`
(if present).
