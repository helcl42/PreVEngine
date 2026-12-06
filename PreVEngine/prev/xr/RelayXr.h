#ifndef __RELAY_XR_H__
#define __RELAY_XR_H__

#ifdef ENABLE_XR

#include "IXr.h"

#include "../core/device/Device.h"
#include "../core/engine/Config.h"
#include "../core/instance/Instance.h"

#include <memory>
#include <string>
#include <vector>

namespace prev::xr {
// For a render device the runtime cannot bind (a remote one): the runtime binds a local device, and a device link
// copies each frame into the image the runtime hands out
class RelayXr final : public IXr {
public:
    RelayXr(std::unique_ptr<IXr> xr, const std::string& appName, bool validation, prev::core::engine::RenderBackend localBackend);

    ~RelayXr();

public:
    std::vector<std::string> GetRequiredInstanceExtensions() const override;

    std::vector<std::string> GetRequiredDeviceExtensions() const override;

    GfxAdapter GetAdapter(GfxInstance instance) const override;

    void UpdateGraphicsBinding(GfxInstance instance, GfxAdapter adapter, GfxDevice device, GfxQueue queue) override;

    bool CreateSession() override;

    void DestroySession() override;

    void RequestSessionExit() override;

    bool HasSession() const override;

    bool IsSessionOptional() const override;

    bool IsSessionRunning() const override;

    bool IsSessionFocused() const override;

    bool IsExitRequested() const override;

    void PollEvents() override;

    void PollActions() override;

    bool BeginFrame() override;

    bool EndFrame() override;

    bool GetFrameImages(XrFrameImages& outImages) const override;

    uint32_t GetImageCount() const override;

    bool HasDepthImages() const override;

    GfxExtent2D GetExtent() const override;

    GfxFormat GetColorFormat() const override;

    GfxFormat GetDepthFormat() const override;

    uint32_t GetViewCount() const override;

    float GetCurrentDeltaTime() const override;

    void RunFrameLoop(const std::function<bool()>& tick) override;

private:
    // What the render device draws for one of the runtime's images
    struct RelayImage {
        GfxTexture color{};
        GfxTexture depth{}; // none when the runtime takes no depth
    };

private:
    void CreateLocalDevice();

    void CreateImages();

    bool ImagesFit() const;

    GfxTexture CreateTexture(GfxFormat format, const char* label) const;

    GfxDeviceLink CreateLink(GfxTexture source, GfxTexture destination, GfxTextureLayout layout) const;

    void DestroyImages();

    void Relay();

private:
    const std::string m_appName;

    const bool m_validation;

    const prev::core::engine::RenderBackend m_localBackend;

    std::unique_ptr<prev::core::instance::Instance> m_localInstance{};

    std::unique_ptr<prev::core::device::Device> m_localDevice{};

    std::unique_ptr<IXr> m_xr{}; // after the local device it binds: destroyed first

    GfxDevice m_device{};

    GfxQueue m_queue{};

    std::vector<RelayImage> m_images;

    // Each transfer names the image drawn this frame and the runtime's, so one link carries them all
    GfxDeviceLink m_colorLink{};

    GfxDeviceLink m_depthLink{};
};
} // namespace prev::xr

#endif

#endif
