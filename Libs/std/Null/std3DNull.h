// Added: M11.4b. Test-facing access to the Null std3D backend's retained shadow emitters.
#ifndef STD_STD3DNULL_H
#define STD_STD3DNULL_H

#include <std/General/std3D.h>

J3D_EXTERN_C_START

// Returns the number of emitters the last std3D_SetShadowEmitters kept and, when ppOut is not
// NULL, points *ppOut at the backend's copy (valid until the next call).
size_t std3DNull_GetShadowEmitters(const StdShadowEmitter** ppOut);

J3D_EXTERN_C_END

#endif // STD_STD3DNULL_H
