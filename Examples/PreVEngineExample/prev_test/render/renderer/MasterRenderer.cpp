#include "MasterRenderer.h"
#include "CommandBuffersGroupFactory.h"
#include "animation/AnimationConeStepMappedRenderer.h"
#include "animation/AnimationNormalMappedRenderer.h"
#include "animation/AnimationRenderer.h"
#include "animation/AnimationTexturelessRenderer.h"
#include "debug/BoundingVolumeDebugRenderer.h"
#include "debug/RayCastDebugRenderer.h"
#include "debug/SelectionDebugRenderer.h"
#include "debug/ShadowMapDebugRenderer.h"
#include "debug/TextureDebugRenderer.h"
#include "font/Font3dRenderer.h"
#include "font/FontRenderer.h"
#include "normal/ConeStepMappedRenderer.h"
#include "normal/DefaultRenderer.h"
#include "normal/NormalMappedRenderer.h"
#include "normal/TexturelessRenderer.h"
#include "particle/ParticlesRenderer.h"
#include "shadow/AnimationBumpMappedShadowsRenderer.h"
#include "shadow/AnimationShadowsRenderer.h"
#include "shadow/BumpMappedShadowsRenderer.h"
#include "shadow/DefaultShadowsRenderer.h"
#include "shadow/TerrainBumpMappedShadowsRenderer.h"
#include "shadow/TerrainShadowsRenderer.h"
#include "sky/LensFlareRenderer.h"
#include "sky/SkyBoxRenderer.h"
#include "sky/SkyRenderer.h"
#include "sky/SunRenderer.h"
#include "terrain/TerrainConeStepMappedRenderer.h"
#include "terrain/TerrainNormalMappedRenderer.h"
#include "terrain/TerrainRenderer.h"
#include "water/WaterRenderer.h"
#ifdef ENABLE_XR
#include "xr/HandTrackingRenderer.h"
#endif

#include "../../Tags.h"
#include "../../component/camera/ICameraComponent.h"
#include "../../component/common/IOffScreenRenderPassComponent.h"
#include "../../component/shadow/IShadowsComponent.h"
#include "../../component/water/IWaterComponent.h"
#include "../../component/water/WaterCommon.h"

#include <prev/core/Formats.h>
#include <prev/scene/component/NodeComponentHelper.h>
#include <prev/util/intersection/Frustum.h>

