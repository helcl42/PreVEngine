#include "EmscriptenWindowImpl.h"

#ifdef __EMSCRIPTEN__

#include <emscripten.h>
#include <emscripten/html5.h>

#include <algorithm>
#include <cmath>

namespace prev::window::impl::emscripten {
namespace {
    // Convert DOM KeyboardEvent.keyCode (which uses Windows virtual key codes) to USB HID codes.
    const uint8_t DOM_TO_HID[256] = {
        0, 0, 0, 0, 0, 0, 0, 0, 42, 43, 0, 0, 0, 40, 0, 0, // 16
        225, 224, 226, 72, 57, 0, 0, 0, 0, 0, 0, 41, 0, 0, 0, 0, // 32
        44, 75, 78, 77, 74, 80, 82, 79, 81, 0, 0, 0, 70, 73, 76, 0, // 48
        39, 30, 31, 32, 33, 34, 35, 36, 37, 38, 0, 0, 0, 0, 0, 0, // 64
        0, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, // 80
        19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 0, 0, 0, 0, 0, // 96
        98, 89, 90, 91, 92, 93, 94, 95, 96, 97, 85, 87, 0, 86, 99, 84, // 112
        58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 104, 105, 106, 107, // 128
        108, 109, 110, 111, 112, 113, 114, 115, 0, 0, 0, 0, 0, 0, 0, 0, // 144
        83, 71, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, // 160
        225, 229, 224, 228, 226, 230, 0, 0, 0, 0, 0, 0, 0, 127, 128, 129, // 176
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 51, 46, 54, 45, 55, 56, // 192
        53, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, // 208
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 47, 49, 48, 52, 0, // 224
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, // 240
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 // 256
    };

    ButtonType ToButtonType(unsigned short button)
    {
        switch (button) {
        case 0:
            return ButtonType::LEFT;
        case 1:
            return ButtonType::MIDDLE;
        case 2:
            return ButtonType::RIGHT;
        default:
            return ButtonType::NONE;
        }
    }

    // A numeric canvas property, e.g. clientWidth; 0 without a canvas
    double GetCanvasProperty(const std::string& canvasSelector, const char* property)
    {
        // clang-format off
        return EM_ASM_DOUBLE({
            var canvas = document.querySelector(UTF8ToString($0));
            return canvas ? canvas[UTF8ToString($1)] : 0;
        }, canvasSelector.c_str(), property);
        // clang-format on
    }

    // The observer's last device-pixel content box, "w" or "h"; 0 before it measures
    double GetObservedDevicePixels(const char* axis)
    {
        // clang-format off
        return EM_ASM_DOUBLE({
            var box = window.__canvasDevicePx;
            return box ? box[UTF8ToString($0)] : 0;
        }, axis);
        // clang-format on
    }
} // namespace

EmscriptenWindowImpl::EmscriptenWindowImpl(const WindowInfo& windowInfo)
    : WindowImpl()
{
    m_info = windowInfo;
    m_running = true;

    EmscriptenFullscreenChangeEvent fullscreenStatus{};
    if (emscripten_get_fullscreen_status(&fullscreenStatus) == EMSCRIPTEN_RESULT_SUCCESS) {
        m_info.fullScreen = fullscreenStatus.isFullscreen;
    }
    FitSurfaceToCanvas();

    SetTitle(windowInfo.title);

    // Register HTML5 event callbacks
    emscripten_set_mousemove_callback(m_canvasSelector.c_str(), this, true, MouseCallback);
    emscripten_set_mousedown_callback(m_canvasSelector.c_str(), this, true, MouseCallback);
    emscripten_set_mouseup_callback(m_canvasSelector.c_str(), this, true, MouseCallback);
    emscripten_set_keydown_callback(EMSCRIPTEN_EVENT_TARGET_DOCUMENT, this, true, KeyCallback);
    emscripten_set_keyup_callback(EMSCRIPTEN_EVENT_TARGET_DOCUMENT, this, true, KeyCallback);
    emscripten_set_resize_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, this, true, ResizeCallback);
    emscripten_set_blur_callback(m_canvasSelector.c_str(), this, true, FocusCallback);
    emscripten_set_focus_callback(m_canvasSelector.c_str(), this, true, FocusCallback);
    emscripten_set_fullscreenchange_callback(EMSCRIPTEN_EVENT_TARGET_DOCUMENT, this, true, FullscreenChangeCallback);
    emscripten_set_touchstart_callback(m_canvasSelector.c_str(), this, true, TouchCallback);
    emscripten_set_touchmove_callback(m_canvasSelector.c_str(), this, true, TouchCallback);
    emscripten_set_touchend_callback(m_canvasSelector.c_str(), this, true, TouchCallback);
    emscripten_set_touchcancel_callback(m_canvasSelector.c_str(), this, true, TouchCallback);

