// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// The shader descs babylon_add_shaders() generates for tests/shaders/.

#include <babylon/render/Pipeline.h>
#include <babylon/shaders/babylon_render_tests.h>

#include <doctest.h>

#include <cstdint>
#include <cstring>
#include <string>

namespace
{
    using namespace babylon::render;
    namespace shaders = babylon::render::test::shaders;
}

TEST_CASE("babylon_add_shaders reflects the resource counts and builds every format")
{
    struct Expected
    {
        const char* name;
        const ShaderDesc& desc;
        std::uint32_t textures;
        std::uint32_t uniforms;
        std::uint32_t storageBuffers;
    };
    const Expected shadersExpected[] = {
        { "colorVert", shaders::colorVert(), 0, 0, 0 },
        { "colorFrag", shaders::colorFrag(), 0, 0, 0 },
        { "texturedVert", shaders::texturedVert(), 0, 0, 0 },
        { "texturedFrag", shaders::texturedFrag(), 1, 1, 0 },
        { "twotargetsFrag", shaders::twotargetsFrag(), 0, 0, 0 },
        { "storageFrag", shaders::storageFrag(), 1, 0, 1 },
        { "shadowcastVert", shaders::shadowcastVert(), 0, 0, 0 },
        { "shadowcastFrag", shaders::shadowcastFrag(), 0, 0, 0 },
        { "shadowreceiveFrag", shaders::shadowreceiveFrag(), 1, 1, 0 },
    };
    for ( const Expected& expected : shadersExpected )
    {
        INFO("shader " << expected.name);
        CHECK(expected.desc.textureCount == expected.textures);
        CHECK(expected.desc.uniformCount == expected.uniforms);
        CHECK(expected.desc.storageBufferCount == expected.storageBuffers);
        REQUIRE(expected.desc.blobs.size() == 3);
        const ShaderBlob& spirv = expected.desc.blobs[0];
        const ShaderBlob& dxil = expected.desc.blobs[1];
        const ShaderBlob& msl = expected.desc.blobs[2];
        CHECK(spirv.format == ShaderFormat::SpirV);
        CHECK(dxil.format == ShaderFormat::Dxil);
        CHECK(msl.format == ShaderFormat::Msl);
        // SPIR-V starts with its magic word 0x07230203 (little endian), a
        // DXIL container with "DXBC"; the MSL names its entry point.
        REQUIRE(spirv.code.size() >= 4);
        CHECK(std::memcmp(spirv.code.data(), "\x03\x02\x23\x07", 4) == 0);
        REQUIRE(dxil.code.size() >= 4);
        CHECK(std::memcmp(dxil.code.data(), "DXBC", 4) == 0);
        CHECK(spirv.entryPoint == "main");
        CHECK(dxil.entryPoint == "main");
        const std::string mslText(reinterpret_cast<const char*>(msl.code.data()), msl.code.size());
        CHECK(msl.entryPoint == "main0");
        CHECK(mslText.find(" " + msl.entryPoint + "(") != std::string::npos);
    }
}
