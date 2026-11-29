// Added: M11.4. The point-light shadow variant of std3d_lit.frag.hlsl: the same lit shader with
// STD3D_LIGHT_SHADOWS, which adds the point shadow faces, the compare sampler and their uniforms.
// babylon_add_shaders() compiles a self-contained file, so Libs/std/CMakeLists.txt expands this
// wrapper into a generated source before compiling it.
#define STD3D_LIGHT_SHADOWS 1
#include "std3d_lit.frag.hlsl"
