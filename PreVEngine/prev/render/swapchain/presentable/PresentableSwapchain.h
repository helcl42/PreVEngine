#ifndef __PRESENTABLE_SWAPCHAIN_H__
#define __PRESENTABLE_SWAPCHAIN_H__

#include "../ISwapchain.h"
#include "../SwapchainTargets.h"

#include "../../buffer/ImageBuffer.h"
#include "../../framebuffer/Framebuffer.h"
#include "../../pass/RenderPass.h"

#include "../../../core/device/Device.h"
#include "../../../core/sync/Fence.h"
#include "../../../core/sync/Semaphore.h"
#include "../../../util/Utils.h"

#include <memory>

namespace prev::render::swapchain::presentable {
class PresentableSwapchain final : public ISwapchain {
public:
    PresentableSwapchain(core::device::Device& device, pass::RenderPass& renderPass, GfxSurface surface, GfxExtent2D extent, GfxPresentMode presentMode, uint32_t imageCount, uint32_t viewCount = 1, uint32_t maxFramesInFlight = 0);

    ~PresentableSwapchain();

public:
    GfxResult BeginFrame(FrameContext& outContext) override;

    void BeginPass(FrameContext& outContext, uint32_t passIndex) override;

    void EndPass(uint32_t passIndex) override;

    GfxResult EndFrame(const FrameSubmitSync& submitSync) override;

    GfxExtent2D GetExtent() const override;

    uint32_t GetImageCount() const override;

    uint32_t GetPassCount() const override;

    void Print() const override;

private:
    struct SwapchainBuffer {
        GfxTextureView view{};
        std::unique_ptr<prev::render::framebuffer::Framebuffer> framebuffer;
        std::unique_ptr<core::sync::Semaphore> renderSemaphore;
    };

    struct FrameInFlight {
        GfxCommandEncoder commandEncoder{};
        std::unique_ptr<core::sync::Semaphore> acquireSemaphore;
        std::unique_ptr<core::sync::Fence> fence;
    };

private:
    void CreateResources();

    void DestroyResources();

private:
    core::device::Device& m_device;

    pass::RenderPass& m_renderPass;

    const core::device::Queue& m_graphicsQueue;

    const core::device::Queue& m_presentQueue;

    uint32_t m_viewCount{ 1 };

    uint32_t m_maxFramesInFlight{ 0 };

    GfxSwapchain m_swapchain{};

    GfxExtent2D m_extent{};

    std::unique_ptr<SwapchainTargets> m_targets;

    std::vector<SwapchainBuffer> m_swapchainBuffers;

    std::vector<FrameInFlight> m_framesInFlight;

    uint32_t m_acquiredIndex{};

    bool m_isAcquired{ false };

    util::CircularIndex<uint32_t> m_frameIndex{ 3 };
};
} // namespace prev::render::swapchain::presentable

#endif
