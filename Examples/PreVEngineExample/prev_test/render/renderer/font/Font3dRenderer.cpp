#include "Font3dRenderer.h"

#include "../../../Tags.h"
#include "../../../common/ShaderAssetManager.h"
#include "../../../component/font/IFontRenderComponent.h"
#include "../../../render/font/WorldSpaceText.h"

#include <prev/render/buffer/BufferPoolBuilder.h>
#include <prev/render/pipeline/GraphicsPipelineBuilder.h>
#include <prev/render/sampler/SamplerBuilder.h>
#include <prev/render/shader/ShaderBuilder.h>
#include <prev/scene/component/NodeComponentHelper.h>
#include <prev/util/MathUtils.h>

namespace prev_test::render::renderer::font {
namespace {
    constexpr uint32_t ENCODE_SRGB_CONSTANT_ID{ 0 };
} // namespace

Font3dRenderer::Font3dRenderer(prev::core::device::Device& device, prev::render::pass::RenderPass& renderPass, prev::scene::IScene& scene, bool encodeSrgb)
    : m_device{ device }
    , m_renderPass{ renderPass }
    , m_scene{ scene }
    , m_encodeSrgb{ encodeSrgb }
{
}

void Font3dRenderer::Init()
{
    // clang-format off
    m_shader = prev::render::shader::ShaderBuilder{ m_device }
        .AddShaderStagePaths({
            { GFX_SHADER_STAGE_VERTEX, prev_test::common::ShaderAssetManager::Instance().GetAssetPath(m_device.GetAdapter().GetInfo().backend, "font/font_3d_vert") },
            { GFX_SHADER_STAGE_FRAGMENT, prev_test::common::ShaderAssetManager::Instance().GetAssetPath(m_device.GetAdapter().GetInfo().backend, "font/font_frag") }
        })
        .AddVertexInputAttributes({
            prev::render::shader::VertexInputAttribute{ 0, 0, GFX_FORMAT_R32G32_FLOAT, 0 },
            prev::render::shader::VertexInputAttribute{ 0, 1, GFX_FORMAT_R32G32_FLOAT, VertexLayout::GetComponentsSize({ VertexLayoutComponent::VEC2 })}
        })
        .AddVertexInputBindings({
            prev::render::shader::VertexInputBinding{ 0, VertexLayout::GetComponentsSize({ VertexLayoutComponent::VEC2, VertexLayoutComponent::VEC2 }), GFX_VERTEX_STEP_MODE_VERTEX }
        })
        .AddBindGroupEntries({
            prev::render::shader::ShaderBuilder::BindGroupEntry::Buffer("uboVS", 0, GFX_SHADER_STAGE_VERTEX),
            prev::render::shader::ShaderBuilder::BindGroupEntry::Buffer("uboFS", 1, GFX_SHADER_STAGE_FRAGMENT),
            prev::render::shader::ShaderBuilder::BindGroupEntry::Texture("alphaTexture", 2, GFX_SHADER_STAGE_FRAGMENT, GFX_TEXTURE_VIEW_TYPE_2D),
            prev::render::shader::ShaderBuilder::BindGroupEntry::Sampler("alphaSampler", 3, GFX_SHADER_STAGE_FRAGMENT)
        })
        .Build();
    // clang-format on

    LOGI("Fonts 3d Shader created");

    // clang-format off
    m_pipeline = prev::render::pipeline::GraphicsPipelineBuilder{ m_device, *m_shader, m_renderPass }
        .SetPrimitiveTopology(GFX_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)
        .SetDepthTestEnabled(true)
        .SetDepthWriteEnabled(true)
        .SetBlendingModeEnabled(true)
        .SetAdditiveBlendingEnabled(false)
        .SetPolygonMode(GFX_POLYGON_MODE_FILL)
        .SetCullingMode(GFX_CULL_MODE_NONE)
        .AddFragmentConstant(ENCODE_SRGB_CONSTANT_ID, m_encodeSrgb)
        .Build();
    // clang-format on

    LOGI("Fonts 3d Pipeline created");

    m_uniformsPoolVS = prev::render::buffer::BufferPoolBuilder{ m_device, m_device.GetQueue(prev::core::device::QueueType::GRAPHICS) }
                           .SetMemoryProperties(GFX_MEMORY_PROPERTY_HOST_VISIBLE | GFX_MEMORY_PROPERTY_HOST_COHERENT)
                           .SetUsageFlags(GFX_BUFFER_USAGE_UNIFORM | GFX_BUFFER_USAGE_MAP_WRITE)
                           .SetChunkSize(m_descriptorCount)
                           .SetStride(sizeof(UniformsVS))
                           .SetAlignment(m_device.GetAdapter().GetLimits().minUniformBufferOffsetAlignment)
                           .BuildFrameScoped();

    m_uniformsPoolFS = prev::render::buffer::BufferPoolBuilder{ m_device, m_device.GetQueue(prev::core::device::QueueType::GRAPHICS) }
                           .SetMemoryProperties(GFX_MEMORY_PROPERTY_HOST_VISIBLE | GFX_MEMORY_PROPERTY_HOST_COHERENT)
                           .SetUsageFlags(GFX_BUFFER_USAGE_UNIFORM | GFX_BUFFER_USAGE_MAP_WRITE)
                           .SetChunkSize(m_descriptorCount)
                           .SetStride(sizeof(UniformsFS))
                           .SetAlignment(m_device.GetAdapter().GetLimits().minUniformBufferOffsetAlignment)
                           .BuildFrameScoped();

    LOGI("Fonts 3d Uniforms Pools created");

    m_alphaSampler = prev::render::sampler::SamplerBuilder{ m_device }
                         .Build();

    LOGI("Fonts 3d Sampler created");
}

void Font3dRenderer::BeginFrame(const NormalRenderContext& renderContext)
{
    m_shader->BeginFrame(renderContext.frameInFlightIndex);
    m_uniformsPoolVS->BeginFrame(renderContext.frameInFlightIndex);
    m_uniformsPoolFS->BeginFrame(renderContext.frameInFlightIndex);
}

void Font3dRenderer::PreRender(const NormalRenderContext& renderContext)
{
    const GfxViewport viewport{ static_cast<float>(renderContext.rect.origin.x), static_cast<float>(renderContext.rect.origin.y), static_cast<float>(renderContext.rect.extent.width), static_cast<float>(renderContext.rect.extent.height), 0.0f, 1.0f };

    gfxRenderPassEncoderSetPipeline(renderContext.renderPassEncoder, *m_pipeline);
    gfxRenderPassEncoderSetViewport(renderContext.renderPassEncoder, &viewport);
    gfxRenderPassEncoderSetScissorRect(renderContext.renderPassEncoder, &renderContext.rect);
}

void Font3dRenderer::Render(const NormalRenderContext& renderContext, const std::shared_ptr<prev::scene::graph::ISceneNode>& node)
{
    if (!node->GetTags().HasAll({ TAG_FONT_3D_RENDER_COMPONENT })) {
        return;
    }

    const auto nodeFontRenderComponent = prev::scene::component::NodeComponentHelper::GetComponent<prev_test::component::font::IFontRenderComponent<prev_test::render::font::WorldSpaceText>>(node);
    if (!nodeFontRenderComponent->IsReady()) {
        return;
    }

    for (const auto& [key, renderableText] : nodeFontRenderComponent->GetRenderableTexts()) {
        // Text mesh faces +Z in model space (TextMeshFactory uses Y-down layout, shader negates Y → face normal becomes +Z).
        // For non-billboard text, rotate 180° around Y so it faces -Z (toward the default camera direction).
        // For billboard text, inverse view rotation naturally aligns +Z toward the camera.
        static const glm::quat kFaceNegZ = glm::angleAxis(glm::pi<float>(), glm::vec3(0.0f, 1.0f, 0.0f));
        const glm::quat finalOrientation = renderableText.text->IsAlwaysFacingCamera()
            ? glm::inverse(glm::quat_cast(renderContext.viewMatrices[0])) * renderableText.text->GetOrientation()
            : renderableText.text->GetOrientation() * kFaceNegZ;

        auto& uboVS = m_uniformsPoolVS->Next();

        UniformsVS uniformsVS{};
        uniformsVS.modelMatrix = prev::util::math::CreateTransformationMatrix(renderableText.text->GetPosition(), finalOrientation);
        for (uint32_t i = 0; i < renderContext.cameraCount; ++i) {
            uniformsVS.viewMatrices[i] = renderContext.viewMatrices[i];
            uniformsVS.projectionMatrices[i] = renderContext.projectionMatrices[i];
        }
        uniformsVS.clipPlane = renderContext.clipPlane;
        uboVS.Write(uniformsVS);

        auto& uboFS = m_uniformsPoolFS->Next();

        UniformsFS uniformsFS{};
        uniformsFS.color = renderableText.text->GetColor();
        uniformsFS.width = glm::vec4(renderableText.text->GetWidth());
        uniformsFS.edge = glm::vec4(renderableText.text->GetEdge());
        uniformsFS.bias = glm::vec4(0.0f, 0.0f, 0.0f, 0.0f);
        uniformsFS.borderWidth = glm::vec4(renderableText.text->GetBorderWidth());
        uniformsFS.borderEdge = glm::vec4(renderableText.text->GetBorderEdge());
        uniformsFS.hasEffect = renderableText.text->HasEffect() ? 1 : 0;
        uniformsFS.outlineColor = glm::vec4(renderableText.text->GetOutlineColor(), 1.0f);
        uniformsFS.outlineOffset = glm::vec4(renderableText.text->GetOutlineOffset(), 0.0f, 1.0f);
        uboFS.Write(uniformsFS);

        m_shader->Bind("alphaTexture", nodeFontRenderComponent->GetFontMetadata()->GetImageBuffer()->GetTextureView());
        m_shader->Bind("alphaSampler", *m_alphaSampler);
        m_shader->Bind("uboVS", uboVS);
        m_shader->Bind("uboFS", uboFS);

        const GfxBindGroup descriptorSet = m_shader->UpdateNextBindGroup();
        const uint64_t vertexOffset = 0;
        const uint64_t vertexRange = renderableText.model->GetVertexBuffer()->GetSize() - vertexOffset;
        gfxRenderPassEncoderSetVertexBuffer(renderContext.renderPassEncoder, 0, *renderableText.model->GetVertexBuffer(), vertexOffset, vertexRange);
        gfxRenderPassEncoderSetIndexBuffer(renderContext.renderPassEncoder, *renderableText.model->GetIndexBuffer(), GFX_INDEX_FORMAT_UINT32, 0, renderableText.model->GetIndexBuffer()->GetSize());
        gfxRenderPassEncoderSetBindGroup(renderContext.renderPassEncoder, 0, descriptorSet, nullptr, 0);

        gfxRenderPassEncoderDrawIndexed(renderContext.renderPassEncoder, renderableText.model->GetMesh()->GetIndicesCount(), 1, 0, 0, 0);
    }
}

void Font3dRenderer::PostRender(const NormalRenderContext& renderContext)
{
}

void Font3dRenderer::EndFrame(const NormalRenderContext& renderContext)
{
    m_shader->EndFrame();
    m_uniformsPoolVS->EndFrame();
    m_uniformsPoolFS->EndFrame();
}

void Font3dRenderer::ShutDown()
{
    m_alphaSampler.reset();

    m_uniformsPoolFS.reset();
    m_uniformsPoolVS.reset();

    m_pipeline.reset();
    m_shader.reset();
}
} // namespace prev_test::render::renderer::font
