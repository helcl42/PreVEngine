cmake_minimum_required(VERSION 3.16)

project(PreVEngine)

set_property(GLOBAL PROPERTY USE_FOLDERS ON)
set(SOURCE_GROUP_DELIMITER "/")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(DCMAKE_CXX_EXTENSIONS OFF)

file(GLOB SRC_LIST 
    "prev/*.h" "prev/*.cpp"
    "prev/common/*.h" "prev/common/*.cpp"
    "prev/common/pattern/*.h" "prev/common/pattern/*.cpp"
    "prev/core/*.h" "prev/core/*.cpp"
    "prev/core/engine/*.h" "prev/core/engine/*.cpp"
    "prev/core/engine/impl/*.h" "prev/core/engine/impl/*.cpp"
    "prev/core/memory/*.h" "prev/core/memory/*.cpp"
    "prev/core/device/*.h" "prev/core/device/*.cpp"
    "prev/core/instance/*.h" "prev/core/instance/*.cpp"
    "prev/core/sync/*.h" "prev/core/sync/*.cpp"
    "prev/event/*.h" "prev/event/*.cpp"
    "prev/input/*.h" "prev/input/*.cpp"
    "prev/input/mouse/*.h" "prev/input/mouse/*.cpp"
    "prev/input/keyboard/*.h" "prev/input/keyboard/*.cpp"
    "prev/input/touch/*.h" "prev/input/touch/*.cpp"
    "prev/input/gamepad/*.h" "prev/input/gamepad/*.cpp"
    "prev/input/gamepad/impl/evdev/*.h" "prev/input/gamepad/impl/evdev/*.cpp"
    "prev/input/gamepad/impl/windows/*.h" "prev/input/gamepad/impl/windows/*.cpp"
    "prev/input/gamepad/impl/emscripten/*.h" "prev/input/gamepad/impl/emscripten/*.cpp"
    "prev/input/gamepad/impl/android/*.h" "prev/input/gamepad/impl/android/*.cpp"
    "prev/input/gamepad/impl/apple/*.h"
    "prev/render/*.h" "prev/render/*.cpp"
    "prev/render/buffer/*.h" "prev/render/buffer/*.cpp"
    "prev/render/framebuffer/*.h" "prev/render/framebuffer/*.cpp"
    "prev/render/image/*.h" "prev/render/image/*.cpp"
    "prev/render/pass/*.h" "prev/render/pass/*.cpp"
    "prev/render/shader/*.h" "prev/render/shader/*.cpp"
    "prev/render/sampler/*.h" "prev/render/sampler/*.cpp"
    "prev/render/pipeline/*.h" "prev/render/pipeline/*.cpp"
    "prev/render/query/*.h" "prev/render/query/*.cpp"
    "prev/render/surface/*.h" "prev/render/surface/*.cpp"
    "prev/render/swapchain/*.h" "prev/render/swapchain/*.cpp"
    "prev/render/swapchain/presentable/*.h" "prev/render/swapchain/presentable/*.cpp"
    "prev/render/swapchain/headless/*.h" "prev/render/swapchain/headless/*.cpp"
    "prev/scene/*.h" "prev/scene/*.cpp"
    "prev/scene/component/*.h" "prev/scene/component/*.cpp"
    "prev/scene/graph/*.h" "prev/scene/graph/*.cpp"
    "prev/time/*.h" "prev/time/*.cpp"
    "prev/util/*.h" "prev/util/*.cpp"
    "prev/util/intersection/*.h" "prev/util/intersection/*.cpp"
    "prev/window/*.h" "prev/window/*.cpp"
    "prev/window/impl/*.h" "prev/window/impl/*.cpp"
    "prev/window/impl/windows/*.h" "prev/window/impl/windows/*.cpp"
    "prev/window/impl/xcb/*.h" "prev/window/impl/xcb/*.cpp"
    "prev/window/impl/wayland/*.h" "prev/window/impl/wayland/*.cpp"
    "prev/window/impl/android/*.h" "prev/window/impl/android/*.cpp"
    "prev/window/impl/macos/*.h" "prev/window/impl/macos/*.cpp"
    "prev/window/impl/ios/*.h" "prev/window/impl/ios/*.cpp"
    "prev/window/impl/headless/*.h" "prev/window/impl/headless/*.cpp"
    "prev/window/impl/emscripten/*.h" "prev/window/impl/emscripten/*.cpp"
    "prev/xr/*.h" "prev/xr/*.cpp"
    "prev/xr/open_xr/*.h" "prev/xr/open_xr/*.cpp"
    "prev/xr/open_xr/common/*.h" "prev/xr/open_xr/common/*.cpp"
    "prev/xr/open_xr/core/*.h" "prev/xr/open_xr/core/*.cpp"
    "prev/xr/open_xr/render/*.h" "prev/xr/open_xr/render/*.cpp"
    "prev/xr/open_xr/input/*.h" "prev/xr/open_xr/input/*.cpp"
    "prev/xr/open_xr/input/util/*.h" "prev/xr/open_xr/input/util/*.cpp"
    "prev/xr/open_xr/util/*.h" "prev/xr/open_xr/util/*.cpp"
    "prev/xr/web_xr/*.h" "prev/xr/web_xr/*.cpp"
    "prev/xr/web_xr/core/*.h" "prev/xr/web_xr/core/*.cpp"
    "prev/xr/web_xr/render/*.h" "prev/xr/web_xr/render/*.cpp"
    "prev/xr/web_xr/input/*.h" "prev/xr/web_xr/input/*.cpp"
)

