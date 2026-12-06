#ifndef __ENGINE_H__
#define __ENGINE_H__

#include "Config.h"

#include "impl/EngineImpl.h"

#include "../../event/EventChannel.h"
#include "../../render/IRootRenderer.h"
#include "../../render/IRootRendererFactory.h"
#include "../../render/pass/RenderPass.h"
#include "../../render/swapchain/ISwapchain.h"
#include "../../scene/IScene.h"
#include "../../scene/ISceneFactory.h"

#include <memory>

namespace prev::core::engine {
class Engine final {
public:
    Engine(const Config& config, const prev::scene::ISceneFactory& sceneFactory, const prev::render::IRootRendererFactory& rootRendererFactory);

    ~Engine();

public:
    void Init();

    void MainLoop();

    void ShutDown();

public:
    prev::scene::IScene& GetScene() const;

    prev::render::IRootRenderer& GetRootRenderer() const;

    prev::render::swapchain::ISwapchain& GetSwapchain() const;

    prev::render::pass::RenderPass& GetRenderPass() const;

    prev::core::device::Device& GetDevice() const;

    const Config& GetConfig() const;

    uint32_t GetViewCount() const;

private:
    void RunOneFrame();

    bool Tick();

private:
    prev::event::Context m_eventContext{};

    prev::event::Context::Scope m_eventContextScope{ m_eventContext };

    std::unique_ptr<prev::core::engine::impl::EngineImpl> m_engineImpl{};

    bool m_quit{ false };
};
} // namespace prev::core::engine

#endif // !__ENGINE_H__
