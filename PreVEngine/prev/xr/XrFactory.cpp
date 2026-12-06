#include "XrFactory.h"

#ifdef ENABLE_XR

#include "RelayXr.h"

#if defined(ENABLE_WEBXR)
#include "web_xr/WebXr.h"
#elif defined(ENABLE_OPENXR)
#include "open_xr/OpenXr.h"
#endif

namespace prev::xr {
std::unique_ptr<IXr> XrFactory::Create(const prev::core::engine::Config& config) const
{
#if defined(ENABLE_WEBXR)
    auto xr = std::make_unique<web_xr::WebXr>(config.xrMode, config.colorManaged);
    if (config.renderBackend == prev::core::engine::RenderBackend::WebGPU) {
        return xr;
    }
    // WebXR binds only the browser's WebGPU device
    return std::make_unique<RelayXr>(std::move(xr), config.appName, config.validation, prev::core::engine::RenderBackend::WebGPU);
#elif defined(ENABLE_OPENXR)
    auto xr = std::make_unique<open_xr::OpenXr>(config.xrMode, config.colorManaged);
    if (config.renderBackend == prev::core::engine::RenderBackend::Vulkan) {
        return xr;
    }
    // OpenXR binds only a Vulkan device
    return std::make_unique<RelayXr>(std::move(xr), config.appName, config.validation, prev::core::engine::RenderBackend::Vulkan);
#else
#error "Not implemented XR backend!"
#endif
}
} // namespace prev::xr

#endif