    ObserveDevicePixelBox();

    // Push initial events
    m_eventQueue.Push(OnInitEvent());
    m_eventQueue.Push(OnResizeEvent(m_info.size.width, m_info.size.height));
    m_eventQueue.Push(OnFocusEvent(true));
    if (m_info.fullScreen) {
        m_eventQueue.Push(OnFullScreenEvent(true));
    }
}

EmscriptenWindowImpl::~EmscriptenWindowImpl()
{
    const char* canvas{ m_canvasSelector.c_str() };
    emscripten_set_mousemove_callback(canvas, nullptr, true, nullptr);
    emscripten_set_mousedown_callback(canvas, nullptr, true, nullptr);
    emscripten_set_mouseup_callback(canvas, nullptr, true, nullptr);
    emscripten_set_keydown_callback(EMSCRIPTEN_EVENT_TARGET_DOCUMENT, nullptr, true, nullptr);
    emscripten_set_keyup_callback(EMSCRIPTEN_EVENT_TARGET_DOCUMENT, nullptr, true, nullptr);
    emscripten_set_resize_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, nullptr, true, nullptr);
    emscripten_set_blur_callback(canvas, nullptr, true, nullptr);
    emscripten_set_focus_callback(canvas, nullptr, true, nullptr);
    emscripten_set_fullscreenchange_callback(EMSCRIPTEN_EVENT_TARGET_DOCUMENT, nullptr, true, nullptr);
    emscripten_set_touchstart_callback(canvas, nullptr, true, nullptr);
    emscripten_set_touchmove_callback(canvas, nullptr, true, nullptr);
    emscripten_set_touchend_callback(canvas, nullptr, true, nullptr);
    emscripten_set_touchcancel_callback(canvas, nullptr, true, nullptr);

    // clang-format off
    EM_ASM({
        if (window.__canvasDevicePxObserver) {
            window.__canvasDevicePxObserver.disconnect();
            window.__canvasDevicePxObserver = null;
        }
        window.__canvasDevicePx = null;
    });
    // clang-format on
}

bool EmscriptenWindowImpl::PollEvent(bool waitForEvent, Event& outEvent)
{
    if (!m_eventQueue.IsEmpty()) {
        outEvent = m_eventQueue.Pop();
        return true;
    }
    return false;
}

void EmscriptenWindowImpl::SetTitle(const std::string& title)
{
    m_info.title = title;
    emscripten_set_window_title(title.c_str());
}

void EmscriptenWindowImpl::SetPosition(int32_t x, int32_t y)
{
    m_info.position = { x, y };
}

void EmscriptenWindowImpl::SetSize(uint32_t w, uint32_t h)
{
    FitSurfaceToCanvas(); // layout sizes the canvas
}

void EmscriptenWindowImpl::SetFullScreen(bool fullScreen)
{
    // m_info.fullScreen follows FullscreenChangeCallback - the browser can refuse or exit on its own
    if (fullScreen) {
        emscripten_request_fullscreen(m_canvasSelector.c_str(), true); // deferred to the next user input event when not called from one
    } else {
        emscripten_exit_fullscreen();
    }
}

