/***********************************************************************/
/** Hybrid Input - UI prompts
/** Every menu, popup and HUD module tells Flash which prompt set to use
/** through SetControllerType; force it to gamepad.
/***********************************************************************/

@wrapMethod(CR4MenuBase)
function SetControllerType( isGamepad : bool )
{
	wrappedMethod( isGamepad || HybridInput_Enabled() );
}

@wrapMethod(CR4PopupBase)
function SetControllerType( isGamepad : bool )
{
	wrappedMethod( isGamepad || HybridInput_Enabled() );
}

@wrapMethod(CR4HudModuleBase)
function SetControllerType( isGamepad : bool )
{
	wrappedMethod( isGamepad || HybridInput_Enabled() );
}

// The HUD root calls Flash directly instead of going through
// SetControllerType.
@replaceMethod(CR4ScriptedHud)
function UpdateInputDevice()
{
	if ( m_fxSetControllerType )
	{
		m_fxSetControllerType.InvokeSelfOneArg( FlashArgBool( HybridInput_Enabled() || theInput.LastUsedGamepad() ) );
	}

	UpdateInputDeviceType();
}

// Flash switches prompts by itself on key-like input (keyboard keys,
// mouse back/forward buttons) unless its control scheme is locked.
@replaceMethod(CR4MenuBase)
function UpdateControlSchemeLock()
{
	if ( m_fxLockControlScheme && m_guiManager )
	{
		m_fxLockControlScheme.InvokeSelfOneArg( FlashArgUInt( HybridInput_FlashControlScheme( m_guiManager ) ) );
	}
}

@replaceMethod(CR4PopupBase)
function UpdateControlSchemeLock()
{
	if ( m_fxLockControlScheme && m_guiManager )
	{
		m_fxLockControlScheme.InvokeSelfOneArg( FlashArgUInt( HybridInput_FlashControlScheme( m_guiManager ) ) );
	}
}

@replaceMethod(CR4ScriptedHud)
function UpdateControlSchemeLock()
{
	if ( m_fxLockControlScheme && m_guiManager )
	{
		m_fxLockControlScheme.InvokeSelfOneArg( FlashArgUInt( HybridInput_FlashControlScheme( m_guiManager ) ) );
	}
}

// Otherwise an open tutorial is reloaded with keyboard prompts whenever
// the engine sees mouse input.
@wrapMethod(CR4TutorialSystem)
function OnInputDeviceChanged()
{
	if ( !HybridInput_Enabled() )
		wrappedMethod();
}
