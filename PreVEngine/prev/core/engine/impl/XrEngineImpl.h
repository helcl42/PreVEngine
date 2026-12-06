#ifndef __XR_ENGINE_IMPL_H__
#define __XR_ENGINE_IMPL_H__

#ifdef ENABLE_XR

#include "EngineImpl.h"

#include "../../../xr/IXr.h"
#include "../../../xr/XrEvents.h"

#include <optional>

namespace prev::core::engine::impl {
class XrEngineImpl final : public EngineImpl {
public:
    XrEngineImpl(const Config& config, const prev::scene::ISceneFactory& sceneFactory, const prev::render::IRootRendererFactory& rootRendererFactory);

    ~XrEngineImpl();

public:
    void Init() override;

    void ShutDown() override;

    bool Update() override;

    bool BeginFrame() override;

    void PollActions() override;

    bool EndFrame() override;

    void RunFrameLoop(const std::function<bool()>& tick) override;

    uint32_t GetViewCount() const override;

    prev::render::swapchain::ISwapchain& GetSwapchain() const override;

    prev::render::pass::RenderPass& GetRenderPass() const override;

public:
    void operator()(const prev::xr::XrSessionRequestEvent& sessionRequest);

private:
    void ResetInstance() override;

    void ResetDevice() override;

    void ResetRenderPass() override;

    void ResetSwapchain() override;

    void ReleaseSwapchain() override;

    std::unique_ptr<prev::time::ITimeProvider> CreateTimeProvider() const override;

    bool UsesWindowSurface() const override;

private:
    std::unique_ptr<prev::render::pass::RenderPass> CreateXrRenderPass();

    void ResetXrSwapchain();

    void ReleaseXrSwapchain();

    void ApplySessionRequest();

    void FollowSession();

    void EnterSession();

    void LeaveSession();

    uint32_t GetPassViewCount() const;

    bool IsDrawingToWindow() const;

    void UpdateSessionState();

private:
    prev::event::EventHandler<XrEngineImpl, prev::xr::XrSessionRequestEvent> m_sessionRequestHandler{ *this };

    std::unique_ptr<prev::xr::IXr> m_xr{};

    std::unique_ptr<prev::render::pass::RenderPass> m_xrRenderPass{}; // an optional session's own pass

    std::unique_ptr<prev::render::swapchain::ISwapchain> m_xrSwapchain{}; // while a session is set up

    std::unique_ptr<prev::render::swapchain::ISwapchain> m_windowSwapchain{}; // where the session is optional

    std::optional<bool> m_sessionRequest{}; // enter or leave, applied between frames

    bool m_sessionRunning{ false };

    bool m_sessionFocused{ false };
};
} // namespace prev::core::engine::impl

#endif

#endif