// Refits the surface on every device-pixel box change: layout, fullscreen, rotation, zoom
void EmscriptenWindowImpl::ObserveDevicePixelBox()
{
    // clang-format off
    EM_ASM({
        var canvas = document.querySelector(UTF8ToString($0));
        if (!canvas || !window.ResizeObserver) {
            return;
        }
        if (window.__canvasDevicePxObserver) {
            window.__canvasDevicePxObserver.disconnect();
        } else {
            document.addEventListener('fullscreenchange', function() { window.__canvasDevicePx = null; }); // remeasured in the new layout
        }
        window.__canvasDevicePxObserver = new ResizeObserver(function(entries) {
            var entry = entries[entries.length - 1];
            var box = entry.devicePixelContentBoxSize && entry.devicePixelContentBoxSize[0];
            var w = box ? box.inlineSize : Math.round(entry.contentRect.width * devicePixelRatio); // Safari: no device-pixel box
            var h = box ? box.blockSize : Math.round(entry.contentRect.height * devicePixelRatio);
            var prev = window.__canvasDevicePx;
            if (w <= 0 || h <= 0 || (prev && prev.w === w && prev.h === h)) {
                return;
            }
            window.__canvasDevicePx = { w: w, h: h };
            window.dispatchEvent(new Event('resize'));
        });
        try {
            window.__canvasDevicePxObserver.observe(canvas, { box: 'device-pixel-content-box' });
        } catch (e) {
            window.__canvasDevicePxObserver.observe(canvas);
        }
    }, m_canvasSelector.c_str());
    // clang-format on
}

// The surface is the canvas's device-pixel content box, so it maps 1:1; until measured, layout's box or the display
// stands in. The larger of display and viewport caps it: a canvas sized by its own attributes cannot run away.
void EmscriptenWindowImpl::FitSurfaceToCanvas()
{
    const double devicePixelRatio{ emscripten_get_device_pixel_ratio() };
    EmscriptenFullscreenChangeEvent status{};
    if (emscripten_get_fullscreen_status(&status) != EMSCRIPTEN_RESULT_SUCCESS || status.screenWidth <= 0 || status.screenHeight <= 0) {
        return; // keep the current size; a resize event will retry
    }

    double width{ GetObservedDevicePixels("w") };
    double height{ GetObservedDevicePixels("h") };
    if (width <= 0.0 || height <= 0.0) {
        width = GetCanvasProperty(m_canvasSelector, "clientWidth") * devicePixelRatio;
        height = GetCanvasProperty(m_canvasSelector, "clientHeight") * devicePixelRatio;
    }

    // clang-format off
    const double viewportWidth{ EM_ASM_DOUBLE({ return window.innerWidth; }) };
    const double viewportHeight{ EM_ASM_DOUBLE({ return window.innerHeight; }) };
    // clang-format on
    const double boundWidth{ std::max<double>(status.screenWidth, viewportWidth) * devicePixelRatio };
    const double boundHeight{ std::max<double>(status.screenHeight, viewportHeight) * devicePixelRatio };
    if (width <= 0.0 || height <= 0.0) {
        width = boundWidth;
        height = boundHeight;
    }

    const double scale{ std::min({ 1.0, 1.01 * boundWidth / width, 1.01 * boundHeight / height }) }; // 1% for rounding
    m_info.size = { static_cast<uint32_t>(std::lround(width * scale)), static_cast<uint32_t>(std::lround(height * scale)) };
    emscripten_set_canvas_element_size(m_canvasSelector.c_str(), m_info.size.width, m_info.size.height);
}

