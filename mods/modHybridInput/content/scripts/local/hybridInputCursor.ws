/***********************************************************************/
/** Hybrid Input - menu cursor
/** Show the cursor in menus when the mouse was the last device actually
/** used (prompts stay gamepad), hide it again on controller input.
/***********************************************************************/

// Menus ask to hide the cursor (m_cursorHidden) because they believe a
// gamepad is in use, so that flag is ignored while KeepMenuCursor is on.
@replaceMethod(CR4OverlayPopup)
function UpdateCursorVisibility()
{
	var show : bool;

	if ( HybridInput_Enabled() && HybridInput_KeepMenuCursor() )
	{
		show = HybridInput_RealDeviceIsMouse() && m_cursorRequested > 0;
	}
	else if ( HybridInput_Enabled() )
	{
		show = false;
	}
	else
	{
		show = ( !theInput.LastUsedGamepad() || theInput.GetLastUsedGamepadType() == IDT_Switch2_Mouser )
			&& !m_cursorHidden && m_cursorRequested > 0;
	}

	if ( show )
	{
		ShowCursor();
	}
	else
	{
		HideCursor();
	}
}
