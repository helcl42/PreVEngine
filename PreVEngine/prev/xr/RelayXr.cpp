#include "RelayXr.h"

#ifdef ENABLE_XR

#include "../core/device/Adapters.h"
#include "../core/device/DeviceFactory.h"
#include "../core/device/Queue.h"
#include "../core/instance/InstanceFactory.h"

#include "../common/Logger.h"

#include <optional>
#include <stdexcept>

namespace {
void Transfer(GfxDeviceLink link, GfxTexture image, GfxTexture runtimeImage)
{
    GfxDeviceLinkSourceDescriptor source{};
    source.sType = GFX_STRUCTURE_TYPE_DEVICE_LINK_SOURCE_DESCRIPTOR;
    source.texture = image;
    GfxDeviceLinkDestinationDescriptor destination{};
    destination.sType = GFX_STRUCTURE_TYPE_DEVICE_LINK_DESTINATION_DESCRIPTOR;
    destination.pNext = &source;
    destination.texture = runtimeImage;
    GfxDeviceLinkTransferDescriptor transfer{};
    transfer.sType = GFX_STRUCTURE_TYPE_DEVICE_LINK_TRANSFER_DESCRIPTOR;
    transfer.pNext = &destination;
    if (gfxDeviceLinkTransfer(link, &transfer) != GFX_RESULT_SUCCESS) {
        LOGE("RelayXr: the frame did not reach the runtime's image");
    }
}
} // namespace

