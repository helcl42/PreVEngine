#ifndef __ENGINE_CONFIG_H__
#define __ENGINE_CONFIG_H__

#include "../../common/Common.h"
#include "../../input/gamepad/GamepadCommon.h"
#include "../../window/WindowCommon.h"

namespace prev::core::engine {
enum class RenderBackend {
    Vulkan,
    WebGPU,
    Remote // renders on a gfx server, at Config::remoteAddress, and shows the frames here
};

enum class XrMode {
    VR,
    AR
};

struct Config {
    bool validation{ true };

#if defined(__EMSCRIPTEN__)
    RenderBackend renderBackend{ RenderBackend::WebGPU };
#else
    RenderBackend renderBackend{ RenderBackend::Vulkan };
#endif

    std::string remoteAddress{}; // "host:port" or "ws://host:port"; empty: GFX_REMOTE, or a server in this process (not in a browser)

    std::string appName{ "PreVEngine - Demo" };

    prev::window::WindowSystem windowSystem{ prev::window::WindowSystem::Auto }; // Headless opens no window

    bool colorManaged{ false }; // linear content shown in sRGB: by the target's format, else by the app's shaders

    bool fullScreen{ false };

    glm::ivec2 windowSize{ 1920, 1080 };

    glm::ivec2 windowPosition{ 40, 40 };

    bool VSync{ true };
    float fixedDeltaTime{ 0.0f }; // advance by this per frame instead of the wall clock (0 = wall clock; ignored under XR);

    uint32_t swapchainFrameCount{ 3 };

    uint32_t maxFramesInFlight{ 0 }; // 0 = match swapchain image count

    uint32_t samplesCount{ 1 };

    int32_t gpuIndex{ -1 };

    XrMode xrMode{ XrMode::VR }; // initial XR compositing mode (XR builds only)

    prev::input::gamepad::GamepadDeadZones gamepadDeadZones{};
};
} // namespace prev::core::engine

#endif // !__ENGINE_CONFIG_H__