set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} "${CMAKE_CURRENT_SOURCE_DIR}/cmake")  # for find_package

# Options to set
option(ENABLE_LOGGING "Prints LOG* messages to Terminal or Android Logcat." ON)
option(ENABLE_MULTITOUCH "Multi-touch screen support" OFF)
option(ENABLE_REVERSE_DEPTH "Enable reverse depth" OFF)
option(ENABLE_OPENXR "Enable OpenXR backend (native VR/AR)" OFF)
option(ENABLE_XR_EXTENDED_INIT "Enable XR extended init (currently applicable on Android only)" OFF)
option(ENABLE_XR_DEPTH "Enable XR Depth" OFF)
option(ENABLE_WEBXR "Enable WebXR (browser VR/AR over WebGPU) - experimental spike" OFF)
option(BUILD_VULKAN_BACKEND "Build Vulkan backend" ON)
option(BUILD_WEBGPU_BACKEND "Build WebGPU backend (requires Dawn)" ON)
option(BUILD_HEADLESS "Build without windowing system support (no surface creation)" OFF)
option(ENABLE_XCB "Linux: build the X11 window (XCB, with an Xlib handle on request)" ON)
option(ENABLE_WAYLAND "Linux: build the Wayland window" ON)
option(ENABLE_ASAN  "Enable Address Sanitizer"            OFF)
option(ENABLE_UBSAN "Enable Undefined Behavior Sanitizer" OFF)
option(ENABLE_TSAN  "Enable Thread Sanitizer"             OFF)

if (ENABLE_LOGGING)
    add_definitions(-DENABLE_LOGGING)
endif()
if (ENABLE_MULTITOUCH)
    add_definitions(-DENABLE_MULTITOUCH)
endif()
if (ENABLE_REVERSE_DEPTH)
    add_definitions(-DENABLE_REVERSE_DEPTH)
endif()
# XR umbrella: client/engine code keys only on ENABLE_XR; the backend (OpenXR vs WebXR) stays internal.
if(ENABLE_OPENXR OR (ENABLE_WEBXR AND EMSCRIPTEN))
    set(ENABLE_XR ON CACHE INTERNAL "XR enabled (OpenXR or WebXR backend)")
    add_definitions(-DENABLE_XR)
else()
    set(ENABLE_XR OFF CACHE INTERNAL "XR enabled (OpenXR or WebXR backend)")
endif()
if(ENABLE_OPENXR)
    add_definitions(-DENABLE_OPENXR)
