#ifndef __ENGINE_IMPL_H__
#define __ENGINE_IMPL_H__

#include "../Config.h"

#include "../../Core.h"
#include "../../DeferredResourceDestroyer.h"
#include "../../DeferredResourceUploader.h"
#include "../../device/Device.h"
#include "../../instance/Instance.h"

#include "../../../event/EventHandler.h"
#include "../../../input/gamepad/GamepadManager.h"
#include "../../../render/IRootRenderer.h"
#include "../../../render/IRootRendererFactory.h"
#include "../../../render/pass/RenderPass.h"
#include "../../../render/surface/Surface.h"
#include "../../../render/swapchain/ISwapchain.h"
#include "../../../scene/IScene.h"
#include "../../../scene/ISceneFactory.h"
#include "../../../time/ITimeProvider.h"
#include "../../../util/Utils.h"
#include "../../../window/IWindow.h"
#include "../../../window/WindowEvents.h"

#include <functional>
#include <memory>

namespace prev::core::engine::impl {
class EngineImpl {
public:
    EngineImpl(const Config& config, const prev::scene::ISceneFactory& sceneFactory, const prev::render::IRootRendererFactory& rootRendererFactory);

    virtual ~EngineImpl();

public:
    prev::scene::IScene& GetScene() const;

    prev::render::IRootRenderer& GetRootRenderer() const;

    prev::core::device::Device& GetDevice() const;

    prev::core::DeferredResourceDestroyer& GetDeferredResourceDestroyer();

    prev::core::DeferredResourceUploader& GetDeferredResourceUploader();

    const Config& GetConfig() const;

public:
    virtual void Init() = 0;

    virtual void ShutDown() = 0;

    virtual bool Update() = 0;

    virtual bool BeginFrame() = 0;

    virtual void PollActions() = 0;

    virtual bool EndFrame() = 0;

    virtual uint32_t GetViewCount() const = 0;

    virtual prev::render::swapchain::ISwapchain& GetSwapchain() const = 0;

    virtual prev::render::pass::RenderPass& GetRenderPass() const = 0;

    // Invokes tick until it returns false; each impl owns its loop mechanics (WebXR is asynchronous -
    // arms the session's rAF callback and returns immediately).
    virtual void RunFrameLoop(const std::function<bool()>& tick) = 0;

public:
    void BeginMainLoop();

    void EndMainLoop();

    bool IsFocused() const;

    float GetCurrentDeltaTime() const;

    void ReplaceOutdatedSwapchain(GfxResult reason);

public:
    void operator()(const prev::window::WindowChangeEvent& windowChangeEvent);

    void operator()(const prev::window::WindowResizeEvent& resizeEvent);

    void operator()(const prev::window::WindowSurfaceLostEvent& surfaceLostEvent);

protected:
    void ResetTiming();

    void ResetWindow();

    void ResetGamepadManager();

    void ResetSurface();

    void RecreateSurface();

    void RecreateSwapchain();

    std::unique_ptr<prev::render::swapchain::ISwapchain> CreateWindowSwapchain(uint32_t viewCount) const;

    std::unique_ptr<prev::render::pass::RenderPass> CreateWindowRenderPass(uint32_t viewCount);

    void ResetScene();

    void ResetRootRenderer();

    void ReleaseRootRenderer();

    void RunWindowFrameLoop(const std::function<bool()>& tick);

protected:
    virtual void ResetInstance() = 0;

    virtual void ResetDevice() = 0;

    virtual void ResetRenderPass() = 0;

    virtual void ResetSwapchain() = 0;

    virtual void ReleaseSwapchain() = 0;

    virtual std::unique_ptr<prev::time::ITimeProvider> CreateTimeProvider() const = 0;

    virtual bool UsesWindowSurface() const = 0;

protected:
    std::unique_ptr<prev::render::pass::RenderPass> CreateDefaultMultisampledRenderPass(const prev::core::device::Device& device, GfxFormat colorFormat, GfxTextureLayout colorLayout, GfxFormat depthFormat, GfxSampleCount sampleCount, uint32_t viewCount, bool storeColor, bool storeDepth);

    std::unique_ptr<prev::render::pass::RenderPass> CreateDefaultRenderPass(const prev::core::device::Device& device, GfxFormat colorFormat, GfxTextureLayout colorLayout, GfxFormat depthFormat, uint32_t viewCount, bool storeColor, bool storeDepth);

    void UpdateFps();

private:
    prev::event::EventHandler<EngineImpl, prev::window::WindowChangeEvent> m_windowChangedHandler{ *this };

    prev::event::EventHandler<EngineImpl, prev::window::WindowResizeEvent> m_windowResizeEvent{ *this };

    prev::event::EventHandler<EngineImpl, prev::window::WindowSurfaceLostEvent> m_windowSurfaceLostHandler{ *this };

protected:
    Config m_config;

    const prev::scene::ISceneFactory& m_sceneFactory;

    const prev::render::IRootRendererFactory& m_rootRendererFactory;

    std::unique_ptr<prev::time::ITimeProvider> m_time{};

    std::unique_ptr<prev::util::FPSCounter> m_fpsCounter{};

    std::unique_ptr<prev::core::instance::Instance> m_instance{};

    std::unique_ptr<prev::window::IWindow> m_window{};

    std::unique_ptr<prev::input::gamepad::GamepadManager> m_gamepadManager{};

    std::unique_ptr<prev::render::surface::Surface> m_surface{};

    std::unique_ptr<prev::core::device::Device> m_device{};

    std::unique_ptr<prev::render::pass::RenderPass> m_renderPass{};

    std::unique_ptr<prev::scene::IScene> m_scene{};

    std::unique_ptr<prev::render::IRootRenderer> m_rootRenderer{};
};
} // namespace prev::core::engine::impl

#endif