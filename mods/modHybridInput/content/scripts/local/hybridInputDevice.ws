/***********************************************************************/
/** Hybrid Input - device type
/** LastUsedGamepad()/LastUsedPCInput() are native and can only be
/** wrapped by mod.io mods, so instead we patch the script functions that
/** feed device state to the UI and gameplay (see the other files).
/***********************************************************************/

// The engine's real last-used device, unaffected by this mod.
function HybridInput_RealDeviceIsMouse() : bool
{
	return theInput.GetLastUsedDeviceName() == 'keyboardmouse';
}

@wrapMethod(CInputManager)
function GetLastUsedGamepadType() : EInputDeviceType
{
	var result : EInputDeviceType;

	result = wrappedMethod();
	if ( HybridInput_Enabled() )
		return IDT_Xbox1;
	return result;
}

// Overrides LockControlScheme from the user settings so a stale value
// (e.g. the old "2", which now means keyboard/mouse) can't lock the UI
// to the wrong scheme. Always LCS_None so CInputManager.OnInputDeviceChanged
// keeps running (it drives the menu cursor); the Flash-side lock is sent
// separately, see HybridInput_FlashControlScheme.
@wrapMethod(CR4GuiManager)
function GetLockedControlScheme() : ELockedControlScheme
{
	var result : ELockedControlScheme;

	result = wrappedMethod();
	if ( HybridInput_Enabled() )
		return LCS_None;
	return result;
}

function HybridInput_FlashControlScheme( guiManager : CR4GuiManager ) : ELockedControlScheme
{
	if ( HybridInput_Enabled() && HybridInput_LockFlashControlScheme() )
		return LCS_Gamepad;
	return guiManager.GetLockedControlScheme();
}
