// Restored from std/Win95/Tests/std3DTest.c (82b8f607^), which ran only in the Win32/DirectX build against
// std3DX9.c. The cases describe the std3D.h contract, so they run here against the backend every column
// links, Null/std3DNull.c, through the forwarding layer (std3DCapture.c). Dropped with the DirectX backend:
// std3D_GetD3DDevice, std3D_D3DGetStatus and the std3D_Is*Supported/IsShaderSystemActive queries, which
// std3D.h still declares but no backend defines any more.
#include <unity_fixture.h>

#include <math.h>
#include <string.h>

#include <std/General/std.h>
#include <std/General/stdColor.h>
#include <std/General/stdMemory.h>
#include <std/General/stdUtil.h>
#include <std/General/std3D.h>
#include <std/General/stdDisplay.h>

#include "stdGeneralTest.h"
#include "std3DNull.h"

TEST_GROUP(std3D);

TEST_SETUP(std3D)
{
    StdGeneralTest_Startup();
    // Added: std3D_Shutdown too, so a suite that left the Null backend started cannot leak its device
    // list or texture formats into these no-device cases. It only logs a warning when not started.
    std3D_Shutdown();
    stdDisplay_Shutdown();
}

TEST_TEAR_DOWN(std3D)
{
    std3D_Shutdown();
    stdDisplay_Shutdown();
    StdGeneralTest_Shutdown();
}

TEST(std3D, TestPublicLimitsAndConfigKeys)
{
    TEST_ASSERT_EQUAL_UINT32(64u, STD3D_MAXFACEVERTICES);
    TEST_ASSERT_EQUAL_UINT32(32768u, STD3D_MAXVERTICES);
    TEST_ASSERT_TRUE(STD3D_MAXVERTICES > STD3D_MAXFACEVERTICES);

    TEST_ASSERT_EQUAL_STRING("graphics.mipmapAutoGen", STD3D_CFG_MIPMAPAUTOGEN);
    TEST_ASSERT_EQUAL_STRING("graphics.anisotropicFilter", STD3D_CFG_ANISOTROPICFILTER);
    TEST_ASSERT_EQUAL_STRING("graphics.msaa.enabled", STD3D_CFG_MSAAENABLED);
    TEST_ASSERT_EQUAL_STRING("graphics.msaa.samples", STD3D_CFG_MSAASAMPLES);

    TEST_ASSERT_NOT_EQUAL(0, strcmp(STD3D_CFG_MIPMAPAUTOGEN, STD3D_CFG_ANISOTROPICFILTER));
    TEST_ASSERT_NOT_EQUAL(0, strcmp(STD3D_CFG_MIPMAPAUTOGEN, STD3D_CFG_MSAAENABLED));
    TEST_ASSERT_NOT_EQUAL(0, strcmp(STD3D_CFG_MSAAENABLED, STD3D_CFG_MSAASAMPLES));
}

TEST(std3D, TestPublicEnumAndRenderStateValues)
{
    TEST_ASSERT_EQUAL_INT(0, STD3D_MIPMAPFILTER_NONE);
    TEST_ASSERT_EQUAL_INT(1, STD3D_MIPMAPFILTER_BILINEAR);
    TEST_ASSERT_EQUAL_INT(2, STD3D_MIPMAPFILTER_TRILINEAR);

    TEST_ASSERT_EQUAL_UINT32(0x00000001u, STD3D_RS_UNKNOWN_1);
    TEST_ASSERT_EQUAL_UINT32(0x00000002u, STD3D_RS_UNKNOWN_2);
    TEST_ASSERT_EQUAL_UINT32(0x00000004u, STD3D_RS_ALPHAREF_SET);
    TEST_ASSERT_EQUAL_UINT32(0x00000008u, STD3D_RS_UNKNOWN_8);
    TEST_ASSERT_EQUAL_UINT32(0x00000010u, STD3D_RS_SUBPIXEL_CORRECTION);
    TEST_ASSERT_EQUAL_UINT32(0x00000080u, STD3D_RS_TEXFILTER_BILINEAR);
    TEST_ASSERT_EQUAL_UINT32(0x00000100u, STD3D_RS_UNKNOWN_100);
    TEST_ASSERT_EQUAL_UINT32(0x00000200u, STD3D_RS_UNKNOWN_200);
    TEST_ASSERT_EQUAL_UINT32(0x00000400u, STD3D_RS_UNKNOWN_400);
    TEST_ASSERT_EQUAL_UINT32(0x00000800u, STD3D_RS_TEX_CPAMP_U);
    TEST_ASSERT_EQUAL_UINT32(0x00001000u, STD3D_RS_TEX_CPAMP_V);
    TEST_ASSERT_EQUAL_UINT32(0x00002000u, STD3D_RS_ZWRITE_DISABLED);
    TEST_ASSERT_EQUAL_UINT32(0x00008000u, STD3D_RS_FOG_ENABLED);
    TEST_ASSERT_EQUAL_UINT32(0x00010000u, STD3D_RS_TEXFILTER_ANISOTROPIC);
    TEST_ASSERT_EQUAL_UINT32(0x00020000u, STD3D_RS_SURFACE_SKY);
    TEST_ASSERT_EQUAL_UINT32(0x00040000u, STD3D_RS_SURFACE_WATER);
    TEST_ASSERT_EQUAL_UINT32(0x00080000u, STD3D_RS_SHADOW_CASTER);
}