EmscriptenWindowImpl::InputMapping EmscriptenWindowImpl::GetInputMapping() const
{
    InputMapping mapping{};
    mapping.offsetX = GetCanvasProperty(m_canvasSelector, "clientLeft"); // the border
    mapping.offsetY = GetCanvasProperty(m_canvasSelector, "clientTop");
    const double contentWidth{ GetCanvasProperty(m_canvasSelector, "clientWidth") };
    const double contentHeight{ GetCanvasProperty(m_canvasSelector, "clientHeight") };
    if (contentWidth > 0.0 && contentHeight > 0.0) {
        mapping.scaleX = static_cast<double>(m_info.size.width) / contentWidth;
        mapping.scaleY = static_cast<double>(m_info.size.height) / contentHeight;
    }
    return mapping;
}

void EmscriptenWindowImpl::SetMouseCursorVisible(bool visible)
{
    m_mouseCursorVisible = visible;
    if (!visible) {
        emscripten_request_pointerlock(m_canvasSelector.c_str(), true);
    } else {
        emscripten_exit_pointerlock();
    }
}

GfxPlatformWindowHandle EmscriptenWindowImpl::GetNativeWindowHandle() const
{
    return gfxPlatformWindowHandleFromEmscripten(m_canvasSelector.c_str());
}

EM_BOOL EmscriptenWindowImpl::MouseCallback(int eventType, const EmscriptenMouseEvent* mouseEvent, void* userData)
{
    auto* self = static_cast<EmscriptenWindowImpl*>(userData);

    const ButtonType btn = ToButtonType(mouseEvent->button);

    const InputMapping mapping{ self->GetInputMapping() };
    int32_t x, y;
    if (self->m_hasFocus && self->m_mouseLocked) {
        x = static_cast<int32_t>(std::lround(mouseEvent->movementX * mapping.scaleX));
        y = static_cast<int32_t>(std::lround(mouseEvent->movementY * mapping.scaleY));
    } else {
        x = static_cast<int32_t>(std::lround((mouseEvent->targetX - mapping.offsetX) * mapping.scaleX));
        y = static_cast<int32_t>(std::lround((mouseEvent->targetY - mapping.offsetY) * mapping.scaleY));
    }

    switch (eventType) {
    case EMSCRIPTEN_EVENT_MOUSEMOVE:
        self->m_eventQueue.Push(self->OnMouseEvent(ActionType::MOVE, x, y, ButtonType::NONE));
        break;
    case EMSCRIPTEN_EVENT_MOUSEDOWN:
        self->m_eventQueue.Push(self->OnMouseEvent(ActionType::DOWN, x, y, btn));
        break;
    case EMSCRIPTEN_EVENT_MOUSEUP:
        self->m_eventQueue.Push(self->OnMouseEvent(ActionType::UP, x, y, btn));
        break;
    }
    return EM_TRUE;
}

EM_BOOL EmscriptenWindowImpl::KeyCallback(int eventType, const EmscriptenKeyboardEvent* keyEvent, void* userData)
{
    auto* self = static_cast<EmscriptenWindowImpl*>(userData);

    uint8_t keyCode = DOM_TO_HID[keyEvent->keyCode & 0xFF];
    // Legacy DOM keyCode is one value for both keys of a modifier pair, so the table maps each to its LEFT
    // HID usage; use the event location to pick the right-hand variant (HID right = left + 4).
    if (keyEvent->location == 2 /* DOM_KEY_LOCATION_RIGHT */ && keyCode >= 224 && keyCode <= 227) {
        keyCode += 4;
    }

    switch (eventType) {
    case EMSCRIPTEN_EVENT_KEYDOWN:
        self->m_eventQueue.Push(self->OnKeyEvent(ActionType::DOWN, keyCode));
        break;
    case EMSCRIPTEN_EVENT_KEYUP:
        self->m_eventQueue.Push(self->OnKeyEvent(ActionType::UP, keyCode));
        break;
    }
    return EM_TRUE;
}

EM_BOOL EmscriptenWindowImpl::ResizeCallback(int eventType, const EmscriptenUiEvent* uiEvent, void* userData)
{
    auto* self = static_cast<EmscriptenWindowImpl*>(userData);
    const auto previous{ self->m_info.size };
    self->FitSurfaceToCanvas();
    if (self->m_info.size.width != previous.width || self->m_info.size.height != previous.height) {
        self->m_eventQueue.Push(self->OnResizeEvent(self->m_info.size.width, self->m_info.size.height));
    }
    return EM_TRUE;
}

