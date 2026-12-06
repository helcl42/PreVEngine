#include "WebXr.h"

#ifdef ENABLE_WEBXR

namespace prev::xr::web_xr {
WebXr::WebXr(prev::core::engine::XrMode xrMode, bool /*colorManaged*/)
    : m_core{ std::make_unique<core::WebXrCore>() }
    , m_render{ std::make_unique<render::WebXrRender>() }
    , m_input{ std::make_unique<input::WebXrInput>() }
    , m_ar{ xrMode == prev::core::engine::XrMode::AR }
{
}

std::vector<std::string> WebXr::GetRequiredInstanceExtensions() const
{
    return {};
}

std::vector<std::string> WebXr::GetRequiredDeviceExtensions() const
{
    return {};
}

GfxAdapter WebXr::GetAdapter(GfxInstance /*instance*/) const
{
    return {}; // null => engine picks its default adapter
}

void WebXr::UpdateGraphicsBinding(GfxInstance /*instance*/, GfxAdapter /*adapter*/, GfxDevice device, GfxQueue /*queue*/)
{
    m_render->UpdateGraphicsBinding(device);
    m_core->UpdateGraphicsBinding(device);
    m_core->InstallEnterButtons();
}

bool WebXr::CreateSession()
{
    return m_core->CreateSession(m_ar);
}

void WebXr::DestroySession()
{
    m_render->OnSessionDestroy();
    m_core->DestroySession();
}

void WebXr::RequestSessionExit()
{
    m_core->RequestSessionExit();
}

bool WebXr::HasSession() const
{
    return m_core->HasSession();
}

bool WebXr::IsSessionOptional() const
{
    return true;
}

bool WebXr::IsSessionRunning() const
{
    return m_core->IsSessionRunning();
}

bool WebXr::IsSessionFocused() const
{
    return m_core->IsSessionFocused();
}

bool WebXr::IsExitRequested() const
{
    return m_core->IsSessionEnded();
}

void WebXr::PollEvents()
{
}

void WebXr::PollActions()
{
    m_input->PollActions();
}

bool WebXr::BeginFrame()
{
    if (!m_core->IsSessionRunning()) {
        return false;
    }
    return m_render->BeginFrame();
}

bool WebXr::EndFrame()
{
    return m_core->IsSessionRunning();
}

bool WebXr::GetFrameImages(XrFrameImages& outImages) const
{
    return m_render->GetFrameImages(outImages);
}

uint32_t WebXr::GetImageCount() const
{
    return m_render->GetImageCount();
}

bool WebXr::HasDepthImages() const
{
    return m_render->HasDepthImages();
}

GfxExtent2D WebXr::GetExtent() const
{
    return m_render->GetExtent();
}

GfxFormat WebXr::GetColorFormat() const
{
    return m_render->GetColorFormat();
}

GfxFormat WebXr::GetDepthFormat() const
{
    return m_render->GetDepthFormat();
}

uint32_t WebXr::GetViewCount() const
{
    return m_render->GetViewCount();
}

float WebXr::GetCurrentDeltaTime() const
{
    return m_core->GetCurrentDeltaTime();
}

void WebXr::RunFrameLoop(const std::function<bool()>& tick)
{
    m_core->RunFrameLoop(tick);
}
} // namespace prev::xr::web_xr

#endif
