// Added: shared keyboard-control queries for the Babylon input readers; see
// JonesKeyboardControl.h.
#include <Jones3D/Platform/Babylon/JonesKeyboardControl.h>

#include <std/Babylon/stdControlDevicesBabylon.h>

bool JonesKeyboardControl_IsHeld(const babylon::input::InputState& rInput,
    SithControlFunction keyId)
{
    for ( const StdBabylonKeyMapping& rMapping : stdControlDevicesBabylon_KeyMappings() )
    {
        if ( rInput.keyDown(rMapping.key)
            && sithControl_IsKeyboardControlBound(keyId, (size_t)rMapping.engineKeyId) )
        {
            return true;
        }
    }

    return false;
}