endif()
# Single-pass stereo via multiview (SV_ViewID + per-view arrays). OFF => stereo is rendered per-eye
# (one pass per eye). WebGPU/WGSL has no multiview, so WebXR is ALWAYS per-eye regardless of this option;
# the option only affects OpenXR (native Vulkan), letting it choose multiview or per-eye rendering.
option(ENABLE_MULTIVIEW "Use single-pass multiview stereo (OpenXR only; WebXR is always per-eye)" ON)

# MAX_VIEW_COUNT = total XR eyes the camera/CameraEvent carry per frame: 2 for stereo XR, 1 otherwise.
# Single source of truth for "how many views exist".
if(ENABLE_XR)
    set(MAX_VIEW_COUNT 2 CACHE STRING "Number of XR eyes (total views)" FORCE)
else()
    set(MAX_VIEW_COUNT 1 CACHE STRING "Number of XR eyes (total views)" FORCE)
endif()

# MAX_PER_PASS_VIEW_COUNT = views rendered in ONE pass (shader/UBO array width), DERIVED from the eye count:
# all eyes at once when multiview (OpenXR + ENABLE_MULTIVIEW, via SV_ViewID), else 1 (per-eye / mono).
# WebGPU/WGSL has no multiview, so WebXR is always per-eye (= 1) regardless of ENABLE_MULTIVIEW.
if(ENABLE_OPENXR AND ENABLE_MULTIVIEW)
    set(MAX_PER_PASS_VIEW_COUNT ${MAX_VIEW_COUNT} CACHE STRING "Shader views per pass (multiview = all eyes)" FORCE)
else()
    set(MAX_PER_PASS_VIEW_COUNT 1 CACHE STRING "Shader views per pass (per-eye / mono = 1)" FORCE)
endif()
if(ENABLE_XR_DEPTH)
    add_definitions(-DENABLE_XR_DEPTH)
endif()
if(ENABLE_WEBXR)
    if(EMSCRIPTEN)
        add_definitions(-DENABLE_WEBXR)
    else()
        message(WARNING "ENABLE_WEBXR is web-only (Emscripten/WebGPU) - ignoring on this platform")
    endif()
endif()

include_directories("external")

# Emscripten forces WebGPU-only build
if(EMSCRIPTEN)
    set(BUILD_VULKAN_BACKEND OFF CACHE BOOL "Vulkan not available on web" FORCE)
    set(BUILD_WEBGPU_BACKEND ON CACHE BOOL "" FORCE)
    # Sanitizers are not supported on web - force off so the flags never reach the Emscripten link.
    set(ENABLE_ASAN  OFF CACHE BOOL "Sanitizers not supported on web" FORCE)
    set(ENABLE_UBSAN OFF CACHE BOOL "Sanitizers not supported on web" FORCE)
    set(ENABLE_TSAN  OFF CACHE BOOL "Sanitizers not supported on web" FORCE)
    add_definitions(-DWORM_HOLES_SINGLE_THREADED)
endif()

# ---------------------------------------------------------------------------
# Sanitizers (Clang/GCC; AddressSanitizer also on MSVC). The derivation lives
# here once and is carried by the prev_sanitizers INTERFACE target, which every
# first-party target links (PreVEngine, the examples, the tests). Vendored code
# under external/ is left uninstrumented - it is never linked against this target.
# ASan and TSan are mutually exclusive; UBSan combines with either.
# ---------------------------------------------------------------------------
if(ENABLE_ASAN AND ENABLE_TSAN)
    message(FATAL_ERROR "ENABLE_ASAN and ENABLE_TSAN are mutually exclusive")
endif()

add_library(prev_sanitizers INTERFACE)
if(MSVC)
    if(ENABLE_ASAN)
        target_compile_options(prev_sanitizers INTERFACE /fsanitize=address)
        message(STATUS "Sanitizers enabled: address (MSVC)")
    endif()
    if(ENABLE_UBSAN OR ENABLE_TSAN)
        message(WARNING "UBSan/TSan are not supported on MSVC - ignoring")
    endif()
