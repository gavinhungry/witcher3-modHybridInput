/***********************************************************************/
/** Hybrid Input - settings
/** Edit the return values below, then restart the game (scripts are
/** recompiled on launch).
/***********************************************************************/

// Enable script overrides. The native fixes are controlled by hybridinput.ini.
function HybridInput_Enabled() : bool
{
	return true;
}

// Optional: lock the Flash UI to gamepad prompts. Without this, keyboard
// keys and mouse back/forward buttons in menus switch prompts to
// keyboard/mouse. With it, some mouse interactions in menus stop working
// (e.g. clicking inventory tabs).
function HybridInput_LockFlashControlScheme() : bool
{
	return false;
}

// Show the mouse cursor in menus while the mouse is the last device used
// (prompts stay gamepad). false = never show it.
function HybridInput_KeepMenuCursor() : bool
{
	return true;
}
