#include "EngineImpl.h"

#include "../../Formats.h"

#include "../../../common/Logger.h"
#include "../../../input/gamepad/GamepadBackendFactory.h"
#include "../../../render/pass/RenderPassBuilder.h"
#include "../../../render/swapchain/SwapchainFactory.h"
#include "../../../util/MathUtils.h"
#include "../../../window/Window.h"

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#include <chrono>
#include <stdexcept>
#include <thread>
#include <vector>

namespace prev::core::engine::impl {
EngineImpl::EngineImpl(const Config& config, const prev::scene::ISceneFactory& sceneFactory, const prev::render::IRootRendererFactory& rootRendererFactory)
    : m_config{ config }
    , m_sceneFactory{ sceneFactory }
    , m_rootRendererFactory{ rootRendererFactory }
{
#if defined(GFX_HEADLESS_BUILD)
    if (m_config.windowSystem != prev::window::WindowSystem::Headless) {
        LOGW("BUILD_HEADLESS: no windowing system compiled in - forcing headless mode (windowed rendering unavailable)");
    }
    m_config.windowSystem = prev::window::WindowSystem::Headless;
#endif
}

EngineImpl::~EngineImpl()
{
}

prev::scene::IScene& EngineImpl::GetScene() const
{
    return *m_scene;
}

prev::render::IRootRenderer& EngineImpl::GetRootRenderer() const
{
    return *m_rootRenderer;
}

prev::core::device::Device& EngineImpl::GetDevice() const
{
    return *m_device;
}

prev::core::DeferredResourceDestroyer& EngineImpl::GetDeferredResourceDestroyer()
{
    return m_device->GetDeferredResourceDestroyer();
}

prev::core::DeferredResourceUploader& EngineImpl::GetDeferredResourceUploader()
{
    return m_device->GetDeferredResourceUploader();
}

const Config& EngineImpl::GetConfig() const
{
    return m_config;
}

void EngineImpl::ResetScene()
{
    m_scene = m_sceneFactory.CreateScene();
    m_scene->Init();
}

void EngineImpl::ResetRootRenderer()
{
    m_rootRenderer = m_rootRendererFactory.CreateRootRenderer();
    m_rootRenderer->Init();
}

void EngineImpl::ReleaseRootRenderer()
{
    m_rootRenderer->ShutDown();
    m_rootRenderer.reset();
}

void EngineImpl::BeginMainLoop()
{
    ResetTiming();
}

void EngineImpl::EndMainLoop()
{
}

bool EngineImpl::IsFocused() const
{
    return m_window->HasFocus();
}

float EngineImpl::GetCurrentDeltaTime() const
{
    return m_time->GetDelta();
}

// A resize event can come late, or never: a restored window has its old size
void EngineImpl::ReplaceOutdatedSwapchain(GfxResult reason)
{
    if (reason == GFX_RESULT_ERROR_SURFACE_LOST) {
        RecreateSurface();
        return;
    }

    const GfxExtent2D extent{ m_surface->GetInfo(m_device->GetAdapter()).maxExtent };
    if (extent.width == 0 || extent.height == 0) {
        std::this_thread::sleep_for(std::chrono::milliseconds{ 10 }); // minimized: no vsync paces the loop
        return;
    }
    RecreateSwapchain();
}

void EngineImpl::operator()(const prev::window::WindowChangeEvent& windowChangeEvent)
{
    if (!UsesWindowSurface()) {
        return;
    }
    RecreateSurface();
}

void EngineImpl::operator()(const prev::window::WindowResizeEvent& resizeEvent)
{
    if (!UsesWindowSurface()) {
        return;
    }
    RecreateSwapchain();
}

void EngineImpl::operator()(const prev::window::WindowSurfaceLostEvent& surfaceLostEvent)
{
    if (!UsesWindowSurface()) {
        return;
    }
    if (!m_device) {
        return; // surface lost mid-init (before the device exists): nothing to drop yet
    }
    m_device->WaitIdle();
    ReleaseSwapchain();
    m_surface.reset();
    m_device->GetDeferredResourceDestroyer().RetireAll();
}

void EngineImpl::ResetTiming()
{
    m_time = CreateTimeProvider();
    m_fpsCounter = std::make_unique<prev::util::FPSCounter>();
}

void EngineImpl::ResetWindow()
{
    prev::window::WindowCreateInfo windowCreateInfo{};
    windowCreateInfo.windowSystem = m_config.windowSystem;
    windowCreateInfo.title = m_config.appName;
    windowCreateInfo.fullScreen = m_config.fullScreen;
    windowCreateInfo.left = m_config.windowPosition.x;
    windowCreateInfo.top = m_config.windowPosition.y;
    windowCreateInfo.width = m_config.windowSize.x;
    windowCreateInfo.height = m_config.windowSize.y;

    m_window = std::make_unique<prev::window::Window>(windowCreateInfo);
}

void EngineImpl::ResetGamepadManager()
{
    m_gamepadManager = std::make_unique<prev::input::gamepad::GamepadManager>(prev::input::gamepad::GamepadBackendFactory{}.Create(), m_config.gamepadDeadZones);
}

void EngineImpl::ResetSurface()
{
    if (m_config.windowSystem == prev::window::WindowSystem::Headless) {
        return;
    }
    m_surface = std::make_unique<prev::render::surface::Surface>(*m_instance, m_window->GetNativeWindowHandle());
}

void EngineImpl::RecreateSurface()
{
    m_device->WaitIdle();
    ReleaseSwapchain();
    m_surface.reset();
    m_device->GetDeferredResourceDestroyer().RetireAll();
    ResetSurface();
    ResetSwapchain();
}

void EngineImpl::RecreateSwapchain()
{
    m_device->WaitIdle();
    ReleaseSwapchain();
    m_device->GetDeferredResourceDestroyer().RetireAll();
    ResetSwapchain();
}

std::unique_ptr<prev::render::swapchain::ISwapchain> EngineImpl::CreateWindowSwapchain(uint32_t viewCount) const
{
    const auto size{ m_window->GetSize() };
    const GfxExtent2D extent{ size.width, size.height };
    const GfxSurface surface = m_surface ? static_cast<GfxSurface>(*m_surface) : nullptr;

    GfxPresentMode presentMode = GFX_PRESENT_MODE_FIFO;
    if (m_surface) {
        const GfxPresentMode preferred = m_config.VSync ? GFX_PRESENT_MODE_FIFO : GFX_PRESENT_MODE_IMMEDIATE;
        presentMode = m_surface->GetPreferredPresentMode(m_device->GetAdapter(), preferred);
    }

    return prev::render::swapchain::SwapchainFactory{}.Create(
        *m_device,
        *m_renderPass,
        surface,
        extent,
        presentMode,
        m_config.swapchainFrameCount,
        viewCount,
        m_config.maxFramesInFlight);
}

std::unique_ptr<prev::render::pass::RenderPass> EngineImpl::CreateWindowRenderPass(uint32_t viewCount)
{
    const GfxFormat colorFormat = m_surface
        ? m_surface->GetPreferredFormat(m_device->GetAdapter(), m_config.colorManaged)
        : (m_config.colorManaged ? GFX_FORMAT_B8G8R8A8_UNORM_SRGB : GFX_FORMAT_B8G8R8A8_UNORM);

    if (m_config.colorManaged && !prev::core::format::IsSrgb(colorFormat)) {
        LOGW("colorManaged requested but the present surface exposes no sRGB format; the app's shaders apply the sRGB curve");
    }

    const GfxTextureLayout colorLayout = m_config.windowSystem == prev::window::WindowSystem::Headless ? GFX_TEXTURE_LAYOUT_COLOR_ATTACHMENT : GFX_TEXTURE_LAYOUT_PRESENT_SRC;
    const GfxFormat depthFormat = GFX_FORMAT_DEPTH32_FLOAT;
    const GfxSampleCount sampleCount = static_cast<GfxSampleCount>(m_config.samplesCount);

    if (m_config.samplesCount > 1) {
        return CreateDefaultMultisampledRenderPass(*m_device, colorFormat, colorLayout, depthFormat, sampleCount, viewCount, true, false);
    }
    return CreateDefaultRenderPass(*m_device, colorFormat, colorLayout, depthFormat, viewCount, true, false);
}

void EngineImpl::RunWindowFrameLoop(const std::function<bool()>& tick)
{
#ifdef __EMSCRIPTEN__
    // The tick outlives this call (fires after the unwind); one main loop per program, so a static fits.
    static std::function<bool()> s_frameTick;
    s_frameTick = tick;
    emscripten_set_main_loop_arg(
        [](void*) {
            static bool announced{ false };
            if (!s_frameTick()) {
                emscripten_cancel_main_loop();
                // The app closed itself (quit from its own UI): the PAGE owns what that means -
                // announce it and let the embedding page react (reload, navigate, show a landing).
                emscripten_run_script("if (window.onEngineShutdown) { window.onEngineShutdown(); }");
                return;
            }
            if (!announced) {
                announced = true;
                // A frame is UP, which the runtime being initialised does not mean.
                emscripten_run_script("if (window.onEngineStarted) { window.onEngineStarted(); }");
            }
        },
        nullptr, 0, 1);
#else
    while (tick()) {
    }
#endif
}

std::unique_ptr<prev::render::pass::RenderPass> EngineImpl::CreateDefaultMultisampledRenderPass(const prev::core::device::Device& device, GfxFormat colorFormat, GfxTextureLayout colorLayout, GfxFormat depthFormat, GfxSampleCount sampleCount, uint32_t viewCount, bool storeColor, bool storeDepth)
{
    prev::render::pass::RenderPassBuilder builder{ device };
    builder.AddColorAttachment(colorFormat, sampleCount, {}, GFX_TEXTURE_LAYOUT_COLOR_ATTACHMENT, GFX_LOAD_OP_CLEAR, GFX_STORE_OP_DONT_CARE)
        .AddColorAttachment(colorFormat, GFX_SAMPLE_COUNT_1, {}, colorLayout, GFX_LOAD_OP_CLEAR, storeColor ? GFX_STORE_OP_STORE : GFX_STORE_OP_DONT_CARE, true)
        .AddDepthAttachment(depthFormat, sampleCount, 1.0f, 0, GFX_TEXTURE_LAYOUT_DEPTH_STENCIL_ATTACHMENT, GFX_LOAD_OP_CLEAR, GFX_STORE_OP_DONT_CARE)
        .SetViewCount(viewCount);
    if (storeDepth) {
        builder.AddDepthAttachment(depthFormat, GFX_SAMPLE_COUNT_1, 1.0f, 0, GFX_TEXTURE_LAYOUT_DEPTH_STENCIL_ATTACHMENT, GFX_LOAD_OP_CLEAR, GFX_STORE_OP_STORE, true);
    }
    return builder.Build();
}

std::unique_ptr<prev::render::pass::RenderPass> EngineImpl::CreateDefaultRenderPass(const prev::core::device::Device& device, GfxFormat colorFormat, GfxTextureLayout colorLayout, GfxFormat depthFormat, uint32_t viewCount, bool storeColor, bool storeDepth)
{
    return prev::render::pass::RenderPassBuilder(device)
        .AddColorAttachment(colorFormat, GFX_SAMPLE_COUNT_1, {}, colorLayout, GFX_LOAD_OP_CLEAR, storeColor ? GFX_STORE_OP_STORE : GFX_STORE_OP_DONT_CARE)
        .AddDepthAttachment(depthFormat, GFX_SAMPLE_COUNT_1, 1.0f, 0, GFX_TEXTURE_LAYOUT_DEPTH_STENCIL_ATTACHMENT, GFX_LOAD_OP_CLEAR, storeDepth ? GFX_STORE_OP_STORE : GFX_STORE_OP_DONT_CARE)
        .SetViewCount(viewCount)
        .Build();
}

void EngineImpl::UpdateFps()
{
    if (m_fpsCounter->Tick()) {
        LOGI("FPS %f", m_fpsCounter->GetAverageFPS());
    }
}
} // namespace prev::core::engine::impl