else()
    set(_prev_sanitizers "")
    if(ENABLE_ASAN)
        list(APPEND _prev_sanitizers address)
    endif()
    if(ENABLE_UBSAN)
        list(APPEND _prev_sanitizers undefined)
    endif()
    if(ENABLE_TSAN)
        list(APPEND _prev_sanitizers thread)
    endif()
    if(_prev_sanitizers)
        string(REPLACE ";" "," _prev_sanitizers_flag "${_prev_sanitizers}")
        target_compile_options(prev_sanitizers INTERFACE -fsanitize=${_prev_sanitizers_flag} -fno-omit-frame-pointer -g)
        target_link_options(prev_sanitizers INTERFACE -fsanitize=${_prev_sanitizers_flag})
        message(STATUS "Sanitizers enabled: ${_prev_sanitizers_flag}")
    endif()
endif()

if(IOS OR ANDROID OR ENABLE_OPENXR)
    set(BUILD_WEBGPU_BACKEND OFF CACHE BOOL "WebGPU not supported on mobile and OpenXR" FORCE)
endIf()

# Add gfx as a subdirectory — it manages its own sources, backends, and Dawn
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(BUILD_CPP_WRAPPER OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

# gfx makes surfaces for exactly the Linux windows built here (the X11 window hands it an Xlib or XCB handle)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND NOT ANDROID)
    set(GFX_ENABLE_X11 ${ENABLE_XCB} CACHE BOOL "" FORCE)
    set(GFX_ENABLE_XCB ${ENABLE_XCB} CACHE BOOL "" FORCE)
    set(GFX_ENABLE_WAYLAND ${ENABLE_WAYLAND} CACHE BOOL "" FORCE)
endif()

add_subdirectory(external/gfx)

include_directories("external/worm_holes/WormHoles")
include_directories(SYSTEM "external/glm")

# OpenXR: Vulkan-only, fetch OpenXR loader
if(ENABLE_OPENXR)
    set(BUILD_WEBGPU_BACKEND OFF CACHE BOOL "WebGPU not supported with OpenXR" FORCE)

    include(FetchContent)
    set(DYNAMIC_LOADER OFF CACHE BOOL "Build OpenXR loader as static library" FORCE)
    set(BUILD_API_LAYERS OFF CACHE BOOL "" FORCE)
    set(BUILD_WITH_SYSTEM_JSONCPP OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        openxr_sdk
        GIT_REPOSITORY https://github.com/KhronosGroup/OpenXR-SDK.git
        GIT_TAG        release-1.1.59
    )
    FetchContent_MakeAvailable(openxr_sdk)
endif()

if(WIN32)
    message("${PROJECT_NAME} - Windows")
    add_definitions(-DTARGET_PLATFORM_WINDOWS)
    add_definitions(-DWIN32_LEAN_AND_MEAN)

    add_library(${PROJECT_NAME} STATIC ${SRC_LIST})

    target_include_directories(${PROJECT_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(${PROJECT_NAME} gfx)

elseif(IOS)
    message("${PROJECT_NAME} - iOS")
    add_definitions(-DTARGET_PLATFORM_IOS)

    include_directories("platform/ios")

    file(GLOB IOS_SRC_LIST 
        "platform/ios/*.h" "platform/ios/*.mm"
        "prev/window/impl/ios/*.h" "prev/window/impl/ios/*.mm"
        "prev/input/gamepad/impl/apple/*.mm"
    )
    
    find_library(UIKIT_LIB UIKit)
    find_library(GAME_CONTROLLER_LIB GameController)
    find_library(METALKIT_LIB METALKit)
    find_library(FOUNDATION_LIB Foundation)
  
    add_library(${PROJECT_NAME} STATIC
        ${SRC_LIST}
        ${IOS_SRC_LIST}
    )

    target_include_directories(${PROJECT_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

    target_link_libraries(${PROJECT_NAME} 
        gfx
        ${UIKIT_LIB}
        ${METALKIT_LIB}
        ${FOUNDATION_LIB}
        ${GAME_CONTROLLER_LIB}
    )
    
elseif(APPLE)
    message("${PROJECT_NAME} - MacOS")
    add_definitions(-DTARGET_PLATFORM_MACOS)

    include_directories("platform/macos")

    file(GLOB MACOS_SRC_LIST 
        "platform/macos/*.h" "platform/macos/*.mm"
        "prev/window/impl/macos/*.h" "prev/window/impl/macos/*.mm"
        "prev/input/gamepad/impl/apple/*.mm"
    )
    
    find_library(COCOA_LIB Cocoa)
    find_library(GAME_CONTROLLER_LIB GameController)
    find_library(QUARTZ_CORE_LIB QuartzCore)

    add_library(${PROJECT_NAME} STATIC
        ${SRC_LIST}
        ${MACOS_SRC_LIST}
    )

    target_include_directories(${PROJECT_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

    target_link_libraries(${PROJECT_NAME} 
        gfx
        ${COCOA_LIB}
        ${QUARTZ_CORE_LIB}
        ${GAME_CONTROLLER_LIB}
    )
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND NOT ANDROID)
    message("${PROJECT_NAME} - Linux")
    add_definitions(-DTARGET_PLATFORM_LINUX)

    add_library(${PROJECT_NAME} STATIC ${SRC_LIST})
    target_link_libraries(${PROJECT_NAME} gfx pthread)

    if(BUILD_HEADLESS)
        message("${PROJECT_NAME} - Linux headless (no X11/XCB/Wayland)")
    else()
        # Every window whose libraries are present is built in; Config::windowSystem picks one at run time.
        set(LINUX_WINDOWS "")
        if(ENABLE_XCB)
            find_package(XCB)
            find_package(X11)
            find_package(X11_XCB)
            find_library(XKB "xkbcommon" DOC "XKB Keyboard library")
            if(XCB_FOUND AND X11_FOUND AND X11_XCB_FOUND AND XKB)
                add_definitions(-DTARGET_PLATFORM_XCB)
                include_directories(${XCB_INCLUDE_DIRS} ${X11_INCLUDE_DIR} ${X11_XCB_INCLUDE_DIR})
                target_link_libraries(${PROJECT_NAME} ${XCB_LIBRARIES} ${XKB} ${X11_LIBRARIES} ${X11_XCB_LIBRARIES})
                if (ENABLE_MULTITOUCH)               #adds 8.5KB to exe size
                    target_link_libraries(${PROJECT_NAME} ${X11_Xinput_LIB})
                    add_definitions(-DENABLE_MULTITOUCH)
                endif()
                list(APPEND LINUX_WINDOWS "X11")
            else()
                message(WARNING "${PROJECT_NAME} - X11/XCB/xkbcommon libraries not found: no X11 window")
            endif()
        endif()
        if(ENABLE_WAYLAND)
            find_package(Wayland)
            if(WAYLAND_CLIENT_FOUND)
                add_definitions(-DTARGET_PLATFORM_WAYLAND)
                include_directories("platform/wayland" ${WAYLAND_CLIENT_INCLUDE_DIR})
                file(GLOB WAYLAND_SRC_LIST "platform/wayland/*.h" "platform/wayland/*.c")
                target_sources(${PROJECT_NAME} PRIVATE ${WAYLAND_SRC_LIST})
                target_link_libraries(${PROJECT_NAME} ${WAYLAND_CLIENT_LIBRARIES})
                list(APPEND LINUX_WINDOWS "Wayland")
            else()
                message(WARNING "${PROJECT_NAME} - wayland-client not found: no Wayland window")
            endif()
        endif()
        if(NOT LINUX_WINDOWS)
            message(FATAL_ERROR "No Linux window system: enable ENABLE_XCB or ENABLE_WAYLAND with its libraries installed.")
        endif()
        message("${PROJECT_NAME} - Linux windows: ${LINUX_WINDOWS}")
    endif()

    # gfx detects Wayland itself and publicly defines GFX_HAS_WAYLAND. WaylandWindowImpl.cpp is globbed
    # into every Linux build and self-guards on that macro, so it needs platform/wayland on the include path
    # exactly when gfx defined it (e.g. gfx found Wayland where FindWayland above did not) - and never in a
    # headless build, where gfx defines nothing.
    # gfx's GFX_HAS_WAYLAND is a directory-scoped variable not visible here, so read the actual gfx
    # target definition instead - the same condition that gates the WaylandWindowImpl source.
    get_target_property(_gfx_compile_defs gfx INTERFACE_COMPILE_DEFINITIONS)
    if(_gfx_compile_defs MATCHES "GFX_HAS_WAYLAND")
        include_directories("platform/wayland")
    endif()

    target_include_directories(${PROJECT_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

elseif(ANDROID)
    message("${PROJECT_NAME} - Android")
    add_definitions(-DTARGET_PLATFORM_ANDROID)

    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -std=c++17 -O3")

    add_definitions(-DGLM_FORCE_CXX17)

    include_directories("platform/android")
    include_directories("${ANDROID_NDK}/sources/android/native_app_glue")

    file(GLOB ANDROID_SRC_LIST "platform/android/*.h" "platform/android/*.c" "platform/android/*.cpp")
    file(GLOB ANDROID_NATIVE_GLUE_SRC_LIST "${ANDROID_NDK}/sources/android/native_app_glue/*.h" "${ANDROID_NDK}/sources/android/native_app_glue/*.c" "${ANDROID_NDK}/sources/android/native_app_glue/*.cpp")

    add_library(${PROJECT_NAME} STATIC 
        ${SRC_LIST}
        ${ANDROID_SRC_LIST}
        ${ANDROID_NATIVE_GLUE_SRC_LIST}
    )

    target_include_directories(${PROJECT_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(${PROJECT_NAME} gfx)

elseif(EMSCRIPTEN)
    message("${PROJECT_NAME} - Emscripten/Web")
    add_definitions(-DTARGET_PLATFORM_EMSCRIPTEN)

    add_library(${PROJECT_NAME} STATIC ${SRC_LIST})

    target_include_directories(${PROJECT_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(${PROJECT_NAME} gfx)
    target_compile_options(${PROJECT_NAME} PUBLIC "SHELL:-sDISABLE_EXCEPTION_CATCHING=0")
    target_link_options(${PROJECT_NAME} PUBLIC "SHELL:-sASYNCIFY=1" "SHELL:-sDISABLE_EXCEPTION_CATCHING=0")
else()
    message(FATAL_ERROR "Unsupported platform.")
endif()

if(ENABLE_OPENXR)
    message("${PROJECT_NAME} - Using OpenXR")
    target_link_libraries(${PROJECT_NAME} openxr_loader)
    target_include_directories(${PROJECT_NAME} PUBLIC ${openxr_sdk_SOURCE_DIR}/include)
    if(ENABLE_XR_DEPTH)
        message("${PROJECT_NAME} - Using XR Depth")
    else()
        message("${PROJECT_NAME} - Not using XR Depth")
    endif()
else()
    message("${PROJECT_NAME} - Not using XR")
endif()

# Propagate MAX_PER_PASS_VIEW_COUNT (shader/UBO view count) and MAX_VIEW_COUNT (XR eyes held by camera/events)
target_compile_definitions(${PROJECT_NAME} PUBLIC MAX_PER_PASS_VIEW_COUNT_VALUE=${MAX_PER_PASS_VIEW_COUNT})
target_compile_definitions(${PROJECT_NAME} PUBLIC MAX_VIEW_COUNT_VALUE=${MAX_VIEW_COUNT})
# ENABLE_MULTIVIEW must reach consumers (the examples) too: their C++ gate (#ifdef ENABLE_MULTIVIEW) has to
# match the multiview shaders (which get -DENABLE_MULTIVIEW). add_definitions is directory-scoped and would
# NOT cross add_subdirectory into Examples/, so propagate it PUBLIC via the target instead.
if(ENABLE_OPENXR AND ENABLE_MULTIVIEW)
    target_compile_definitions(${PROJECT_NAME} PUBLIC ENABLE_MULTIVIEW)
endif()

# Sanitizers (see top-level CMakeLists). No-op unless ENABLE_ASAN/UBSAN/TSAN is set.
target_link_libraries(${PROJECT_NAME} prev_sanitizers)