EM_BOOL EmscriptenWindowImpl::FocusCallback(int eventType, const EmscriptenFocusEvent* focusEvent, void* userData)
{
    auto* self = static_cast<EmscriptenWindowImpl*>(userData);
    const bool hasFocus = (eventType == EMSCRIPTEN_EVENT_FOCUS);
    self->m_eventQueue.Push(self->OnFocusEvent(hasFocus));
    return EM_TRUE;
}

EM_BOOL EmscriptenWindowImpl::FullscreenChangeCallback(int eventType, const EmscriptenFullscreenChangeEvent* fullscreenEvent, void* userData)
{
    auto* self = static_cast<EmscriptenWindowImpl*>(userData);
    const bool fullScreen{ fullscreenEvent->isFullscreen != EM_FALSE };
    if (fullScreen != self->m_info.fullScreen) {
        self->m_eventQueue.Push(self->OnFullScreenEvent(fullScreen));
    }
    const auto previous{ self->m_info.size };
    self->FitSurfaceToCanvas(); // the observer refines it once the new layout lands
    self->m_eventQueue.Push(self->OnFocusEvent(true));
    if (self->m_info.size.width != previous.width || self->m_info.size.height != previous.height) {
        self->m_eventQueue.Push(self->OnResizeEvent(self->m_info.size.width, self->m_info.size.height));
    }
    return EM_TRUE;
}

EM_BOOL EmscriptenWindowImpl::TouchCallback(int eventType, const EmscriptenTouchEvent* touchEvent, void* userData)
{
    auto* self = static_cast<EmscriptenWindowImpl*>(userData);

    const float w = static_cast<float>(self->m_info.size.width);
    const float h = static_cast<float>(self->m_info.size.height);
    const InputMapping mapping{ self->GetInputMapping() };

    switch (eventType) {
    case EMSCRIPTEN_EVENT_TOUCHSTART:
        for (int i = 0; i < touchEvent->numTouches; ++i) {
            const auto& touch = touchEvent->touches[i];
            if (touch.isChanged) {
                self->m_eventQueue.Push(self->m_MTouch.OnEvent(ActionType::DOWN, static_cast<float>((touch.targetX - mapping.offsetX) * mapping.scaleX), static_cast<float>((touch.targetY - mapping.offsetY) * mapping.scaleY), static_cast<uint32_t>(touch.identifier), w, h));
            }
        }
        break;
    case EMSCRIPTEN_EVENT_TOUCHMOVE:
        for (int i = 0; i < touchEvent->numTouches; ++i) {
            const auto& touch = touchEvent->touches[i];
            if (touch.isChanged) {
                self->m_eventQueue.Push(self->m_MTouch.OnEvent(ActionType::MOVE, static_cast<float>((touch.targetX - mapping.offsetX) * mapping.scaleX), static_cast<float>((touch.targetY - mapping.offsetY) * mapping.scaleY), static_cast<uint32_t>(touch.identifier), w, h));
            }
        }
        break;
    case EMSCRIPTEN_EVENT_TOUCHEND:
        for (int i = 0; i < touchEvent->numTouches; ++i) {
            const auto& touch = touchEvent->touches[i];
            if (touch.isChanged) {
                self->m_eventQueue.Push(self->m_MTouch.OnEvent(ActionType::UP, static_cast<float>((touch.targetX - mapping.offsetX) * mapping.scaleX), static_cast<float>((touch.targetY - mapping.offsetY) * mapping.scaleY), static_cast<uint32_t>(touch.identifier), w, h));
            }
        }
        break;
    case EMSCRIPTEN_EVENT_TOUCHCANCEL:
        self->m_MTouch.Reset();
        break;
    }
    return EM_TRUE;
}
} // namespace prev::window::impl::emscripten

#endif // __EMSCRIPTEN__
