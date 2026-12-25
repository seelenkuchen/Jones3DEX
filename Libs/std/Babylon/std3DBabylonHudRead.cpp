// Reads the gameplay HUD layer back to the CPU for the item icon maker.
// Part of the Babylon column's std3D backend; see std3DBabylon.cpp for the overview. Adapter code: no Fixed/Added markers inside.
#include <std/General/std3D.h>
#include <std/General/stdDisplay.h>

#include <std/General/std.h>
#include <std/General/stdMath.h>

#include <babylon/render/Device.h>
#include <babylon/render/Handle.h>
#include <babylon/render/Texture.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "stdRenderBabylon.h"
#include "stdRenderBabylonInternal.h"
#include "std3DBabylonInternal.h"

namespace render = babylon::render;
using namespace std3DBabylonInternal;
using namespace stdRenderBabylonInternal;

bool std3D_ReadHudLayer(uint8_t* pOutBgra, uint32_t width, uint32_t height)
{
    if ( !pOutBgra )
    {
        STDLOG_ERROR("std3D_ReadHudLayer: no destination buffer.\n");
        return false;
    }

    if ( !std3D_bOpen )
    {
        STDLOG_ERROR("std3D_ReadHudLayer: std3D is not open.\n");
        return false;
    }

    if ( std3D_bInScene )
    {
        STDLOG_ERROR("std3D_ReadHudLayer: the scene is still begun.\n");
        return false;
    }

    uint32_t backWidth  = 0;
    uint32_t backHeight = 0;
    stdDisplay_GetBackBufferSize(&backWidth, &backHeight);
    if ( width != backWidth || height != backHeight )
    {
        STDLOG_ERROR("std3D_ReadHudLayer: the %ux%u request is not the display's %ux%u back buffer.\n",
            width, height, backWidth, backHeight);
        return false;
    }

    if ( !stdRenderBabylon_state.pDevice || stdRenderBabylon_state.hudColorTarget.isNull() )
    {
        STDLOG_ERROR("std3D_ReadHudLayer: no HUD layer.\n");
        return false;
    }

    if ( !stdRenderBabylon_HasFrame()
        || !stdRenderBabylon_DrawsHudLayer(stdRenderBabylon_GetFrame()) )
    {
        STDLOG_ERROR("std3D_ReadHudLayer: no HUD layer was drawn this frame.\n");
        return false;
    }

    const uint64_t numPixels = (uint64_t)width * (uint64_t)height;
    const uint64_t readSize  = numPixels * render::bytesPerTexel(stdRenderBabylon_state.colorFormat);
    const uint64_t writeSize = numPixels * 4u;
    if ( readSize > (uint64_t)SIZE_MAX || writeSize > (uint64_t)SIZE_MAX )
    {
        STDLOG_ERROR("std3D_ReadHudLayer: the %ux%u HUD layer is too large.\n", width, height);
        return false;
    }

    // Ends the frame being recorded without the present pass, so the HUD layer holds what it drew.
    if ( !stdRenderBabylon_FlushFrame() )
    {
        return false;
    }

    const std::vector<std::byte> pixels = stdRenderBabylon_state.pDevice->readTexture(
        stdRenderBabylon_state.hudColorTarget, 0);
    if ( pixels.size() != (size_t)readSize )
    {
        STDLOG_ERROR("std3D_ReadHudLayer: the device returned %zu bytes for a %ux%u HUD layer.\n",
            pixels.size(), width, height);
        return false;
    }

    if ( stdRenderBabylon_state.colorFormat == render::TextureFormat::Bgra8 )
    {
        std::memcpy(pOutBgra, pixels.data(), (size_t)writeSize);
        return true;
    }

    // Rgba16F: the premultiplied half floats to Bgra8, clamped to the displayable range.
    for ( uint64_t i = 0; i < numPixels; ++i )
    {
        const std::byte* pTexel = pixels.data() + i * 8u;
        uint16_t aHalf[4];
        for ( size_t channel = 0; channel < 4u; ++channel )
        {
            aHalf[channel] = (uint16_t)((uint8_t)pTexel[channel * 2u]
                | ((uint16_t)(uint8_t)pTexel[channel * 2u + 1u] << 8));
        }
        const float aChannel[4] = { stdRenderBabylon_HalfToFloat(aHalf[0]),
            stdRenderBabylon_HalfToFloat(aHalf[1]), stdRenderBabylon_HalfToFloat(aHalf[2]),
            stdRenderBabylon_HalfToFloat(aHalf[3]) };
        uint8_t* pDst = pOutBgra + i * 4u;
        pDst[0] = stdRenderBabylon_ToUnorm8(aChannel[2]);
        pDst[1] = stdRenderBabylon_ToUnorm8(aChannel[1]);
        pDst[2] = stdRenderBabylon_ToUnorm8(aChannel[0]);
        pDst[3] = stdRenderBabylon_ToUnorm8(aChannel[3]);
    }

    return true;
}