TEST(std3D, TestDevice3DPublicFieldsAcceptFeatureLimits)
{
    Device3D device = { 0 };

    device.bHAL                           = 1;
    device.bTexturePerspectiveSupported   = 1;
    device.hasZBuffer                     = 1;
    device.bAlphaBlendSupported           = 1;
    device.minTexWidth                    = 1u;
    device.minTexHeight                   = 1u;
    device.maxTexWidth                    = 4096u;
    device.maxTexHeight                   = 4096u;
    device.maxVertexCount                 = STD3D_MAXVERTICES;
    device.bAnisotropicFilteringSupported = true;
    device.bMipmapAutoGenSupported        = true;
    device.bMSAASupported                 = true;

    TEST_ASSERT_EQUAL_INT(1, device.bHAL);
    TEST_ASSERT_EQUAL_INT(1, device.bTexturePerspectiveSupported);
    TEST_ASSERT_EQUAL_INT(1, device.hasZBuffer);
    TEST_ASSERT_EQUAL_INT(1, device.bAlphaBlendSupported);
    TEST_ASSERT_EQUAL_size_t(1u, device.minTexWidth);
    TEST_ASSERT_EQUAL_size_t(1u, device.minTexHeight);
    TEST_ASSERT_EQUAL_size_t(4096u, device.maxTexWidth);
    TEST_ASSERT_EQUAL_size_t(4096u, device.maxTexHeight);
    TEST_ASSERT_EQUAL_size_t(STD3D_MAXVERTICES, device.maxVertexCount);
    TEST_ASSERT_TRUE(device.bAnisotropicFilteringSupported);
    TEST_ASSERT_TRUE(device.bMipmapAutoGenSupported);
    TEST_ASSERT_TRUE(device.bMSAASupported);
}

TEST(std3D, TestNoDeviceRuntimeStateAndStartupFailure)
{
    const Device3D* pDevices = std3D_GetAllDevices();

    TEST_ASSERT_NULL(std3D_GetCurrentDevice());
    TEST_ASSERT_NOT_NULL(pDevices);
    TEST_ASSERT_EQUAL_size_t(0u, std3D_GetNumDevices());
    TEST_ASSERT_EQUAL_size_t(0u, std3D_GetNumTextureFormats());
    // Dropped: TEST_ASSERT_NULL(std3D_GetD3DDevice()); the function went with the DirectX backend.
    TEST_ASSERT_EQUAL_INT(0, std3D_Startup());
    TEST_ASSERT_EQUAL_size_t(0u, std3D_GetNumDevices());
    TEST_ASSERT_NULL(std3D_GetCurrentDevice());
    TEST_ASSERT_EQUAL_size_t(0u, std3D_FindClosestFormat(&stdColor_cfRGB888));
    TEST_ASSERT_NOT_EQUAL(0, std3D_SetProjection(1.0f, 1.0f, 1.0f));
    TEST_ASSERT_NOT_EQUAL(0, std3D_SetProjection(0.0f, 0.1f, 1.0f));

    std3D_SetFindAllDevices(1);
    std3D_SetFindAllDevices(0);

    // Dropped: std3D_IsAnisotropicFilteringSupported, std3D_IsMipmapAutoGenSupported and
    // std3D_IsMSAASupported are declared in std3D.h but no longer defined by any backend.
}

TEST(std3D, TestColorFormatClassification)
{
    ColorInfo colorInfo = stdColor_cfRGB888;

    TEST_ASSERT_EQUAL_INT(STDCOLOR_FORMAT_RGB, std3D_GetColorFormat(&colorInfo));

    colorInfo = stdColor_cfARGB5551;
    TEST_ASSERT_EQUAL_INT(STDCOLOR_FORMAT_RGBA_1BITALPHA, std3D_GetColorFormat(&colorInfo));

    colorInfo = stdColor_cfARGB8888;
    TEST_ASSERT_EQUAL_INT(STDCOLOR_FORMAT_RGBA, std3D_GetColorFormat(&colorInfo));

    // Dropped: the std3D_D3DGetStatus strings ("D3D_OK", "Unknown Error"); the function went with the
    // DirectX backend.
}

