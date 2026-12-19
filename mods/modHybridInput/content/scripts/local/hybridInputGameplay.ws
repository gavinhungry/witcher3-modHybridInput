/***********************************************************************/
/** Hybrid Input - gameplay
/** Keep controller-style targeting and lock-on switching even when the
/** engine reports mouse input.
/***********************************************************************/

@wrapMethod(CR4Player)
function IsPCModeEnabled() : bool
{
	var result : bool;

	result = wrappedMethod();
	if ( HybridInput_Enabled() )
		return false;
	return result;
}
