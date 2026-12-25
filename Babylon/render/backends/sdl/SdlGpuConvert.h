// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// Private to the SDL GPU backend: the conversions between the types of the
// render interface and SDL's. This header is not part of the module's
// public interface.

#pragma once

#include <babylon/render/Buffer.h>
#include <babylon/render/CommandList.h>
#include <babylon/render/Device.h>
#include <babylon/render/Pipeline.h>
#include <babylon/render/Sampler.h>
#include <babylon/render/Texture.h>

#include <SDL3/SDL_gpu.h>

#include <optional>

namespace babylon::render::sdl
{

    SDL_GPUTextureFormat toSdl(TextureFormat format);
    SDL_GPUTextureUsageFlags toSdl(TextureUsage usage);
    SDL_GPUBufferUsageFlags toSdl(BufferUsage usage);
    SDL_GPUShaderFormat toSdl(ShaderFormat format);
    SDL_GPUPresentMode toSdl(PresentMode mode);
    SDL_GPUVertexElementFormat toSdl(VertexFormat format);
    SDL_GPUPrimitiveType toSdl(PrimitiveType primitive);
    SDL_GPUBlendFactor toSdl(BlendFactor factor);
    SDL_GPUBlendOp toSdl(BlendOp op);
    SDL_GPUCompareOp toSdl(CompareOp op);
    SDL_GPUCullMode toSdl(CullMode cull);
    SDL_GPUFrontFace toSdl(FrontFace face);
    SDL_GPUFilter toSdl(Filter filter);
    SDL_GPUSamplerAddressMode toSdl(AddressMode mode);
    SDL_GPULoadOp toSdl(LoadOp op);
    SDL_GPUStoreOp toSdl(StoreOp op);

    // The swapchain formats this interface can name; nullopt for the rest
    // (HDR and sRGB swapchains, which this backend never asks for).
    std::optional<TextureFormat> fromSdlSwapchain(SDL_GPUTextureFormat format);

    ShaderFormat fromSdl(SDL_GPUShaderFormat formats);

}
