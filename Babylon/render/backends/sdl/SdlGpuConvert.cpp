// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include "SdlGpuConvert.h"

#include <optional>

namespace babylon::render::sdl
{

    // SDL's format with the same bit layout as the one in Texture.h. SDL
    // names the 16-bit formats from the lowest bits up, as Texture.h does:
    // its B5G6R5 is Vulkan's R5G6B5_UNORM_PACK16 and DXGI's B5G6R5_UNORM,
    // blue in bits 0-4 in both. R10G10B10A2 is Vulkan's
    // A2B10G10R10_UNORM_PACK32, DXGI's R10G10B10A2_UNORM and Metal's
    // RGB10A2Unorm, red in bits 0-9 in all three.
    SDL_GPUTextureFormat toSdl(TextureFormat format)
    {
        switch ( format )
        {
            case TextureFormat::Rgba8: return SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
            case TextureFormat::Bgra8: return SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM;
            case TextureFormat::B5G6R5: return SDL_GPU_TEXTUREFORMAT_B5G6R5_UNORM;
            case TextureFormat::B5G5R5A1: return SDL_GPU_TEXTUREFORMAT_B5G5R5A1_UNORM;
            case TextureFormat::B4G4R4A4: return SDL_GPU_TEXTUREFORMAT_B4G4R4A4_UNORM;
            case TextureFormat::D24S8: return SDL_GPU_TEXTUREFORMAT_D24_UNORM_S8_UINT;
            case TextureFormat::D32F: return SDL_GPU_TEXTUREFORMAT_D32_FLOAT;
            case TextureFormat::R10G10B10A2: return SDL_GPU_TEXTUREFORMAT_R10G10B10A2_UNORM;
            case TextureFormat::Rgba16F: return SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT;
        }
        return SDL_GPU_TEXTUREFORMAT_INVALID;
    }

    SDL_GPUTextureUsageFlags toSdl(TextureUsage usage)
    {
        SDL_GPUTextureUsageFlags flags = 0;
        if ( hasUsage(usage, TextureUsage::Sampled) )
        {
            flags |= SDL_GPU_TEXTUREUSAGE_SAMPLER;
        }
        if ( hasUsage(usage, TextureUsage::ColorTarget) )
        {
            flags |= SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
        }
        if ( hasUsage(usage, TextureUsage::DepthTarget) )
        {
            flags |= SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
        }
        return flags;
    }

    SDL_GPUBufferUsageFlags toSdl(BufferUsage usage)
    {
        SDL_GPUBufferUsageFlags flags = 0;
        if ( hasUsage(usage, BufferUsage::Vertex) )
        {
            flags |= SDL_GPU_BUFFERUSAGE_VERTEX;
        }
        if ( hasUsage(usage, BufferUsage::Index) )
        {
            flags |= SDL_GPU_BUFFERUSAGE_INDEX;
        }
        if ( hasUsage(usage, BufferUsage::Storage) )
        {
            flags |= SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ;
        }
        return flags;
    }

    SDL_GPUShaderFormat toSdl(ShaderFormat format)
    {
        switch ( format )
        {
            case ShaderFormat::SpirV: return SDL_GPU_SHADERFORMAT_SPIRV;
            case ShaderFormat::Dxil: return SDL_GPU_SHADERFORMAT_DXIL;
            case ShaderFormat::Msl: return SDL_GPU_SHADERFORMAT_MSL;
            default: return SDL_GPU_SHADERFORMAT_INVALID;
        }
    }

    SDL_GPUPresentMode toSdl(PresentMode mode)
    {
        switch ( mode )
        {
            case PresentMode::Vsync: return SDL_GPU_PRESENTMODE_VSYNC;
            case PresentMode::Immediate: return SDL_GPU_PRESENTMODE_IMMEDIATE;
            case PresentMode::Mailbox: return SDL_GPU_PRESENTMODE_MAILBOX;
        }
        return SDL_GPU_PRESENTMODE_VSYNC;
    }

    SDL_GPUVertexElementFormat toSdl(VertexFormat format)
    {
        switch ( format )
        {
            case VertexFormat::Float1: return SDL_GPU_VERTEXELEMENTFORMAT_FLOAT;
            case VertexFormat::Float2: return SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2;
            case VertexFormat::Float3: return SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3;
            case VertexFormat::Float4: return SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4;
            case VertexFormat::UByte4Norm: return SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM;
        }
        return SDL_GPU_VERTEXELEMENTFORMAT_INVALID;
    }

    SDL_GPUPrimitiveType toSdl(PrimitiveType primitive)
    {
        switch ( primitive )
        {
            case PrimitiveType::TriangleList: return SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
            case PrimitiveType::TriangleStrip: return SDL_GPU_PRIMITIVETYPE_TRIANGLESTRIP;
            case PrimitiveType::LineList: return SDL_GPU_PRIMITIVETYPE_LINELIST;
            case PrimitiveType::LineStrip: return SDL_GPU_PRIMITIVETYPE_LINESTRIP;
            case PrimitiveType::PointList: return SDL_GPU_PRIMITIVETYPE_POINTLIST;
        }
        return SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    }