namespace prev_test::render::renderer {
MasterRenderer::MasterRenderer(prev::core::device::Device& device, prev::render::pass::RenderPass& renderPass, prev::scene::IScene& scene, uint32_t swapchainImageCount, uint32_t viewCount, bool colorManaged)
    : m_device{ device }
    , m_defaultRenderPass{ renderPass }
    , m_scene{ scene }
    , m_swapchainImageCount{ swapchainImageCount }
    , m_viewCount{ viewCount }
    , m_encodeSrgb{ colorManaged && !prev::core::format::IsSrgb(renderPass.GetColorFormat()) }
{
}

void MasterRenderer::Init()
{
    InitDefault();
    InitDebug();
    InitShadows();
    InitReflection();
    InitRefraction();
}

prev::render::FrameSubmitSync MasterRenderer::Render(const prev::render::RenderContext& renderContext, const prev::scene::IScene& scene)
{
    // Shadows render pass
    RenderShadows(renderContext, scene.GetRootNode());

    // Reflection
    RenderSceneReflection(renderContext, scene.GetRootNode());

    // Refraction
    RenderSceneRefraction(renderContext, scene.GetRootNode());

    // Default Scene Render
    RenderScene(renderContext, scene.GetRootNode());

#ifndef ANDROID
    // Debug quad with shadowMap
    // RenderDebug(renderContext, scene->GetRootNode());
#endif

    return {};
}

void MasterRenderer::ShutDown()
{
    ShutDownRefraction();
    ShutDownReflection();
    ShutDownShadows();
    ShutDownDebug();
    ShutDownDefault();
}

void MasterRenderer::operator()(const prev::input::keyboard::KeyEvent& keyEvent)
{
    if (keyEvent.action == prev::input::keyboard::KeyActionType::PRESS) {
        if (keyEvent.keyCode == prev::input::keyboard::KeyCode::KEY_R) {
            m_device.WaitIdle();

            ShutDown();
            Init();
        }
    }
}

void MasterRenderer::InitDefault()
{
    m_defaultRenderers.emplace_back(std::make_unique<prev_test::render::renderer::sky::SkyBoxRenderer>(m_device, m_defaultRenderPass, m_scene, m_encodeSrgb));
    m_defaultRenderers.emplace_back(std::make_unique<prev_test::render::renderer::sky::SkyRenderer>(m_device, m_defaultRenderPass, m_scene, m_encodeSrgb));
    m_defaultRenderers.emplace_back(std::make_unique<prev_test::render::renderer::normal::DefaultRenderer>(m_device, m_defaultRenderPass, m_scene, m_encodeSrgb));
    m_defaultRenderers.emplace_back(std::make_unique<prev_test::render::renderer::normal::TexturelessRenderer>(m_device, m_defaultRenderPass, m_scene, m_encodeSrgb));
    m_defaultRenderers.emplace_back(std::make_unique<prev_test::render::renderer::normal::NormalMappedRenderer>(m_device, m_defaultRenderPass, m_scene, m_encodeSrgb));
    m_defaultRenderers.emplace_back(std::make_unique<prev_test::render::renderer::normal::ConeStepMappedRenderer>(m_device, m_defaultRenderPass, m_scene, m_encodeSrgb));
    m_defaultRenderers.emplace_back(std::make_unique<prev_test::render::renderer::terrain::TerrainRenderer>(m_device, m_defaultRenderPass, m_scene, m_encodeSrgb));
    m_defaultRenderers.emplace_back(std::make_unique<prev_test::render::renderer::terrain::TerrainNormalMappedRenderer>(m_device, m_defaultRenderPass, m_scene, m_encodeSrgb));
    m_defaultRenderers.emplace_back(std::make_unique<prev_test::render::renderer::terrain::TerrainConeStepMappedRenderer>(m_device, m_defaultRenderPass, m_scene, m_encodeSrgb));
    m_defaultRenderers.emplace_back(std::make_unique<prev_test::render::renderer::animation::AnimationRenderer>(m_device, m_defaultRenderPass, m_scene, m_encodeSrgb));
    m_defaultRenderers.emplace_back(std::make_unique<prev_test::render::renderer::animation::AnimationTexturelessRenderer>(m_device, m_defaultRenderPass, m_scene, m_encodeSrgb));
    m_defaultRenderers.emplace_back(std::make_unique<prev_test::render::renderer::animation::AnimationNormalMappedRenderer>(m_device, m_defaultRenderPass, m_scene, m_encodeSrgb));
    m_defaultRenderers.emplace_back(std::make_unique<prev_test::render::renderer::animation::AnimationConeStepMappedRenderer>(m_device, m_defaultRenderPass, m_scene, m_encodeSrgb));
    m_defaultRenderers.emplace_back(std::make_unique<prev_test::render::renderer::water::WaterRenderer>(m_device, m_defaultRenderPass, m_scene, m_encodeSrgb));
    m_defaultRenderers.emplace_back(std::make_unique<prev_test::render::renderer::font::FontRenderer>(m_device, m_defaultRenderPass, m_scene, m_encodeSrgb));
    m_defaultRenderers.emplace_back(std::make_unique<prev_test::render::renderer::font::Font3dRenderer>(m_device, m_defaultRenderPass, m_scene, m_encodeSrgb));
    m_defaultRenderers.emplace_back(std::make_unique<prev_test::render::renderer::particle::ParticlesRenderer>(m_device, m_defaultRenderPass, m_scene, m_encodeSrgb));
#ifdef RENDER_BOUNDING_VOLUMES
    m_defaultRenderers.emplace_back(std::make_unique<prev_test::render::renderer::debug::BoundingVolumeDebugRenderer>(m_device, m_defaultRenderPass, m_scene, m_encodeSrgb));
#endif
#ifdef RENDER_RAYCASTS
    m_defaultRenderers.emplace_back(std::make_unique<prev_test::render::renderer::debug::RayCastDebugRenderer>(m_device, m_defaultRenderPass, m_scene, m_encodeSrgb));
#endif
#ifdef RENDER_SELECTION
    m_defaultRenderers.emplace_back(std::make_unique<prev_test::render::renderer::debug::SelectionDebugRenderer>(m_device, m_defaultRenderPass, m_scene, m_encodeSrgb));
#endif
#ifdef ENABLE_XR
    m_defaultRenderers.emplace_back(std::make_unique<prev_test::render::renderer::xr::HandTrackingRenderer>(m_device, m_defaultRenderPass, m_scene, m_encodeSrgb));
#endif
    m_defaultRenderers.emplace_back(std::make_unique<prev_test::render::renderer::sky::SunRenderer>(m_device, m_defaultRenderPass, m_scene, m_encodeSrgb));
    m_defaultRenderers.emplace_back(std::make_unique<prev_test::render::renderer::sky::LensFlareRenderer>(m_device, m_defaultRenderPass, m_scene, m_encodeSrgb));

    for (auto& renderer : m_defaultRenderers) {
        renderer->Init();
    }

#ifdef PARALLEL_COMMAND_RECORDING
    m_defaultCommandBuffersGroup = CommandBuffersGroupFactory{}.CreateGroup(m_device, m_defaultRenderPass, m_swapchainImageCount, static_cast<uint32_t>(m_defaultRenderers.size()));
#endif
}

void MasterRenderer::ShutDownDefault()
{
#ifdef PARALLEL_COMMAND_RECORDING
    m_defaultCommandBuffersGroup.reset();
#endif

    for (auto it = m_defaultRenderers.rbegin(); it != m_defaultRenderers.rend(); ++it) {
        (*it)->ShutDown();
    }

    m_defaultRenderers.clear();
}

void MasterRenderer::InitDebug()
{
    // m_debugRenderers.emplace_back(std::make_unique<prev_test::render::renderer::debug::ShadowMapDebugRenderer>(m_device, m_defaultRenderPass, m_scene, m_encodeSrgb));
    m_debugRenderers.emplace_back(std::make_unique<prev_test::render::renderer::debug::TextureDebugRenderer>(m_device, m_defaultRenderPass, m_scene, m_encodeSrgb));

    for (auto& renderer : m_debugRenderers) {
        renderer->Init();
    }

#ifdef PARALLEL_COMMAND_RECORDING
    m_debugCommandBuffersGroup = CommandBuffersGroupFactory{}.CreateGroup(m_device, m_defaultRenderPass, m_swapchainImageCount, static_cast<uint32_t>(m_debugRenderers.size()));
#endif
}

void MasterRenderer::ShutDownDebug()
{
#ifdef PARALLEL_COMMAND_RECORDING
    m_debugCommandBuffersGroup.reset();
#endif

    for (auto it = m_debugRenderers.rbegin(); it != m_debugRenderers.rend(); ++it) {
        (*it)->ShutDown();
    }

    m_debugRenderers.clear();
}

void MasterRenderer::InitShadows()
{
    const auto shadowsComponent{ prev::scene::component::NodeComponentHelper::Find<prev_test::component::shadow::IShadowsComponent>(m_scene.GetRootNode(), { TAG_SHADOW }) };

    m_shadowRenderers.emplace_back(std::make_unique<prev_test::render::renderer::shadow::DefaultShadowsRenderer>(m_device, *shadowsComponent->GetRenderPass(), m_scene));
    m_shadowRenderers.emplace_back(std::make_unique<prev_test::render::renderer::shadow::BumpMappedShadowsRenderer>(m_device, *shadowsComponent->GetRenderPass(), m_scene));
    m_shadowRenderers.emplace_back(std::make_unique<prev_test::render::renderer::shadow::TerrainShadowsRenderer>(m_device, *shadowsComponent->GetRenderPass(), m_scene));
    m_shadowRenderers.emplace_back(std::make_unique<prev_test::render::renderer::shadow::TerrainBumpMappedShadowsRenderer>(m_device, *shadowsComponent->GetRenderPass(), m_scene));
    m_shadowRenderers.emplace_back(std::make_unique<prev_test::render::renderer::shadow::AnimationShadowsRenderer>(m_device, *shadowsComponent->GetRenderPass(), m_scene));
    m_shadowRenderers.emplace_back(std::make_unique<prev_test::render::renderer::shadow::AnimationBumpMappedShadowsRenderer>(m_device, *shadowsComponent->GetRenderPass(), m_scene));

    for (auto& renderer : m_shadowRenderers) {
        renderer->Init();
    }

#ifdef PARALLEL_COMMAND_RECORDING
    m_shadowsCommandBufferGroups.resize(prev_test::component::shadow::CASCADES_COUNT);
    for (uint32_t i = 0; i < prev_test::component::shadow::CASCADES_COUNT; ++i) {
        m_shadowsCommandBufferGroups[i] = CommandBuffersGroupFactory{}.CreateGroup(m_device, *shadowsComponent->GetRenderPass(), m_swapchainImageCount, static_cast<uint32_t>(m_shadowRenderers.size()));
    }
#endif
}

void MasterRenderer::ShutDownShadows()
{
#ifdef PARALLEL_COMMAND_RECORDING
    m_shadowsCommandBufferGroups.clear();
#endif

    for (auto it = m_shadowRenderers.rbegin(); it != m_shadowRenderers.rend(); ++it) {
        (*it)->ShutDown();
    }

    m_shadowRenderers.clear();
}

void MasterRenderer::InitReflection()
{
    const auto reflectionComponent{ prev::scene::component::NodeComponentHelper::Find<prev_test::component::common::IOffScreenRenderPassComponent>(m_scene.GetRootNode(), { TAG_WATER_REFLECTION_RENDER_COMPONENT }) };
    const bool encodeSrgb{ false }; // the water samples this texture as linear

    m_reflectionRenderers.emplace_back(std::make_unique<prev_test::render::renderer::sky::SkyBoxRenderer>(m_device, *reflectionComponent->GetRenderPass(), m_scene, encodeSrgb));
    m_reflectionRenderers.emplace_back(std::make_unique<prev_test::render::renderer::sky::SkyRenderer>(m_device, *reflectionComponent->GetRenderPass(), m_scene, encodeSrgb));
    m_reflectionRenderers.emplace_back(std::make_unique<prev_test::render::renderer::normal::DefaultRenderer>(m_device, *reflectionComponent->GetRenderPass(), m_scene, encodeSrgb));
    m_reflectionRenderers.emplace_back(std::make_unique<prev_test::render::renderer::normal::TexturelessRenderer>(m_device, *reflectionComponent->GetRenderPass(), m_scene, encodeSrgb));
    m_reflectionRenderers.emplace_back(std::make_unique<prev_test::render::renderer::normal::NormalMappedRenderer>(m_device, *reflectionComponent->GetRenderPass(), m_scene, encodeSrgb));
    m_reflectionRenderers.emplace_back(std::make_unique<prev_test::render::renderer::normal::ConeStepMappedRenderer>(m_device, *reflectionComponent->GetRenderPass(), m_scene, encodeSrgb));
    m_reflectionRenderers.emplace_back(std::make_unique<prev_test::render::renderer::terrain::TerrainRenderer>(m_device, *reflectionComponent->GetRenderPass(), m_scene, encodeSrgb));
    m_reflectionRenderers.emplace_back(std::make_unique<prev_test::render::renderer::terrain::TerrainNormalMappedRenderer>(m_device, *reflectionComponent->GetRenderPass(), m_scene, encodeSrgb));
    m_reflectionRenderers.emplace_back(std::make_unique<prev_test::render::renderer::terrain::TerrainConeStepMappedRenderer>(m_device, *reflectionComponent->GetRenderPass(), m_scene, encodeSrgb));
    m_reflectionRenderers.emplace_back(std::make_unique<prev_test::render::renderer::animation::AnimationRenderer>(m_device, *reflectionComponent->GetRenderPass(), m_scene, encodeSrgb));
    m_reflectionRenderers.emplace_back(std::make_unique<prev_test::render::renderer::animation::AnimationTexturelessRenderer>(m_device, *reflectionComponent->GetRenderPass(), m_scene, encodeSrgb));
    m_reflectionRenderers.emplace_back(std::make_unique<prev_test::render::renderer::animation::AnimationNormalMappedRenderer>(m_device, *reflectionComponent->GetRenderPass(), m_scene, encodeSrgb));
    m_reflectionRenderers.emplace_back(std::make_unique<prev_test::render::renderer::animation::AnimationConeStepMappedRenderer>(m_device, *reflectionComponent->GetRenderPass(), m_scene, encodeSrgb));
    m_reflectionRenderers.emplace_back(std::make_unique<prev_test::render::renderer::particle::ParticlesRenderer>(m_device, *reflectionComponent->GetRenderPass(), m_scene, encodeSrgb));

    for (auto& renderer : m_reflectionRenderers) {
        renderer->Init();
    }

#ifdef PARALLEL_COMMAND_RECORDING
    m_reflectionCommandBufferGroups = CommandBuffersGroupFactory{}.CreateGroup(m_device, *reflectionComponent->GetRenderPass(), m_swapchainImageCount, static_cast<uint32_t>(m_reflectionRenderers.size()));
#endif
}

void MasterRenderer::ShutDownReflection()
{
#ifdef PARALLEL_COMMAND_RECORDING
    m_reflectionCommandBufferGroups.reset();
#endif

    for (auto it = m_reflectionRenderers.rbegin(); it != m_reflectionRenderers.rend(); ++it) {
        (*it)->ShutDown();
    }

    m_reflectionRenderers.clear();
}

void MasterRenderer::InitRefraction()
{
    const auto refractionComponent{ prev::scene::component::NodeComponentHelper::Find<prev_test::component::common::IOffScreenRenderPassComponent>(m_scene.GetRootNode(), { TAG_WATER_REFRACTION_RENDER_COMPONENT }) };
    const bool encodeSrgb{ false }; // the water samples this texture as linear

    m_refractionRenderers.emplace_back(std::make_unique<prev_test::render::renderer::sky::SkyBoxRenderer>(m_device, *refractionComponent->GetRenderPass(), m_scene, encodeSrgb));
    m_refractionRenderers.emplace_back(std::make_unique<prev_test::render::renderer::sky::SkyRenderer>(m_device, *refractionComponent->GetRenderPass(), m_scene, encodeSrgb));
    m_refractionRenderers.emplace_back(std::make_unique<prev_test::render::renderer::normal::DefaultRenderer>(m_device, *refractionComponent->GetRenderPass(), m_scene, encodeSrgb));
    m_refractionRenderers.emplace_back(std::make_unique<prev_test::render::renderer::normal::TexturelessRenderer>(m_device, *refractionComponent->GetRenderPass(), m_scene, encodeSrgb));
    m_refractionRenderers.emplace_back(std::make_unique<prev_test::render::renderer::normal::NormalMappedRenderer>(m_device, *refractionComponent->GetRenderPass(), m_scene, encodeSrgb));
    m_refractionRenderers.emplace_back(std::make_unique<prev_test::render::renderer::normal::ConeStepMappedRenderer>(m_device, *refractionComponent->GetRenderPass(), m_scene, encodeSrgb));
    m_refractionRenderers.emplace_back(std::make_unique<prev_test::render::renderer::terrain::TerrainRenderer>(m_device, *refractionComponent->GetRenderPass(), m_scene, encodeSrgb));
    m_refractionRenderers.emplace_back(std::make_unique<prev_test::render::renderer::terrain::TerrainNormalMappedRenderer>(m_device, *refractionComponent->GetRenderPass(), m_scene, encodeSrgb));
    m_refractionRenderers.emplace_back(std::make_unique<prev_test::render::renderer::terrain::TerrainConeStepMappedRenderer>(m_device, *refractionComponent->GetRenderPass(), m_scene, encodeSrgb));
    m_refractionRenderers.emplace_back(std::make_unique<prev_test::render::renderer::animation::AnimationRenderer>(m_device, *refractionComponent->GetRenderPass(), m_scene, encodeSrgb));
    m_refractionRenderers.emplace_back(std::make_unique<prev_test::render::renderer::animation::AnimationTexturelessRenderer>(m_device, *refractionComponent->GetRenderPass(), m_scene, encodeSrgb));
    m_refractionRenderers.emplace_back(std::make_unique<prev_test::render::renderer::animation::AnimationNormalMappedRenderer>(m_device, *refractionComponent->GetRenderPass(), m_scene, encodeSrgb));
    m_refractionRenderers.emplace_back(std::make_unique<prev_test::render::renderer::animation::AnimationConeStepMappedRenderer>(m_device, *refractionComponent->GetRenderPass(), m_scene, encodeSrgb));
    m_refractionRenderers.emplace_back(std::make_unique<prev_test::render::renderer::particle::ParticlesRenderer>(m_device, *refractionComponent->GetRenderPass(), m_scene, encodeSrgb));

    for (auto& renderer : m_refractionRenderers) {
        renderer->Init();
    }

#ifdef PARALLEL_COMMAND_RECORDING
    m_refractionCommandBufferGroups = CommandBuffersGroupFactory{}.CreateGroup(m_device, *refractionComponent->GetRenderPass(), m_swapchainImageCount, static_cast<uint32_t>(m_refractionRenderers.size()));
#endif
}

void MasterRenderer::ShutDownRefraction()
{
#ifdef PARALLEL_COMMAND_RECORDING
    m_refractionCommandBufferGroups.reset();
#endif

    for (auto it = m_refractionRenderers.rbegin(); it != m_refractionRenderers.rend(); ++it) {
        (*it)->ShutDown();
    }

    m_refractionRenderers.clear();
}

void MasterRenderer::RenderShadows(const prev::render::RenderContext& renderContext, const std::shared_ptr<prev::scene::graph::ISceneNode>& root)
{
    const auto shadows{ prev::scene::component::NodeComponentHelper::Find<prev_test::component::shadow::IShadowsComponent>(m_scene.GetRootNode(), { TAG_SHADOW }) };

    for (uint32_t cascadeIndex = 0; cascadeIndex < prev_test::component::shadow::CASCADES_COUNT; ++cascadeIndex) {

        const auto& cascadeRenderData{ shadows->GetCascadeRenderData(cascadeIndex) };
        const auto& cascadeFrameData{ shadows->GetCascadeFrameData(cascadeIndex) };

        // For WebGPU: cancel the Vulkan Y-flip so the shadow map renders with correct orientation.
        // The lookup (GetBiasedViewProjectionMatrix) still uses the original projection, so the UVs
        // remain consistent with the Vulkan-oriented shadow map content.
        auto shadowProjection{ cascadeFrameData.projectionMatrix };
        shadowProjection = AdjustProjection(shadowProjection);

        const prev::render::RenderContext customRenderContextBase{ *cascadeRenderData.framebuffer, renderContext.commandEncoder, renderContext.frameInFlightIndex, { { 0, 0 }, shadows->GetExtent() } };
        const ShadowsRenderContext customRenderContext{ customRenderContextBase, cascadeFrameData.viewMatrix, shadowProjection, cascadeIndex, prev::util::intersection::Frustum{ shadowProjection, cascadeFrameData.viewMatrix } };

#ifdef PARALLEL_COMMAND_RECORDING
        const auto& cascadeCommandBuffers{ m_shadowsCommandBufferGroups[cascadeIndex]->GetEncoders(customRenderContext.frameInFlightIndex) };
        RenderParallel(*shadows->GetRenderPass(), customRenderContext, root, m_shadowRenderers, cascadeCommandBuffers);
#else
        RenderSerial(*shadows->GetRenderPass(), customRenderContext, root, m_shadowRenderers);
#endif
    }
}

void MasterRenderer::RenderSceneReflection(const prev::render::RenderContext& renderContext, const std::shared_ptr<prev::scene::graph::ISceneNode>& root)
{
    const auto reflectionComponent{ prev::scene::component::NodeComponentHelper::Find<prev_test::component::common::IOffScreenRenderPassComponent>(m_scene.GetRootNode(), { TAG_WATER_REFLECTION_RENDER_COMPONENT }) };
    const auto cameraComponents{ prev::scene::component::NodeComponentHelper::FindAll<prev_test::component::camera::ICameraComponent>(m_scene.GetRootNode(), { TAG_MAIN_CAMERA }) };

    const prev::render::RenderContext customRenderContextBase{ reflectionComponent->GetFrameBuffer(), renderContext.commandEncoder, renderContext.frameInFlightIndex, { { 0, 0 }, reflectionComponent->GetExtent() }, 0, 1, renderContext.colorManaged };
    const uint32_t viewCount{ renderContext.viewCount };
    NormalRenderContext customRenderContext{
        customRenderContextBase,
        glm::vec4(0.0f, 1.0f, 0.0f, -(prev_test::component::water::WATER_LEVEL + prev_test::component::water::WATER_CLIP_PLANE_OFFSET)),
        viewCount
    };

    for (uint32_t slot = 0; slot < viewCount; ++slot) {
        const uint32_t eye{ renderContext.viewOffset + slot };
        const auto& cameraComponent{ cameraComponents[eye] };

        const auto& cameraPosition{ cameraComponent->GetPosition() };
        const auto cameraViewPosition{ cameraComponent->GetPosition() + cameraComponent->GetForwardDirection() };

        const float cameraPositionOffset{ 2.0f * (cameraPosition.y - prev_test::component::water::WATER_LEVEL) };
        const float cameraViewOffset{ 2.0f * (cameraViewPosition.y - prev_test::component::water::WATER_LEVEL) };

        const glm::vec3 newCameraPosition{ cameraPosition.x, cameraPosition.y - cameraPositionOffset, cameraPosition.z };
        const glm::vec3 newCameraViewPosition{ cameraViewPosition.x, cameraViewPosition.y - cameraViewOffset, cameraViewPosition.z };

        const auto reflectedUpDirection{ glm::reflect(-cameraComponent->GetUpDirection(), cameraComponent->GetDefaultUpDirection()) };

        const glm::mat4 viewMatrix{ glm::lookAt(newCameraPosition, newCameraViewPosition, reflectedUpDirection) };
        const glm::mat4 projectionMatrix{ AdjustProjection(cameraComponent->GetViewFrustum().CreateProjectionMatrix()) };

        customRenderContext.nearFarClippingPlanes[slot] = glm::vec2(cameraComponent->GetViewFrustum().GetNearClippingPlane(), cameraComponent->GetViewFrustum().GetFarClippingPlane());
        customRenderContext.viewMatrices[slot] = viewMatrix;
        customRenderContext.projectionMatrices[slot] = projectionMatrix;
        customRenderContext.cameraPositions[slot] = newCameraPosition;
        customRenderContext.frustums[slot] = prev::util::intersection::Frustum{ projectionMatrix, viewMatrix };
    }

#ifdef PARALLEL_COMMAND_RECORDING
    const auto& commandBuffers{ m_reflectionCommandBufferGroups->GetEncoders(customRenderContext.frameInFlightIndex) };
    RenderParallel(*reflectionComponent->GetRenderPass(), customRenderContext, root, m_reflectionRenderers, commandBuffers);
#else
    RenderSerial(*reflectionComponent->GetRenderPass(), customRenderContext, root, m_reflectionRenderers);
#endif
}

void MasterRenderer::RenderSceneRefraction(const prev::render::RenderContext& renderContext, const std::shared_ptr<prev::scene::graph::ISceneNode>& root)
{
    const auto refractionComponent{ prev::scene::component::NodeComponentHelper::Find<prev_test::component::common::IOffScreenRenderPassComponent>(m_scene.GetRootNode(), { TAG_WATER_REFRACTION_RENDER_COMPONENT }) };
    const auto cameraComponents{ prev::scene::component::NodeComponentHelper::FindAll<prev_test::component::camera::ICameraComponent>(m_scene.GetRootNode(), { TAG_MAIN_CAMERA }) };

    const prev::render::RenderContext customRenderContextBase{ refractionComponent->GetFrameBuffer(), renderContext.commandEncoder, renderContext.frameInFlightIndex, { { 0, 0 }, refractionComponent->GetExtent() }, 0, 1, renderContext.colorManaged };

    const uint32_t viewCount{ renderContext.viewCount };
    NormalRenderContext customRenderContext{
        customRenderContextBase,
        glm::vec4(0.0f, -1.0f, 0.0f, prev_test::component::water::WATER_LEVEL + prev_test::component::water::WATER_CLIP_PLANE_OFFSET),
        viewCount
    };

    for (uint32_t slot = 0; slot < viewCount; ++slot) {
        const uint32_t eye{ renderContext.viewOffset + slot };
        const auto& cameraComponent{ cameraComponents[eye] };

        const auto& viewMatrix{ cameraComponent->LookAt() };
        const auto projectionMatrix{ AdjustProjection(cameraComponent->GetViewFrustum().CreateProjectionMatrix()) };

        customRenderContext.nearFarClippingPlanes[slot] = glm::vec2(cameraComponent->GetViewFrustum().GetNearClippingPlane(), cameraComponent->GetViewFrustum().GetFarClippingPlane());
        customRenderContext.viewMatrices[slot] = viewMatrix;
        customRenderContext.projectionMatrices[slot] = projectionMatrix;
        customRenderContext.cameraPositions[slot] = cameraComponent->GetPosition();
        customRenderContext.frustums[slot] = prev::util::intersection::Frustum{ projectionMatrix, viewMatrix };
    }

#ifdef PARALLEL_COMMAND_RECORDING
    const auto& commandBuffers{ m_refractionCommandBufferGroups->GetEncoders(customRenderContext.frameInFlightIndex) };
    RenderParallel(*refractionComponent->GetRenderPass(), customRenderContext, root, m_refractionRenderers, commandBuffers);
#else
    RenderSerial(*refractionComponent->GetRenderPass(), customRenderContext, root, m_refractionRenderers);
#endif
}

void MasterRenderer::RenderScene(const prev::render::RenderContext& renderContext, const std::shared_ptr<prev::scene::graph::ISceneNode>& root)
{
    const auto cameraComponents{ prev::scene::component::NodeComponentHelper::FindAll<prev_test::component::camera::ICameraComponent>(m_scene.GetRootNode(), { TAG_MAIN_CAMERA }) };

    const uint32_t viewCount{ renderContext.viewCount };
    NormalRenderContext customRenderContext{
        renderContext,
        DEFAULT_CLIP_PLANE,
        viewCount
    };

    for (uint32_t slot = 0; slot < viewCount; ++slot) {
        const uint32_t eye{ renderContext.viewOffset + slot };
        const auto& cameraComponent{ cameraComponents[eye] };

        const auto& viewMatrix{ cameraComponent->LookAt() };
        const auto projectionMatrix{ AdjustProjection(cameraComponent->GetViewFrustum().CreateProjectionMatrix()) };

        customRenderContext.nearFarClippingPlanes[slot] = glm::vec2(cameraComponent->GetViewFrustum().GetNearClippingPlane(), cameraComponent->GetViewFrustum().GetFarClippingPlane());
        customRenderContext.viewMatrices[slot] = viewMatrix;
        customRenderContext.projectionMatrices[slot] = projectionMatrix;
        customRenderContext.cameraPositions[slot] = cameraComponent->GetPosition();
        customRenderContext.frustums[slot] = prev::util::intersection::Frustum{ projectionMatrix, viewMatrix };
    }

#ifdef PARALLEL_COMMAND_RECORDING
    const auto& defaultCommandBuffers{ m_defaultCommandBuffersGroup->GetEncoders(customRenderContext.frameInFlightIndex) };
    RenderParallel(m_defaultRenderPass, customRenderContext, root, m_defaultRenderers, defaultCommandBuffers);
#else
    RenderSerial(m_defaultRenderPass, customRenderContext, root, m_defaultRenderers);
#endif
}

void MasterRenderer::RenderDebug(const prev::render::RenderContext& renderContext, const std::shared_ptr<prev::scene::graph::ISceneNode>& root)
{
    const prev::render::RenderContext customRenderContext{ renderContext.frameBuffer, renderContext.commandEncoder, renderContext.frameInFlightIndex, { { 0, 0 }, { renderContext.rect.extent.width / 2, renderContext.rect.extent.height / 2 } }, 0, 1, renderContext.colorManaged };

#ifdef PARALLEL_COMMAND_RECORDING
    const auto& debugCommandBuffers{ m_debugCommandBuffersGroup->GetEncoders(customRenderContext.frameInFlightIndex) };
    RenderParallel(m_defaultRenderPass, customRenderContext, root, m_debugRenderers, debugCommandBuffers);
#else
    RenderSerial(m_defaultRenderPass, customRenderContext, root, m_debugRenderers);
#endif
}

glm::mat4 MasterRenderer::AdjustProjection(const glm::mat4& projection) const
{
    if (m_device.GetAdapter().GetInfo().backend == GFX_BACKEND_WEBGPU) {
        glm::mat4 result = projection;
        result[1][1] *= -1.0f; // Undo Vulkan Y-flip; WebGPU clip space is Y-up
        return result;
    }
    return projection;
}
} // namespace prev_test::render::renderer