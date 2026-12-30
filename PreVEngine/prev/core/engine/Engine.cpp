#include "Engine.h"

#include "impl/EngineImplFactory.h"

#include "../CommandsExecutor.h"
#include "../CoreEvents.h"
#include "../Formats.h"

#include "../../common/Logger.h"

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

namespace prev::core::engine {
Engine::Engine(const Config& config, const prev::scene::ISceneFactory& sceneFactory, const prev::render::IRootRendererFactory& rootRendererFactory)
    : m_engineImpl{ impl::EngineImplFactory{}.Create(config, sceneFactory, rootRendererFactory) }
{
}

Engine::~Engine()
{
    ShutDown();
}

void Engine::Init()
{
    m_engineImpl->Init();
}

void Engine::RunOneFrame()
{
    prev::event::EventChannel::DispatchAll();

    if (!m_engineImpl->BeginFrame()) {
        return;
    }

    m_engineImpl->PollActions();

    auto& scene{ m_engineImpl->GetScene() };
    auto& rootRenderer{ m_engineImpl->GetRootRenderer() };
    auto& swapchain{ m_engineImpl->GetSwapchain() };

    const GfxExtent2D extent{ swapchain.GetExtent() };
    const auto deltaTime{ m_engineImpl->GetCurrentDeltaTime() };

    prev::event::EventChannel::Post(NewIterationEvent{ deltaTime, extent.width, extent.height });

    scene.Update(deltaTime);

    // Frame scope: acquire the image + begin the single command buffer once. A frame is then rendered in
    // one or more passes: a single multiview pass, or one pass per eye where there is no multiview
    // (e.g. WebGPU). Each pass renders the view window the swapchain reports (viewOffset/viewCount) into
    // that pass's framebuffer; EndFrame submits the command buffer once.
    prev::render::swapchain::FrameContext frameContext;
    GfxResult frameResult{ swapchain.BeginFrame(frameContext) };
    if (frameResult == GFX_RESULT_SUCCESS) {
        // Per-frame resource bookkeeping (once): retire this slot's previous resources. BeginFrame waited
        // the slot's fence, so the GPU is done with everything keyed to it.
        m_engineImpl->GetDeferredResourceDestroyer().AdvanceFrame(frameContext.index);

        // Own submit so a rejected frame submit doesn't take the uploads with it. Must follow AdvanceFrame:
        // that keys their staging + one-shot command buffer to this slot, whose fence covers the upload.
        auto& uploader{ m_engineImpl->GetDeferredResourceUploader() };
        if (uploader.HasPending()) {
            auto& device{ m_engineImpl->GetDevice() };
            prev::core::CommandsExecutor commandsExecutor{ device, device.GetQueue(prev::core::device::QueueType::GRAPHICS) };
            commandsExecutor.ExecuteDeferred(m_engineImpl->GetDeferredResourceDestroyer(), [&uploader](GfxCommandEncoder encoder) {
                uploader.Flush(encoder);
            });
        }

        const uint32_t passCount{ swapchain.GetPassCount() };
        const bool colorManaged{ prev::core::format::IsSrgb(m_engineImpl->GetRenderPass().GetColorFormat()) };
        prev::render::FrameSubmitSync submitSync{};
        for (uint32_t pass = 0; pass < passCount; ++pass) {
            swapchain.BeginPass(frameContext, pass);
            const prev::render::RenderContext renderContext{ frameContext.frameBuffer, frameContext.commandEncoder, frameContext.index, { { 0, 0 }, extent }, frameContext.viewOffset, frameContext.viewCount, colorManaged };
            submitSync = rootRenderer.Render(renderContext, scene); // XR sync is empty; use the last pass's for the single submit
            swapchain.EndPass(pass);
        }
        frameResult = swapchain.EndFrame(submitSync);
    }
    if (frameResult == GFX_RESULT_ERROR_OUT_OF_DATE || frameResult == GFX_RESULT_ERROR_SURFACE_LOST) {
        m_engineImpl->ReplaceOutdatedSwapchain(frameResult);
    }

    m_engineImpl->EndFrame();
}

bool Engine::Tick()
{
    if (m_quit) {
        return false; // a second frame loop - the web page's, after an XR session's - stops on the same quit
    }
    if (!m_engineImpl->Update()) {
        m_quit = true; // quit requested
        m_engineImpl->EndMainLoop();
        return false;
    }
    RunOneFrame();
    return true;
}

void Engine::MainLoop()
{
    m_engineImpl->BeginMainLoop();

    m_engineImpl->RunFrameLoop([this]() {
        return Tick();
    });

#ifdef __EMSCRIPTEN__
    // Web frame loops are asynchronous - keep the runtime alive after RunFrameLoop returns.
    emscripten_exit_with_live_runtime();
#endif
}

void Engine::ShutDown()
{
    m_engineImpl->ShutDown();
}

prev::scene::IScene& Engine::GetScene() const
{
    return m_engineImpl->GetScene();
}

prev::render::IRootRenderer& Engine::GetRootRenderer() const
{
    return m_engineImpl->GetRootRenderer();
}

prev::render::swapchain::ISwapchain& Engine::GetSwapchain() const
{
    return m_engineImpl->GetSwapchain();
}

prev::render::pass::RenderPass& Engine::GetRenderPass() const
{
    return m_engineImpl->GetRenderPass();
}

prev::core::device::Device& Engine::GetDevice() const
{
    return m_engineImpl->GetDevice();
}

const Config& Engine::GetConfig() const
{
    return m_engineImpl->GetConfig();
}

uint32_t Engine::GetViewCount() const
{
    return m_engineImpl->GetViewCount();
}
} // namespace prev::core::engine