namespace prev::xr {
RelayXr::RelayXr(std::unique_ptr<IXr> xr, const std::string& appName, bool validation, prev::core::engine::RenderBackend localBackend)
    : m_appName{ appName }
    , m_validation{ validation }
    , m_localBackend{ localBackend }
    , m_xr{ std::move(xr) }
{
}

RelayXr::~RelayXr()
{
    DestroyImages();
}

std::vector<std::string> RelayXr::GetRequiredInstanceExtensions() const
{
    return {}; // the runtime's extensions go to the local device
}

std::vector<std::string> RelayXr::GetRequiredDeviceExtensions() const
{
    return {};
}

GfxAdapter RelayXr::GetAdapter(GfxInstance /*instance*/) const
{
    return nullptr; // any adapter renders
}

void RelayXr::UpdateGraphicsBinding(GfxInstance /*instance*/, GfxAdapter /*adapter*/, GfxDevice device, GfxQueue queue)
{
    m_device = device;
    m_queue = queue;
    CreateLocalDevice();
}

bool RelayXr::CreateSession()
{
    return m_xr->CreateSession();
}

void RelayXr::DestroySession()
{
    DestroyImages();
    m_xr->DestroySession();
}

void RelayXr::RequestSessionExit()
{
    m_xr->RequestSessionExit();
}

bool RelayXr::HasSession() const
{
    return m_xr->HasSession();
}

bool RelayXr::IsSessionOptional() const
{
    return m_xr->IsSessionOptional();
}

bool RelayXr::IsSessionRunning() const
{
    return m_xr->IsSessionRunning();
}

bool RelayXr::IsSessionFocused() const
{
    return m_xr->IsSessionFocused();
}

bool RelayXr::IsExitRequested() const
{
    return m_xr->IsExitRequested();
}

void RelayXr::PollEvents()
{
    m_xr->PollEvents();
}

void RelayXr::PollActions()
{
    m_xr->PollActions();
}

// The runtime's images are known once its frames begin, and may change size: WebXR's between sessions
bool RelayXr::BeginFrame()
{
    if (!m_xr->BeginFrame()) {
        return false;
    }
    if (!ImagesFit()) {
        DestroyImages();
        CreateImages();
    }
    return true;
}

bool RelayXr::EndFrame()
{
    Relay();
    return m_xr->EndFrame();
}

bool RelayXr::GetFrameImages(XrFrameImages& outImages) const
{
    XrFrameImages runtimeImages{};
    if (!m_xr->GetFrameImages(runtimeImages) || runtimeImages.imageIndex >= m_images.size()) {
        return false;
    }
    const RelayImage& image{ m_images[runtimeImages.imageIndex] };
    outImages.colorImage = image.color;
    outImages.depthImage = image.depth;
    outImages.imageIndex = runtimeImages.imageIndex;
    outImages.imagesChanged = false;
    return true;
}

uint32_t RelayXr::GetImageCount() const
{
    return m_xr->GetImageCount();
}

bool RelayXr::HasDepthImages() const
{
    return m_xr->HasDepthImages();
}

GfxExtent2D RelayXr::GetExtent() const
{
    return m_xr->GetExtent();
}

GfxFormat RelayXr::GetColorFormat() const
{
    return m_xr->GetColorFormat();
}

GfxFormat RelayXr::GetDepthFormat() const
{
    return m_xr->GetDepthFormat();
}

uint32_t RelayXr::GetViewCount() const
{
    return m_xr->GetViewCount();
}

float RelayXr::GetCurrentDeltaTime() const
{
    return m_xr->GetCurrentDeltaTime();
}

void RelayXr::RunFrameLoop(const std::function<bool()>& tick)
{
    m_xr->RunFrameLoop(tick);
}

void RelayXr::CreateLocalDevice()
{
    m_localInstance = prev::core::instance::InstanceFactory{}.Create(m_appName, m_validation, m_localBackend, {}, m_xr->GetRequiredInstanceExtensions());

    std::optional<prev::core::device::Adapter> adapter;
    if (const GfxAdapter xrAdapter = m_xr->GetAdapter(*m_localInstance)) {
        adapter = prev::core::device::Adapter{ xrAdapter };
    } else {
        adapter = prev::core::device::Adapters{ m_localInstance->GetHandle() }.Find(nullptr);
    }
    if (!adapter) {
        throw std::runtime_error("Could not find a local GPU adapter for the XR runtime");
    }

    m_localDevice = prev::core::device::DeviceFactory{}.Create(*adapter, {}, m_xr->GetRequiredDeviceExtensions());
    if (!m_localDevice) {
        throw std::runtime_error("Could not create a local device for the XR runtime");
    }
    m_xr->UpdateGraphicsBinding(*m_localInstance, *adapter, *m_localDevice, m_localDevice->GetQueue(prev::core::device::QueueType::GRAPHICS));
}

// The first images shape the links; each transfer then names the frame's own images
void RelayXr::CreateImages()
{
    m_images.resize(m_xr->GetImageCount());
    for (auto& image : m_images) {
        image.color = CreateTexture(m_xr->GetColorFormat(), "XrRelayColorImage");
        if (m_xr->HasDepthImages()) {
            image.depth = CreateTexture(m_xr->GetDepthFormat(), "XrRelayDepthImage");
        }
    }
    XrFrameImages runtimeImages{};
    m_xr->GetFrameImages(runtimeImages);
    m_colorLink = CreateLink(m_images.front().color, runtimeImages.colorImage, GFX_TEXTURE_LAYOUT_COLOR_ATTACHMENT);
    if (m_xr->HasDepthImages()) {
        m_depthLink = CreateLink(m_images.front().depth, runtimeImages.depthImage, GFX_TEXTURE_LAYOUT_DEPTH_STENCIL_ATTACHMENT);
    }
}

bool RelayXr::ImagesFit() const
{
    GfxTextureInfo info{};
    if (m_images.empty() || m_images.size() != m_xr->GetImageCount() || gfxTextureGetInfo(m_images.front().color, &info) != GFX_RESULT_SUCCESS) {
        return false;
    }
    const GfxExtent2D extent{ m_xr->GetExtent() };
    return info.size.width == extent.width && info.size.height == extent.height && info.arrayLayerCount == m_xr->GetViewCount();
}

GfxTexture RelayXr::CreateTexture(GfxFormat format, const char* label) const
{
    const GfxExtent2D extent{ m_xr->GetExtent() };
    GfxTextureDescriptor descriptor{};
    descriptor.sType = GFX_STRUCTURE_TYPE_TEXTURE_DESCRIPTOR;
    descriptor.label = label;
    descriptor.type = GFX_TEXTURE_TYPE_2D;
    descriptor.size = { extent.width, extent.height, 1 };
    descriptor.arrayLayerCount = m_xr->GetViewCount();
    descriptor.mipLevelCount = 1;
    descriptor.sampleCount = GFX_SAMPLE_COUNT_1;
    descriptor.format = format;
    descriptor.usage = GFX_TEXTURE_USAGE_RENDER_ATTACHMENT | GFX_TEXTURE_USAGE_COPY_SRC;

    GfxTexture texture{};
    if (gfxDeviceCreateTexture(m_device, &descriptor, &texture) != GFX_RESULT_SUCCESS) {
        throw std::runtime_error("Could not create the XR images on the render device");
    }
    return texture;
}

void RelayXr::DestroyImages()
{
    if (m_images.empty()) {
        return;
    }
    gfxDeviceWaitIdle(m_device); // the frames that drew them
    m_localDevice->WaitIdle(); // the links' last writes
    for (const GfxDeviceLink link : { m_colorLink, m_depthLink }) {
        if (link) {
            gfxDeviceLinkDestroy(link);
        }
    }
    m_colorLink = {};
    m_depthLink = {};
    for (const auto& image : m_images) {
        for (const GfxTexture texture : { image.color, image.depth }) {
            if (texture) {
                gfxTextureDestroy(texture);
            }
        }
    }
    m_images.clear();
}

// Both images end in the layout they are drawn in, which is how the runtime takes them back
GfxDeviceLink RelayXr::CreateLink(GfxTexture source, GfxTexture destination, GfxTextureLayout layout) const
{
    const GfxExtent2D extent{ m_xr->GetExtent() };
    GfxTextureToTextureLinkDescriptor descriptor{};
    descriptor.sType = GFX_STRUCTURE_TYPE_TEXTURE_TO_TEXTURE_LINK_DESCRIPTOR;
    descriptor.label = "XrRelayLink";
    descriptor.copy.source = source;
    descriptor.copy.sourceFinalLayout = layout;
    descriptor.copy.destination = destination;
    descriptor.copy.destinationFinalLayout = layout;
    descriptor.copy.extent = { extent.width, extent.height, m_xr->GetViewCount() };
    descriptor.copy.mipLevelCount = 1;
    descriptor.sourceDevice = m_device;
    descriptor.sourceQueue = m_queue; // the frame's own queue: the copy follows its submit
    descriptor.destinationDevice = *m_localDevice;
    descriptor.destinationQueue = m_localDevice->GetQueue(prev::core::device::QueueType::GRAPHICS); // the runtime's
    descriptor.encoding = GFX_IMAGE_ENCODING_DEFAULT;

    GfxDeviceLink link{};
    if (gfxCreateTextureToTextureLink(&descriptor, &link) != GFX_RESULT_SUCCESS) {
        throw std::runtime_error("Could not link the render device's XR image to the runtime's");
    }
    return link;
}

// Before the runtime takes its image back: a transfer returns once its copy is submitted on the runtime's queue
void RelayXr::Relay()
{
    XrFrameImages runtimeImages{};
    if (!m_xr->GetFrameImages(runtimeImages) || runtimeImages.imageIndex >= m_images.size()) {
        return;
    }
    const RelayImage& image{ m_images[runtimeImages.imageIndex] };
    Transfer(m_colorLink, image.color, runtimeImages.colorImage);
    if (m_depthLink) {
        Transfer(m_depthLink, image.depth, runtimeImages.depthImage);
    }
}
} // namespace prev::xr

#endif
