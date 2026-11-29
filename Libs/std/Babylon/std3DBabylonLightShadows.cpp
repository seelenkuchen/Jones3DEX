// Point-light shadow bindings of the Babylon std3D backend.
// Part of the Babylon column's std3D backend; see std3DBabylon.cpp for the overview. Adapter code: no Fixed/Added markers inside.
#include "std3DBabylonLightShadows.h"

namespace std3DBabylonInternal
{
    namespace
    {
        // The binding of the next recorded scene pass; cleared when that pass is recorded.
        Std3DLightShadowBinding std3D_lightShadowBinding{};
        bool std3D_bLightShadowBinding = false;
    }

    void std3D_SetLightShadowBinding(const Std3DLightShadowBinding* pBinding)
    {
        if ( pBinding )
        {
            std3D_lightShadowBinding  = *pBinding;
            std3D_bLightShadowBinding = true;
        }
        else
        {
            std3D_lightShadowBinding  = Std3DLightShadowBinding{};
            std3D_bLightShadowBinding = false;
        }
    }

    bool std3D_HasLightShadowBinding()
    {
        return std3D_bLightShadowBinding;
    }

    const Std3DLightShadowBinding& std3D_GetLightShadowBinding()
    {
        return std3D_lightShadowBinding;
    }

    void std3D_ClearLightShadowBinding()
    {
        std3D_lightShadowBinding  = Std3DLightShadowBinding{};
        std3D_bLightShadowBinding = false;
    }
}
