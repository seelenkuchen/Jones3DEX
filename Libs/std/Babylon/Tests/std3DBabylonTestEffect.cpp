// An Hdr effect of the output chain that draws with any fragment shader of the tests.
// Part of the std3D Babylon adapter tests; see std3DBabylonTest.cpp for the fixture overview.
#include "std3DBabylonTestEffect.h"

#include "../stdRenderBabylonFullscreenPass.h"
#include "../stdRenderBabylonInternal.h"

#include <babylon/postfx/Effect.h>
#include <babylon/postfx/Resources.h>

#include <memory>
#include <span>
#include <string_view>
#include <vector>

namespace render = babylon::render;
namespace postfx = babylon::postfx;
using namespace stdRenderBabylonInternal;

namespace
{
    class TestEffect final : public postfx::Effect
    {
    public:
        explicit TestEffect(const render::ShaderDesc& fragmentShader)
            : m_shader(fragmentShader)
        {
        }

        std::string_view name() const override { return "test effect"; }
        postfx::Stage stage() const override { return postfx::Stage::Hdr; }
        postfx::Needs needs() const override
        {
            postfx::Needs needs;
            needs.normals = m_shader.textureCount > 1u;
            needs.depth   = m_shader.textureCount > 2u;
            return needs;
        }
        bool active() const override { return true; }

        void releaseResources() override
        {
            if ( m_pDevice )
            {
                m_pDevice->destroyPipeline(m_pipeline);
                m_pipeline = {};
                m_pDevice  = nullptr;
            }
        }

    private:
        bool doRecord(postfx::PassContext& ctx) override
        {
            if ( m_pipeline.isNull() )
            {
                m_pDevice  = &ctx.resources.device();
                m_pipeline = stdRenderBabylon_CreateFullscreenPipeline(*m_pDevice, m_shader, ctx.outputFormat);
            }

            const render::SamplerHandle nearest = ctx.resources.nearestClamp();
            const StdRenderBabylonPassInput aInputs[] = { { ctx.input, nearest }, { ctx.frame.normals, nearest },
                { ctx.frame.depth, nearest } };
            return !m_pipeline.isNull() && stdRenderBabylon_RecordFullscreenPass(ctx.list, m_pipeline,
                std::span(aInputs).first(m_shader.textureCount), ctx.output,
                std::span<const std::span<const float>>{});
        }

        const render::ShaderDesc m_shader;
        render::Device* m_pDevice = nullptr; // what the pipeline belongs to
        render::PipelineHandle m_pipeline;
    };

    // Not on a test's stack: a failed assert leaves the test without unwinding it, and the chain borrows them.
    std::vector<std::unique_ptr<TestEffect>> testEffect_aEffects;
}

namespace std3DBabylonTest
{
    bool AddTestEffect(const render::ShaderDesc& fragmentShader)
    {
        if ( !stdRenderBabylon_state.pOutput )
        {
            return false;
        }

        testEffect_aEffects.push_back(std::make_unique<TestEffect>(fragmentShader));
        return stdRenderBabylon_state.pOutput->chain.add(*testEffect_aEffects.back());
    }

    void RemoveTestEffects()
    {
        for ( const std::unique_ptr<TestEffect>& pEffect : testEffect_aEffects )
        {
            if ( stdRenderBabylon_state.pOutput )
            {
                static_cast<void>(stdRenderBabylon_state.pOutput->chain.remove(*pEffect));
            }
        }
        testEffect_aEffects.clear();
    }
}