TEST(std3D, TestEmptyTextureState)
{
    tSystemTexture texture;

    STD_ZEROMEM(&texture, sizeof(texture));
    TEST_ASSERT_EQUAL_size_t(0u, std3D_GetMipMapCount(NULL));
    texture.numMipLevels = 3u;
    TEST_ASSERT_EQUAL_size_t(3u, std3D_GetMipMapCount(&texture));
    texture.numMipLevels = 0u;
    std3D_ClearSystemTexture(&texture);
    TEST_ASSERT_EQUAL_size_t(0u, texture.numMipLevels);
}

TEST(std3D, TestClearSystemTextureReleasesMipBuffers)
{
    tRasterInfo rasterInfo = { 0 };
    tSystemTexture texture;
    tVBuffer** apMipmaps;

    rasterInfo.width     = 2u;
    rasterInfo.height    = 2u;
    rasterInfo.colorInfo = stdColor_cfRGB8888;

    apMipmaps = (tVBuffer**)STDMALLOC(sizeof(*apMipmaps) * 2u);
    TEST_ASSERT_NOT_NULL(apMipmaps);

    apMipmaps[0] = stdDisplay_VBufferNew(&rasterInfo, 0, 0);
    apMipmaps[1] = stdDisplay_VBufferNew(&rasterInfo, 0, 0);
    TEST_ASSERT_NOT_NULL(apMipmaps[0]);
    TEST_ASSERT_NOT_NULL(apMipmaps[1]);

    STD_ZEROMEM(&texture, sizeof(texture));
    texture.apMipmaps     = apMipmaps;
    texture.numMipLevels  = 2u;
    texture.textureSize   = apMipmaps[0]->rasterInfo.size + apMipmaps[1]->rasterInfo.size;
    texture.frameNum      = 77u;

    std3D_ClearSystemTexture(&texture);

    TEST_ASSERT_NULL(texture.apMipmaps);
    TEST_ASSERT_EQUAL_size_t(0u, texture.numMipLevels);
    TEST_ASSERT_EQUAL_size_t(0u, texture.textureSize);
    TEST_ASSERT_EQUAL_size_t(0u, texture.frameNum);
}

// Added: the HUD layer is presentation state, so the Null backend accepts its markers as no-ops.
TEST(std3D, TestHudLayerCallsAreNoOps)
{
    TEST_ASSERT_EQUAL_INT(0, std3D_StartScene());
    std3D_BeginHudLayer();
    std3D_EndHudLayer();
    std3D_EndScene();
}

// Added: the Null backend cannot read the HUD layer back: it answers false without logging and
// leaves the caller's buffer untouched, inside or outside a scene.
TEST(std3D, TestReadHudLayerIsFalseWithoutLog)
{
    uint8_t aPixels[16];
    memset(aPixels, 0xAB, sizeof(aPixels));
    StdGeneralTest_ResetDebugOutput();

    TEST_ASSERT_FALSE(std3D_ReadHudLayer(aPixels, 4u, 4u));
    TEST_ASSERT_EQUAL_STRING("", StdGeneralTest_GetDebugOutput());
    for ( size_t i = 0; i < STD_ARRAYLEN(aPixels); ++i )
    {
        TEST_ASSERT_EQUAL_UINT8(0xABu, aPixels[i]);
    }

    TEST_ASSERT_EQUAL_INT(0, std3D_StartScene());
    TEST_ASSERT_FALSE(std3D_ReadHudLayer(aPixels, 4u, 4u));
    TEST_ASSERT_EQUAL_STRING("", StdGeneralTest_GetDebugOutput());
    std3D_EndScene();
    TEST_ASSERT_FALSE(std3D_ReadHudLayer(NULL, 4u, 4u));
    TEST_ASSERT_EQUAL_STRING("", StdGeneralTest_GetDebugOutput());
}

// Added: shadow-caster polygons are presentation-only, so the Null backend ignores valid and invalid
// calls alike without touching any state.
TEST(std3D, TestShadowCasterPolygonIsANoOp)
{
    const float aPositions[9] = { 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f };

    TEST_ASSERT_EQUAL_INT(0, std3D_StartScene());
    std3D_AddShadowCasterPolygon(aPositions, 3u);
    std3D_AddShadowCasterPolygon(NULL, 0u);
    std3D_EndScene();
}

// Added: M11.3. Static level casters are presentation-only too; the Null backend accepts valid uploads,
// clears and invalid counts alike without touching any state.
TEST(std3D, TestStaticShadowCastersIsANoOp)
{
    const float aPositions[9] = { 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f };

    std3D_SetStaticShadowCasters(aPositions, 3u);
    std3D_SetStaticShadowCasters(aPositions, 4u);
    std3D_SetStaticShadowCasters(NULL, 0u);
}

