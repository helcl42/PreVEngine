#include "XrEngineImpl.h"

#include "../../../xr/XrTimeProvider.h"

#ifdef ENABLE_XR

#include "../../Formats.h"
#include "../../device/Adapters.h"
#include "../../device/Device.h"
#include "../../device/DeviceFactory.h"
#include "../../device/Queue.h"
#include "../../instance/InstanceFactory.h"

#include "../../../common/Logger.h"
#include "../../../event/EventChannel.h"
#include "../../../time/TimeProviderFactory.h"
#include "../../../xr/XrEvents.h"
#include "../../../xr/XrFactory.h"
#include "../../../xr/XrSwapchain.h"

namespace prev::core::engine::impl {
XrEngineImpl::XrEngineImpl(const Config& config, const prev::scene::ISceneFactory& sceneFactory, const prev::render::IRootRendererFactory& rootRendererFactory)
    : EngineImpl(config, sceneFactory, rootRendererFactory)
{
}

XrEngineImpl::~XrEngineImpl()
{
    ShutDown();
}

uint32_t XrEngineImpl::GetViewCount() const
{
    return m_xr->GetViewCount();
}

prev::render::swapchain::ISwapchain& XrEngineImpl::GetSwapchain() const
{
    return IsDrawingToWindow() ? *m_windowSwapchain : *m_xrSwapchain;
}

prev::render::pass::RenderPass& XrEngineImpl::GetRenderPass() const
{
    return m_xrRenderPass ? *m_xrRenderPass : *m_renderPass;
}

std::unique_ptr<prev::time::ITimeProvider> XrEngineImpl::CreateTimeProvider() const
{
    return std::make_unique<prev::xr::XrTimeProvider>(*m_xr, prev::time::TimeProviderFactory{}.Create(m_config.fixedDeltaTime));
}

void XrEngineImpl::Init()
{
    m_xr = prev::xr::XrFactory{}.Create(m_config);

    ResetTiming();
    ResetInstance();
    ResetWindow();
    ResetGamepadManager();
    if (UsesWindowSurface()) {
        ResetSurface();
    }
    ResetDevice();

    if (!m_xr->IsSessionOptional() && !m_xr->CreateSession()) { // a headset app is immersive from the start
        throw std::runtime_error("The XR runtime refused the session");
    }

    ResetRenderPass();
    ResetSwapchain();
    if (m_xr->HasSession()) {
        ResetXrSwapchain();
    }
    ResetScene();
    ResetRootRenderer();
}

void XrEngineImpl::ShutDown()
{
    if (m_device) {
        m_device->WaitIdle();
    }
    if (m_rootRenderer) {
        m_rootRenderer->ShutDown();
    }
    if (m_scene) {
        m_scene->ShutDown();
    }

    m_rootRenderer.reset();
    m_scene.reset();

    ReleaseSwapchain();
    ReleaseXrSwapchain(); // before the XR session: it references the session's textures

    m_time.reset();

    if (m_xr) {
        if (m_xr->HasSession()) {
            m_xr->DestroySession();
        }
        m_xr.reset();
    }
    m_xrRenderPass.reset();
}

bool XrEngineImpl::Update()
{
    bool result{ m_window->ProcessEvents() };
    m_gamepadManager->Update();
    m_xr->PollEvents();
    ApplySessionRequest();
    FollowSession();
    UpdateSessionState();
    m_time->Update();
    return result;
}

bool XrEngineImpl::BeginFrame()
{
    if (IsDrawingToWindow()) {
        return true;
    }
    return m_xr->BeginFrame();
}

void XrEngineImpl::PollActions()
{
    if (!IsDrawingToWindow()) {
        m_xr->PollActions();
    }
}

bool XrEngineImpl::EndFrame()
{
    bool result{ true };
    if (!IsDrawingToWindow()) {
        result = m_xr->EndFrame();
    }
    UpdateFps();
    return result;
}

void XrEngineImpl::RunFrameLoop(const std::function<bool()>& tick)
{
    m_xr->RunFrameLoop(tick); // OpenXR: every frame until the app quits; WebXR: arms the session's frames and returns
#ifdef __EMSCRIPTEN__
    RunWindowFrameLoop([this, tick]() { // web loops are callbacks: the window's ticks the app between sessions
        if (m_xr->IsSessionRunning()) {
            return true;
        }
        return tick();
    });
#endif
}

void XrEngineImpl::ResetInstance()
{
    prev::core::instance::InstanceFactory instanceFactory{};
    m_instance = instanceFactory.Create(m_config.appName, m_config.validation, m_config.renderBackend, m_config.remoteAddress, m_xr->GetRequiredInstanceExtensions());
}

void XrEngineImpl::ResetDevice()
{
    const GfxSurface surface = m_surface ? static_cast<GfxSurface>(*m_surface) : nullptr;
    std::optional<prev::core::device::Adapter> adapter;
    if (const GfxAdapter xrAdapter = m_xr->GetAdapter(*m_instance)) {
        adapter = prev::core::device::Adapter{ xrAdapter };
    } else {
        adapter = prev::core::device::Adapters{ m_instance->GetHandle() }.Find(surface, m_config.gpuIndex);
    }
    if (!adapter) {
        throw std::runtime_error("Could not find a suitable GPU adapter");
    }

    std::vector<std::string> extensions;
    if (surface) {
        extensions.push_back(GFX_DEVICE_EXTENSION_SWAPCHAIN);
    }
    constexpr const char* optionalExtensions[]{
        GFX_DEVICE_EXTENSION_NON_SOLID_FILL,
        GFX_DEVICE_EXTENSION_OCCLUSION_QUERY_PRECISE,
        GFX_DEVICE_EXTENSION_TIMESTAMP_QUERY,
        GFX_DEVICE_EXTENSION_MULTIVIEW,
        GFX_DEVICE_EXTENSION_DEPTH_STENCIL_RESOLVE
    };
    for (const char* extension : optionalExtensions) {
        if (adapter->IsExtensionSupported(extension)) {
            extensions.push_back(extension);
        }
    }
    m_device = prev::core::device::DeviceFactory{}.Create(*adapter, extensions, m_xr->GetRequiredDeviceExtensions());

    if (!m_device) {
        throw std::runtime_error("Could not create logical device");
    }
    m_device->Print();

    const auto& queue = m_device->GetQueue(prev::core::device::QueueType::GRAPHICS);
    m_xr->UpdateGraphicsBinding(*m_instance, *adapter, *m_device, queue);
}

void XrEngineImpl::ResetRenderPass()
{
    // The content is color managed only where the session's format is sRGB as well (WebXR's is not)
    if (m_config.colorManaged && !prev::core::format::IsSrgb(m_xr->GetColorFormat())) {
        LOGW("colorManaged requested but the XR runtime provides no sRGB swapchain format; falling back to gamma passthrough");
        m_config.colorManaged = false;
    }
    m_renderPass = UsesWindowSurface() ? CreateWindowRenderPass(1) : CreateXrRenderPass(); // a headset app draws only to its session
}

std::unique_ptr<prev::render::pass::RenderPass> XrEngineImpl::CreateXrRenderPass()
{
    const GfxFormat colorFormat{ m_xr->GetColorFormat() };
    const GfxTextureLayout colorLayout{ m_config.windowSystem == prev::window::WindowSystem::Headless ? GFX_TEXTURE_LAYOUT_COLOR_ATTACHMENT : GFX_TEXTURE_LAYOUT_PRESENT_SRC };
    const GfxFormat depthFormat{ m_xr->GetDepthFormat() };
    const uint32_t viewCount{ GetPassViewCount() };
    const bool storeColor{ true };
    const bool storeDepth{ m_xr->HasDepthImages() };
    uint32_t samplesCount{ m_config.samplesCount };
    if (samplesCount > 1 && storeDepth && !m_device->HasExtension(GFX_DEVICE_EXTENSION_DEPTH_STENCIL_RESOLVE)) {
        LOGW("XR depth with MSAA needs depth resolve, which the device does not support; falling back to no MSAA");
        samplesCount = 1;
    }

    if (samplesCount > 1) {
        return CreateDefaultMultisampledRenderPass(*m_device, colorFormat, colorLayout, depthFormat, static_cast<GfxSampleCount>(samplesCount), viewCount, storeColor, storeDepth);
    }
    return CreateDefaultRenderPass(*m_device, colorFormat, colorLayout, depthFormat, viewCount, storeColor, storeDepth);
}

void XrEngineImpl::ResetSwapchain()
{
    if (m_surface) {
        m_windowSwapchain = CreateWindowSwapchain(1);
        m_windowSwapchain->Print();
    }
}

void XrEngineImpl::ReleaseSwapchain()
{
    m_windowSwapchain.reset();
}

bool XrEngineImpl::UsesWindowSurface() const
{
    return m_xr->IsSessionOptional(); // no window for a headset app
}

void XrEngineImpl::ResetXrSwapchain()
{
    auto& renderPass{ GetRenderPass() };
    m_xrSwapchain = std::make_unique<prev::xr::XrSwapchain>(*m_device, renderPass, *m_xr, renderPass.GetSampleCount(), m_config.maxFramesInFlight);
    m_xrSwapchain->Print();
}

void XrEngineImpl::ReleaseXrSwapchain()
{
    m_xrSwapchain.reset();
}

uint32_t XrEngineImpl::GetPassViewCount() const
{
    // The number of views rendered in ONE pass (the multiview capability), not the XR eye count. With multiview
    // shaders (OpenXR) that is MAX_PER_PASS_VIEW_COUNT_VALUE (2); on WebGPU, which has no multiview,
    // MAX_PER_PASS_VIEW_COUNT_VALUE is 1 so the pass is mono and stereo is done per-eye. Clamped to the runtime
    // view count so we never exceed what the runtime provides.
    const uint32_t maxViews = static_cast<uint32_t>(MAX_PER_PASS_VIEW_COUNT_VALUE);
    const uint32_t xrViews = GetViewCount();
    return (xrViews < maxViews) ? xrViews : maxViews;
}

void XrEngineImpl::operator()(const prev::xr::XrSessionRequestEvent& sessionRequest)
{
    m_sessionRequest = sessionRequest.enter;
}

void XrEngineImpl::ApplySessionRequest()
{
    if (!m_sessionRequest) {
        return;
    }
    const bool enter{ *m_sessionRequest };
    m_sessionRequest.reset();
    if (!m_xr->IsSessionOptional()) {
        return; // a headset app has no window to leave to
    }
    if (!enter) {
        m_xr->RequestSessionExit();
    } else if (!m_xr->HasSession() && !m_xr->CreateSession()) {
        LOGE("The XR runtime refused the session");
    }
}

// Enters a session started on request or from the page's Enter VR / AR button; leaves one that is over
void XrEngineImpl::FollowSession()
{
    if (m_xr->IsExitRequested()) {
        if (!m_xr->IsSessionOptional()) {
            m_window->Close(); // a headset app ends with its session, as the game's Quit does
        } else if (m_xr->HasSession()) {
            LeaveSession();
        }
    } else if (m_xr->HasSession() && !m_xrSwapchain) {
        EnterSession();
    }
}

// The session has its own pass, so the root renderer is rebuilt on entering and on leaving
void XrEngineImpl::EnterSession()
{
    m_device->WaitIdle();
    ReleaseRootRenderer();
    m_device->GetDeferredResourceDestroyer().RetireAll();
    m_xrRenderPass = CreateXrRenderPass();
    ResetXrSwapchain();
    ResetRootRenderer();
}

void XrEngineImpl::LeaveSession()
{
    m_device->WaitIdle();
    ReleaseRootRenderer();
    ReleaseXrSwapchain(); // before the session: it references the session's textures
    m_xr->DestroySession();
    m_xrRenderPass.reset();
    m_device->GetDeferredResourceDestroyer().RetireAll();
    ResetRootRenderer();
}

// Between sessions; a headset app has no window
bool XrEngineImpl::IsDrawingToWindow() const
{
    return m_windowSwapchain && !m_xrSwapchain;
}

void XrEngineImpl::UpdateSessionState()
{
    const bool running{ m_xr->IsSessionRunning() };
    if (running != m_sessionRunning) {
        m_sessionRunning = running;
        prev::event::EventChannel::Post(prev::xr::XrSessionChangedEvent{ running });
    }

    const bool focused{ m_xr->IsSessionFocused() };
    if (focused != m_sessionFocused) {
        m_sessionFocused = focused;
        prev::event::EventChannel::Post(prev::xr::XrSessionFocusChangedEvent{ focused });
    }
}
} // namespace prev::core::engine::impl

#endif
