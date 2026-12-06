#include "TestApp.h"
#include <prev/common/Logger.h>

#include <cstring>
#include <string>
#include <utility>

namespace {
bool ParseRenderBackend(const std::string& name, prev::core::engine::RenderBackend& outRenderBackend)
{
    const std::pair<const char*, prev::core::engine::RenderBackend> renderBackends[]{
        { "vulkan", prev::core::engine::RenderBackend::Vulkan },
        { "webgpu", prev::core::engine::RenderBackend::WebGPU },
        { "remote", prev::core::engine::RenderBackend::Remote }
    };
    for (const auto& [backendName, renderBackend] : renderBackends) {
        if (name == backendName) {
            outRenderBackend = renderBackend;
            return true;
        }
    }
    return false;
}

bool ParseWindowSystem(const std::string& name, prev::window::WindowSystem& outWindowSystem)
{
    const std::pair<const char*, prev::window::WindowSystem> windowSystems[]{
        { "auto", prev::window::WindowSystem::Auto },
        { "headless", prev::window::WindowSystem::Headless },
        { "win32", prev::window::WindowSystem::Win32 },
        { "macos", prev::window::WindowSystem::MacOS },
        { "ios", prev::window::WindowSystem::IOS },
        { "android", prev::window::WindowSystem::Android },
        { "emscripten", prev::window::WindowSystem::Emscripten },
        { "wayland", prev::window::WindowSystem::Wayland },
        { "xcb", prev::window::WindowSystem::Xcb },
        { "xlib", prev::window::WindowSystem::Xlib }
    };
    for (const auto& [systemName, windowSystem] : windowSystems) {
        if (name == systemName) {
            outWindowSystem = windowSystem;
            return true;
        }
    }
    return false;
}

void PrintUsage(const char* programName)
{
    printf("Usage: %s [options]\n", programName);
    printf("Options:\n");
    printf("  --width <int>          Window width (default: 1600)\n");
    printf("  --height <int>         Window height (default: 900)\n");
    printf("  --left <int>           Window X position (default: 40)\n");
    printf("  --top <int>            Window Y position (default: 40)\n");
    printf("  --fullscreen <0|1>     Enable fullscreen mode (default: 0)\n");
    printf("  --vsync <0|1>          Enable VSync (default: 1)\n");
    printf("  --color-managed <0|1>  Linear rendering + sRGB present (default: 1)\n");
    printf("  --validation <0|1>     Enable validation layers (default: 1)\n");
    printf("  --window-system <string>  Window system: auto, headless, win32, macos, ios, android, emscripten, wayland, xcb, xlib (default: auto)\n");
    printf("  --sample-count <int>   MSAA sample count (default: 4)\n");
    printf("  --swapchain-images <int>  Swapchain image count (default: 3)\n");
    printf("  --frames-in-flight <int>  Max frames in flight (default: 2)\n");
    printf("  --gpu-index <int>      GPU index to use (default: auto)\n");
    printf("  --backend <string>     Render backend: vulkan, webgpu, remote (default: platform)\n");
    printf("  --remote <address>     The gfx server remote renders on: host:port or ws://host:port (default: GFX_REMOTE, or one in-process)\n");
    printf("  --help                 Print this help message\n");
}

prev::core::engine::Config GetDefaultConfig()
{
    prev::core::engine::Config config{};
#ifdef __EMSCRIPTEN__
    config.renderBackend = prev::core::engine::RenderBackend::WebGPU;
#else
    config.renderBackend = prev::core::engine::RenderBackend::Vulkan;
#endif
    config.appName = "Test App";
    config.windowSize = { 1600, 900 };
    config.windowPosition = { 40, 40 };
    config.validation = true;
    config.VSync = true;
    config.samplesCount = 4;
    config.swapchainFrameCount = 3;
    config.maxFramesInFlight = 2;
    config.colorManaged = true; // color-managed (linear) pipeline by default; toggle with --color-managed
    return config;
}

bool ParseArgs(int argc, char** argv, prev::core::engine::Config& config)
{
    config = GetDefaultConfig();

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--width") == 0 && i + 1 < argc) {
            config.windowSize.x = std::stoi(argv[++i]);
        } else if (strcmp(argv[i], "--height") == 0 && i + 1 < argc) {
            config.windowSize.y = std::stoi(argv[++i]);
        } else if (strcmp(argv[i], "--left") == 0 && i + 1 < argc) {
            config.windowPosition.x = std::stoi(argv[++i]);
        } else if (strcmp(argv[i], "--top") == 0 && i + 1 < argc) {
            config.windowPosition.y = std::stoi(argv[++i]);
        } else if (strcmp(argv[i], "--fullscreen") == 0 && i + 1 < argc) {
            config.fullScreen = std::stoi(argv[++i]) != 0;
        } else if (strcmp(argv[i], "--vsync") == 0 && i + 1 < argc) {
            config.VSync = std::stoi(argv[++i]) != 0;
        } else if (strcmp(argv[i], "--color-managed") == 0 && i + 1 < argc) {
            config.colorManaged = std::stoi(argv[++i]) != 0;
        } else if (strcmp(argv[i], "--validation") == 0 && i + 1 < argc) {
            config.validation = std::stoi(argv[++i]) != 0;
        } else if (strcmp(argv[i], "--remote") == 0 && i + 1 < argc) {
            config.remoteAddress = argv[++i];
        } else if (strcmp(argv[i], "--window-system") == 0 && i + 1 < argc) {
            const std::string windowSystem{ argv[++i] };
            if (!ParseWindowSystem(windowSystem, config.windowSystem)) {
                printf("Unknown window system: %s\n", windowSystem.c_str());
                PrintUsage(argv[0]);
                return false;
            }
        } else if (strcmp(argv[i], "--sample-count") == 0 && i + 1 < argc) {
            config.samplesCount = static_cast<uint32_t>(std::stoi(argv[++i]));
        } else if (strcmp(argv[i], "--swapchain-images") == 0 && i + 1 < argc) {
            config.swapchainFrameCount = static_cast<uint32_t>(std::stoi(argv[++i]));
        } else if (strcmp(argv[i], "--frames-in-flight") == 0 && i + 1 < argc) {
            config.maxFramesInFlight = static_cast<uint32_t>(std::stoi(argv[++i]));
        } else if (strcmp(argv[i], "--gpu-index") == 0 && i + 1 < argc) {
            config.gpuIndex = std::stoi(argv[++i]);
        } else if (strcmp(argv[i], "--backend") == 0 && i + 1 < argc) {
            const std::string backend{ argv[++i] };
            if (!ParseRenderBackend(backend, config.renderBackend)) {
                printf("Unknown backend: %s\n", backend.c_str());
                PrintUsage(argv[0]);
                return false;
            }
        } else if (strcmp(argv[i], "--help") == 0) {
            PrintUsage(argv[0]);
            return false;
        } else {
            printf("Unknown option: %s\n", argv[i]);
            PrintUsage(argv[0]);
            return false;
        }
    }

    return true;
}
} // namespace

int PreVMain(int argc, char** argv)
{
    prev::core::engine::Config config{};
    if (!ParseArgs(argc, argv, config)) {
        return 1;
    }

    // On Emscripten, try/catch around Asyncify code is broken:
    // C++ exceptions thrown after an Asyncify suspend/resume cannot be caught
    // by a try/catch that was established before the suspension.
#ifndef __EMSCRIPTEN__
    try {
#endif
        prev_test::TestApp app{ config };
        app.Init();
        app.Run();
        app.ShutDown();
#ifndef __EMSCRIPTEN__
    } catch (const std::exception& err) {
        LOGE("Fatal error: %s", err.what());
        return 1;
    }
#endif

    return 0;
}