// Added: M11.4b. The Null backend validates and copies the frame's shadow emitters so the API contract
// can be checked: a reach of zero or any non-finite field drops the emitter and strength is clamped.
TEST(std3D, TestShadowEmittersCopyClampAndDropInvalid)
{
    StdShadowEmitter aEmitters[4] = {
        { 1.0f, 2.0f, 3.0f, 0.5f, 0.25f },
        { 4.0f, 5.0f, 6.0f, 0.0f, 0.5f },
        { 7.0f, 8.0f, 9.0f, 1.0f, 2.0f },
        { 0.0f, 0.0f, 0.0f, NAN, 0.5f },
    };

    std3D_SetShadowEmitters(aEmitters, 4u);

    const StdShadowEmitter* pOut = NULL;
    TEST_ASSERT_EQUAL_size_t(2u, std3DNull_GetShadowEmitters(&pOut));
    TEST_ASSERT_NOT_NULL(pOut);

    TEST_ASSERT_EQUAL_FLOAT(1.0f, pOut[0].x);
    TEST_ASSERT_EQUAL_FLOAT(2.0f, pOut[0].y);
    TEST_ASSERT_EQUAL_FLOAT(3.0f, pOut[0].z);
    TEST_ASSERT_EQUAL_FLOAT(0.5f, pOut[0].reach);
    TEST_ASSERT_EQUAL_FLOAT(0.25f, pOut[0].strength);

    TEST_ASSERT_EQUAL_FLOAT(7.0f, pOut[1].x);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, pOut[1].strength);

    // A negative strength clamps to zero rather than dropping the emitter.
    StdShadowEmitter aNegative = { 1.0f, 1.0f, 1.0f, 1.0f, -0.5f };
    std3D_SetShadowEmitters(&aNegative, 1u);
    TEST_ASSERT_EQUAL_size_t(1u, std3DNull_GetShadowEmitters(&pOut));
    TEST_ASSERT_EQUAL_FLOAT(0.0f, pOut[0].strength);
}

// Added: M11.4b. At most STD3D_MAXSHADOWEMITTERS are kept, and NULL or a zero count clears the list.
TEST(std3D, TestShadowEmittersCapAndClear)
{
    StdShadowEmitter aEmitters[STD3D_MAXSHADOWEMITTERS + 3];
    for ( size_t i = 0; i < STD_ARRAYLEN(aEmitters); ++i )
    {
        aEmitters[i].x        = (float)i;
        aEmitters[i].y        = 0.0f;
        aEmitters[i].z        = 0.0f;
        aEmitters[i].reach    = 1.0f;
        aEmitters[i].strength = 1.0f;
    }

    std3D_SetShadowEmitters(aEmitters, STD_ARRAYLEN(aEmitters));

    const StdShadowEmitter* pOut = NULL;
    TEST_ASSERT_EQUAL_size_t(STD3D_MAXSHADOWEMITTERS, std3DNull_GetShadowEmitters(&pOut));
    TEST_ASSERT_NOT_NULL(pOut);
    TEST_ASSERT_EQUAL_FLOAT((float)(STD3D_MAXSHADOWEMITTERS - 1u), pOut[STD3D_MAXSHADOWEMITTERS - 1u].x);

    std3D_SetShadowEmitters(NULL, 0u);
    TEST_ASSERT_EQUAL_size_t(0u, std3DNull_GetShadowEmitters(&pOut));

    std3D_SetShadowEmitters(aEmitters, STD_ARRAYLEN(aEmitters));
    std3D_SetShadowEmitters(aEmitters, 0u);
    TEST_ASSERT_EQUAL_size_t(0u, std3DNull_GetShadowEmitters(&pOut));
}

TEST_GROUP_RUNNER(std3D)
{
    RUN_TEST_CASE(std3D, TestPublicLimitsAndConfigKeys);
    RUN_TEST_CASE(std3D, TestPublicEnumAndRenderStateValues);
    RUN_TEST_CASE(std3D, TestDevice3DPublicFieldsAcceptFeatureLimits);
    RUN_TEST_CASE(std3D, TestNoDeviceRuntimeStateAndStartupFailure);
    RUN_TEST_CASE(std3D, TestColorFormatClassification);
    RUN_TEST_CASE(std3D, TestEmptyTextureState);
    RUN_TEST_CASE(std3D, TestClearSystemTextureReleasesMipBuffers);
    RUN_TEST_CASE(std3D, TestHudLayerCallsAreNoOps);
    RUN_TEST_CASE(std3D, TestReadHudLayerIsFalseWithoutLog);
    RUN_TEST_CASE(std3D, TestShadowCasterPolygonIsANoOp);
    RUN_TEST_CASE(std3D, TestStaticShadowCastersIsANoOp);
    RUN_TEST_CASE(std3D, TestShadowEmittersCopyClampAndDropInvalid);
    RUN_TEST_CASE(std3D, TestShadowEmittersCapAndClear);
}