    SDL_GPUBlendFactor toSdl(BlendFactor factor)
    {
        switch ( factor )
        {
            case BlendFactor::Zero: return SDL_GPU_BLENDFACTOR_ZERO;
            case BlendFactor::One: return SDL_GPU_BLENDFACTOR_ONE;
            case BlendFactor::SrcColor: return SDL_GPU_BLENDFACTOR_SRC_COLOR;
            case BlendFactor::OneMinusSrcColor: return SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_COLOR;
            case BlendFactor::DstColor: return SDL_GPU_BLENDFACTOR_DST_COLOR;
            case BlendFactor::OneMinusDstColor: return SDL_GPU_BLENDFACTOR_ONE_MINUS_DST_COLOR;
            case BlendFactor::SrcAlpha: return SDL_GPU_BLENDFACTOR_SRC_ALPHA;
            case BlendFactor::OneMinusSrcAlpha: return SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
            case BlendFactor::DstAlpha: return SDL_GPU_BLENDFACTOR_DST_ALPHA;
            case BlendFactor::OneMinusDstAlpha: return SDL_GPU_BLENDFACTOR_ONE_MINUS_DST_ALPHA;
        }
        return SDL_GPU_BLENDFACTOR_ONE;
    }

    SDL_GPUBlendOp toSdl(BlendOp op)
    {
        switch ( op )
        {
            case BlendOp::Add: return SDL_GPU_BLENDOP_ADD;
            case BlendOp::Subtract: return SDL_GPU_BLENDOP_SUBTRACT;
            case BlendOp::ReverseSubtract: return SDL_GPU_BLENDOP_REVERSE_SUBTRACT;
            case BlendOp::Min: return SDL_GPU_BLENDOP_MIN;
            case BlendOp::Max: return SDL_GPU_BLENDOP_MAX;
        }
        return SDL_GPU_BLENDOP_ADD;
    }

    SDL_GPUCompareOp toSdl(CompareOp op)
    {
        switch ( op )
        {
            case CompareOp::Never: return SDL_GPU_COMPAREOP_NEVER;
            case CompareOp::Less: return SDL_GPU_COMPAREOP_LESS;
            case CompareOp::Equal: return SDL_GPU_COMPAREOP_EQUAL;
            case CompareOp::LessOrEqual: return SDL_GPU_COMPAREOP_LESS_OR_EQUAL;
            case CompareOp::Greater: return SDL_GPU_COMPAREOP_GREATER;
            case CompareOp::NotEqual: return SDL_GPU_COMPAREOP_NOT_EQUAL;
            case CompareOp::GreaterOrEqual: return SDL_GPU_COMPAREOP_GREATER_OR_EQUAL;
            case CompareOp::Always: return SDL_GPU_COMPAREOP_ALWAYS;
        }
        return SDL_GPU_COMPAREOP_ALWAYS;
    }

    SDL_GPUCullMode toSdl(CullMode cull)
    {
        switch ( cull )
        {
            case CullMode::None: return SDL_GPU_CULLMODE_NONE;
            case CullMode::Front: return SDL_GPU_CULLMODE_FRONT;
            case CullMode::Back: return SDL_GPU_CULLMODE_BACK;
        }
        return SDL_GPU_CULLMODE_NONE;
    }

    SDL_GPUFrontFace toSdl(FrontFace face)
    {
        return face == FrontFace::Clockwise ? SDL_GPU_FRONTFACE_CLOCKWISE
            : SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE;
    }

    SDL_GPUFilter toSdl(Filter filter)
    {
        return filter == Filter::Linear ? SDL_GPU_FILTER_LINEAR : SDL_GPU_FILTER_NEAREST;
    }

    SDL_GPUSamplerAddressMode toSdl(AddressMode mode)
    {
        switch ( mode )
        {
            case AddressMode::Repeat: return SDL_GPU_SAMPLERADDRESSMODE_REPEAT;
            case AddressMode::ClampToEdge: return SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
            case AddressMode::MirroredRepeat: return SDL_GPU_SAMPLERADDRESSMODE_MIRRORED_REPEAT;
        }
        return SDL_GPU_SAMPLERADDRESSMODE_REPEAT;
    }

    SDL_GPULoadOp toSdl(LoadOp op)
    {
        switch ( op )
        {
            case LoadOp::Load: return SDL_GPU_LOADOP_LOAD;
            case LoadOp::Clear: return SDL_GPU_LOADOP_CLEAR;
            case LoadOp::DontCare: return SDL_GPU_LOADOP_DONT_CARE;
        }
        return SDL_GPU_LOADOP_LOAD;
    }

    SDL_GPUStoreOp toSdl(StoreOp op)
    {
        return op == StoreOp::Store ? SDL_GPU_STOREOP_STORE : SDL_GPU_STOREOP_DONT_CARE;
    }

    std::optional<TextureFormat> fromSdlSwapchain(SDL_GPUTextureFormat format)
    {
        switch ( format )
        {
            case SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM: return TextureFormat::Bgra8;
            case SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM: return TextureFormat::Rgba8;
            default: return std::nullopt;
        }
    }

    ShaderFormat fromSdl(SDL_GPUShaderFormat formats)
    {
        ShaderFormat result = ShaderFormat::None;
        if ( (formats & SDL_GPU_SHADERFORMAT_SPIRV) != 0 )
        {
            result = result | ShaderFormat::SpirV;
        }
        if ( (formats & SDL_GPU_SHADERFORMAT_DXIL) != 0 )
        {
            result = result | ShaderFormat::Dxil;
        }
        if ( (formats & SDL_GPU_SHADERFORMAT_MSL) != 0 )
        {
            result = result | ShaderFormat::Msl;
        }
        return result;
    }

}
