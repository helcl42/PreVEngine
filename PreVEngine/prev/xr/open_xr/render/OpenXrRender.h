#ifndef __OPEN_XR_RENDER_H__
#define __OPEN_XR_RENDER_H__

#ifdef ENABLE_OPENXR

#include "../common/IOpenXrEventObserver.h"

#include "../../XrEvents.h"

#include <prev/event/EventHandler.h>

namespace prev::xr::open_xr::render {
class OpenXrRender final : public common::IOpenXrEventObserver {
public:
    OpenXrRender(XrInstance instance, XrSystemId systemId, bool passthroughSupported, bool passthroughEnabled, bool colorManaged);

    ~OpenXrRender();

public:
    void OnSessionCreate(XrSession session);

    void OnSessionDestroy();

    void OnReferenceSpaceCreate(XrSpace space);

    void OnReferenceSpaceDestroy();

    bool BeginFrame();

    bool EndFrame();

    void UpdateGraphicsBinding(GfxInstance instance, GfxAdapter adapter, GfxDevice device, uint32_t queueFamilyIndex, uint32_t queueIndex);

    XrTime GetCurrentTime() const;

    float GetCurrentDeltaTime() const;

    uint32_t GetCurrentSwapchainIndex() const;

    uint32_t GetViewCount() const;

    uint32_t GetImageCount() const;

    GfxTexture GetColorImage(uint32_t index) const;

    GfxTexture GetDepthImage(uint32_t index) const;

    bool HasDepthImages() const;

    GfxExtent2D GetExtent() const;

    GfxFormat GetColorFormat() const;

    GfxFormat GetDepthFormat() const;

    XrViewConfigurationType GetViewConfiguration() const;

    const XrGraphicsBindingVulkanKHR& GetGraphicsBinding() const;

    // AR passthrough (XR_FB_passthrough); no-op when the runtime lacks the extension.
    void SetPassthroughEnabled(bool enabled);

public:
    void OnEvent(const XrEventDataBuffer& evt) override;

public:
    void operator()(const CameraFeedbackEvent& event);

    void operator()(const XrPassthroughChangeRequestEvent& event);

private:
    struct SwapchainInfo;

private:
    void CreateViewConfigurationViews();

    void DestroyViewConfigurationViews();

    void CreateEnvironmentBlendModes();

    void DestroyEnvironmentBlendModes();

    void CreateSwapchains();

    void DestroySwapchains();

    SwapchainInfo CreateSwapchain(const XrViewConfigurationView& viewConfigurationView, const uint32_t viewCount, const VkFormat format, const XrSwapchainUsageFlags usageFlags);

    void DestroySwapchain(SwapchainInfo& swapchainInfo);

    void CreatePassthrough();

    void DestroyPassthrough();

    void EndEmptyFrame();

    bool LocateViews(std::vector<XrView>& views) const;

    void PostCameraEvent(const std::vector<XrView>& views) const;

    uint32_t AcquireSwapchainImages();

    void ReleaseSwapchainImages();

private:
    XrInstance m_instance{ XR_NULL_HANDLE };
    XrSystemId m_systemId{ XR_NULL_SYSTEM_ID };

    const std::vector<XrViewConfigurationType> m_preferredViewConfigurations{ XR_VIEW_CONFIGURATION_TYPE_PRIMARY_QUAD_VARJO, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO };
    XrViewConfigurationType m_viewConfiguration{ XR_VIEW_CONFIGURATION_TYPE_MAX_ENUM };
    std::vector<XrViewConfigurationType> m_viewConfigurations;
    std::vector<XrViewConfigurationView> m_viewConfigurationViews;

    const std::vector<XrEnvironmentBlendMode> m_preferredEnvironmentBlendModes{ XR_ENVIRONMENT_BLEND_MODE_OPAQUE, XR_ENVIRONMENT_BLEND_MODE_ADDITIVE };
    std::vector<XrEnvironmentBlendMode> m_environmentBlendModes{};
    XrEnvironmentBlendMode m_environmentBlendMode{ XR_ENVIRONMENT_BLEND_MODE_MAX_ENUM };

    XrGraphicsBindingVulkanKHR m_graphicsBinding{};

    GfxDevice m_gfxDevice{};

    XrSession m_session{ XR_NULL_HANDLE };
    XrSpace m_localSpace{ XR_NULL_HANDLE };

    VkFormat m_colorFormat{ VK_FORMAT_UNDEFINED };
    // Every Vulkan device draws, samples and copies it, and a device link carries it
    const VkFormat m_depthFormat{ VK_FORMAT_D16_UNORM };

    struct SwapchainInfo {
        XrSwapchain swapchain{ XR_NULL_HANDLE };
        VkFormat swapchainFormat{ VK_FORMAT_UNDEFINED };
        std::vector<XrSwapchainImageVulkanKHR> xrImages;
        std::vector<GfxTexture> textures;
    };
    SwapchainInfo m_colorSwapchainInfo{};
    SwapchainInfo m_depthSwapchainInfo{};

    // per frame data
    struct RenderLayerInfo {
        XrTime predictedDisplayTime{ 0 };
        std::vector<XrCompositionLayerBaseHeader*> layers;
        XrCompositionLayerProjection layerProjection{};
        std::vector<XrCompositionLayerProjectionView> layerProjectionViews;
        std::vector<XrCompositionLayerDepthInfoKHR> layerDepthInfos;
    };

    bool m_passthroughSupported{ false };
    bool m_passthroughEnabled{ false };
    XrPassthroughFB m_passthrough{ XR_NULL_HANDLE };
    XrPassthroughLayerFB m_passthroughLayer{ XR_NULL_HANDLE };
    XrCompositionLayerPassthroughFB m_passthroughCompositionLayer{};

    uint32_t m_currentSwapchainIndex{ 0 };
    RenderLayerInfo m_renderLayerInfo{};
    XrFrameState m_frameState{};
    float m_currentDeltaTime{ 0.0 };

    float m_nearClippingPlane{ 0.1f };
    float m_farClippingPlane{ 300.0f };
    float m_minDepth{ 0.0f };
    float m_maxDepth{ 1.0f };

private:
    prev::event::EventHandler<OpenXrRender, CameraFeedbackEvent> m_cameraFeedbackHandler{ *this };

    prev::event::EventHandler<OpenXrRender, XrPassthroughChangeRequestEvent> m_passthroughChangeRequestHandler{ *this };
};
} // namespace prev::xr::open_xr::render

#endif

#endif