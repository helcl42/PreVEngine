#include "AndroidWindowImpl.h"

#ifdef GFX_HAS_ANDROID

#include "../../../common/Logger.h"
#include "../../../event/EventChannel.h"
#include "../../../input/gamepad/impl/android/AndroidGamepadEvents.h"

#include <thread>

namespace prev::window::impl::android {
namespace {
    // Gamepad events stay off the keyboard/touch path, or B would turn into Android's Back.
    void PostGamepadEvent(const AInputEvent* aEvent)
    {
        const int32_t deviceId{ AInputEvent_getDeviceId(aEvent) };
        if (AInputEvent_getType(aEvent) == AINPUT_EVENT_TYPE_KEY) {
            const int32_t action{ AKeyEvent_getAction(aEvent) };
            if (action == AKEY_EVENT_ACTION_DOWN || action == AKEY_EVENT_ACTION_UP) {
                prev::event::EventChannel::Post(prev::input::gamepad::impl::android::AndroidGamepadKeyEvent{ deviceId, AKeyEvent_getKeyCode(aEvent), action == AKEY_EVENT_ACTION_DOWN });
            }
        } else if (AInputEvent_getType(aEvent) == AINPUT_EVENT_TYPE_MOTION) {
            prev::input::gamepad::impl::android::AndroidGamepadMotionEvent motionEvent{ deviceId, {} };
            for (size_t i = 0; i < prev::input::gamepad::impl::android::MOTION_AXIS_COUNT; ++i) {
                motionEvent.values[i] = AMotionEvent_getAxisValue(aEvent, prev::input::gamepad::impl::android::MOTION_AXIS_IDS[i], 0);
            }
            prev::event::EventChannel::Post(motionEvent);
        }
    }

    // Convert native Android key-code to cross-platform USB HID code.
    const uint8_t ANDROID_TO_HID[256] = {
        0, 227, 231, 0, 41, 0, 0, 39, 30, 31, 32, 33, 34, 35, 36, 37,
        38, 0, 0, 82, 81, 80, 79, 0, 0, 0, 0, 0, 0, 4, 5, 6,
        7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22,
        23, 24, 25, 26, 27, 28, 29, 54, 55, 226, 230, 225, 229, 43, 44, 0,
        0, 0, 40, 42, 53, 45, 46, 47, 48, 49, 51, 52, 56, 0, 0, 0,
        0, 0, 118, 0, 0, 0, 0, 0, 0, 0, 0, 0, 75, 78, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 41,
        0, 0, 0, 57, 71, 0, 0, 0, 0, 72, 74, 77, 73, 0, 0, 0,
        24, 25, 0, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 83,
        98, 89, 90, 91, 92, 93, 94, 95, 96, 97, 84, 85, 86, 87, 99, 0,
        88, 103, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
    };
} // namespace

AndroidWindowImpl::AndroidWindowImpl(const WindowInfo& windowInfo)
    : WindowImpl()
{
    m_info.size = {};
    m_eventQueue.Push(OnFullScreenEvent(true)); // always

    m_app = android_native_get_app_instance();

    //---Wait for window to be created AND gain focus---
    while (!m_hasFocus) {
        int events = 0;
        android_poll_source* source;
        int id = ALooper_pollOnce(10, NULL, &events, (void**)&source);
        if (id == LOOPER_ID_MAIN) {
            int8_t cmd = android_app_read_cmd(m_app);

            android_app_pre_exec_cmd(m_app, cmd);

            if (m_app->onAppCmd != NULL) {
                m_app->onAppCmd(m_app, cmd);
            }

            switch (cmd) {
            case APP_CMD_INIT_WINDOW:
                m_eventQueue.Push(OnInitEvent());
                m_eventQueue.Push(OnResizeEvent(static_cast<uint32_t>(ANativeWindow_getWidth(m_app->window)), static_cast<uint32_t>(ANativeWindow_getHeight(m_app->window)))); // post window-resize event
                break;
            case APP_CMD_GAINED_FOCUS:
                m_eventQueue.Push(OnFocusEvent(true)); // post focus-event
                break;
            default:
                break;
            }

            android_app_post_exec_cmd(m_app, cmd);
        }
    }
}

AndroidWindowImpl::~AndroidWindowImpl()
{
}

bool AndroidWindowImpl::PollEvent(bool waitForEvent, Event& outEvent)
{
    if (m_app->window != NULL) {
        m_info.size = { static_cast<uint32_t>(ANativeWindow_getWidth(m_app->window)), static_cast<uint32_t>(ANativeWindow_getHeight(m_app->window)) };
    }

    if (!m_eventQueue.IsEmpty()) {
        outEvent = m_eventQueue.Pop(); // Pop message from message queue buffer
        return true;
    }

    int events{};
    android_poll_source* source{};
    // Blocking / non-blocking; no window (backgrounded) = park in 100ms slices (cmds still wake it).
    int timeoutMillis = waitForEvent ? -1 : (m_app->window ? 0 : 100);
    int id;
    do {
        id = ALooper_pollOnce(timeoutMillis, NULL, &events, (void**)&source);
    } while (id == ALOOPER_POLL_CALLBACK);

    if (id == LOOPER_ID_MAIN) {
        int8_t cmd = android_app_read_cmd(m_app);

        android_app_pre_exec_cmd(m_app, cmd);

        if (m_app->onAppCmd != NULL) {
            m_app->onAppCmd(m_app, cmd);
        }

        switch (cmd) {
        case APP_CMD_GAINED_FOCUS:
            m_eventQueue.Push(OnFocusEvent(true));
            break;
        case APP_CMD_LOST_FOCUS:
            m_eventQueue.Push(OnFocusEvent(false));
            break;
        case APP_CMD_INIT_WINDOW:
            if (m_app->window != NULL) {
                m_eventQueue.Push(OnChangeEvent());
                m_eventQueue.Push(OnResizeEvent(static_cast<uint32_t>(ANativeWindow_getWidth(m_app->window)), static_cast<uint32_t>(ANativeWindow_getHeight(m_app->window))));
            }
            break;
        case APP_CMD_CONFIG_CHANGED:
            if (m_app->window != NULL) {
                m_eventQueue.Push(OnChangeEvent());
            }
            break;
        case APP_CMD_WINDOW_RESIZED:
            if (m_app->window != NULL) {
                m_eventQueue.Push(OnResizeEvent(static_cast<uint32_t>(ANativeWindow_getWidth(m_app->window)), static_cast<uint32_t>(ANativeWindow_getHeight(m_app->window))));
            }
            break;
        case APP_CMD_TERM_WINDOW:
            // Background, not a close: INIT_WINDOW (CHANGE) rebuilds on return. Synchronous observer:
            // the teardown must run while the Surface is alive (Mali device-losts otherwise) - the java
            // thread blocks in set_window(NULL) until this cmd is acked below.
            if (m_surfaceObserver) {
                m_surfaceObserver->OnSurfaceLost();
            }
            break;
        default:
            break;
        }

        android_app_post_exec_cmd(m_app, cmd);

    } else if (id == LOOPER_ID_INPUT) {
        AInputEvent* aEvent = NULL;
        while (AInputQueue_getEvent(m_app->inputQueue, &aEvent) >= 0) {
            // LOGV("New input event: type=%d\n", AInputEvent_getType(event));
            if (AInputQueue_preDispatchEvent(m_app->inputQueue, aEvent)) {
                continue;
            }

            int32_t handled = 0;
            if (m_app->onInputEvent != NULL) {
                handled = m_app->onInputEvent(m_app, aEvent);
            }

            if (prev::input::gamepad::impl::android::IsGamepadSource(AInputEvent_getSource(aEvent))) {
                PostGamepadEvent(aEvent);
                AInputQueue_finishEvent(m_app->inputQueue, aEvent, 1);
                continue;
            }

            int32_t type = AInputEvent_getType(aEvent);
            if (type == AINPUT_EVENT_TYPE_KEY) { // KEYBOARD
                int32_t aAction = AKeyEvent_getAction(aEvent);
                int32_t keyCode = AKeyEvent_getKeyCode(aEvent);
                uint8_t hidCode = ANDROID_TO_HID[keyCode];
                if (hidCode == static_cast<uint8_t>(prev::input::keyboard::KeyCode::KEY_Escape)) {
                    handled = 1; // unhandled, Back closes the activity
                }

                switch (aAction) {
                case AKEY_EVENT_ACTION_DOWN: {
                    int metaState = AKeyEvent_getMetaState(aEvent);
                    int unicode = android_native_get_unicode_char(AKEY_EVENT_ACTION_DOWN, keyCode, metaState);
                    m_eventQueue.Push(OnKeyEvent(ActionType::DOWN, hidCode)); // key pressed event
                    if (unicode) {
                        m_eventQueue.Push(OnTextEvent(static_cast<uint32_t>(unicode))); // text typed event
                    }
                    break;
                }
                case AKEY_EVENT_ACTION_UP: {
                    m_eventQueue.Push(OnKeyEvent(ActionType::UP, hidCode));
                    break;
                }
                default:
                    break;
                }
            } else if (type == AINPUT_EVENT_TYPE_MOTION) { // TOUCH-SCREEN
                int32_t aAction = AMotionEvent_getAction(aEvent);
                int action = (aAction & 255); // get action-code from bottom 8 bits

                if (action == AMOTION_EVENT_ACTION_MOVE) {
                    for (size_t i = 0; i < AMotionEvent_getPointerCount(aEvent); ++i) {
                        uint8_t fingerId = (uint8_t)AMotionEvent_getPointerId(aEvent, i);
                        float x = AMotionEvent_getX(aEvent, i);
                        float y = AMotionEvent_getY(aEvent, i);
                        m_eventQueue.Push(m_MTouch.OnEvent(ActionType::MOVE, x, y, fingerId, (float)m_info.size.width, (float)m_info.size.height));
                    }
                } else {
                    size_t inx = (size_t)(aAction >> 8); // get index from top 24 bits
                    uint8_t fingerId = (uint8_t)AMotionEvent_getPointerId(aEvent, inx);
                    float x = AMotionEvent_getX(aEvent, inx);
                    float y = AMotionEvent_getY(aEvent, inx);

                    switch (action) {
                    case AMOTION_EVENT_ACTION_POINTER_DOWN:
                    case AMOTION_EVENT_ACTION_DOWN:
                        m_eventQueue.Push(m_MTouch.OnEvent(ActionType::DOWN, x, y, fingerId, (float)m_info.size.width, (float)m_info.size.height));
                        break;
                    case AMOTION_EVENT_ACTION_POINTER_UP:
                    case AMOTION_EVENT_ACTION_UP:
                        m_eventQueue.Push(m_MTouch.OnEvent(ActionType::UP, x, y, fingerId, (float)m_info.size.width, (float)m_info.size.height));
                        break;
                    case AMOTION_EVENT_ACTION_CANCEL:
                        for (const Event& release : m_MTouch.ReleaseAll((float)m_info.size.width, (float)m_info.size.height)) {
                            m_eventQueue.Push(release);
                        }
                        break;
                    default:
                        break;
                    }
                }
                //-------------------------Emulate mouse from touch events--------------------------
                // if(event.tag==Event::TOUCH && event.touch.id==0){  //if one-finger touch
                //     m_eventQueue.push(OnMouseEvent(event.touch.action, event.touch.x, event.touch.y, 1));
                // }
                //----------------------------------------------------------------------------------
                handled = 0;
            }

            AInputQueue_finishEvent(m_app->inputQueue, aEvent, handled); // NDK contract: finish EVERY event, handled or not (else ANR)
        }

    } else if (id == LOOPER_ID_USER) {
        // handle events from other event queues (sensors, ...)
    }

    if (m_app->destroyRequested) {
        // Activity destruction: CLOSE exits the loop so android_main returns - android_app_free BLOCKS
        // on that (skipping it = "Activity destroy timeout" + a headless zombie process).
        m_eventQueue.Push(OnCloseEvent());
    }

    if (!m_eventQueue.IsEmpty()) {
        outEvent = m_eventQueue.Pop();
        return true;
    }
    return false;
}

void AndroidWindowImpl::Close()
{
    // Request finish; destroyRequested -> CLOSE (PollEvent) ends the loop. NOT WindowImpl::Close():
    // an immediate CLOSE exits before Android finishes the activity -> dead-input window, ANR.
    ANativeActivity_finish(m_app->activity);
}

//--Show / Hide keyboard--
void AndroidWindowImpl::SetTextInput(bool enabled)
{
    m_hasTextInput = enabled;
    android_native_show_keyboard(enabled);
    LOGI("%s keyboard", enabled ? "Show" : "Hide");
}

void AndroidWindowImpl::SetTitle(const std::string& title)
{
}

void AndroidWindowImpl::SetPosition(int32_t x, int32_t y)
{
}

void AndroidWindowImpl::SetSize(uint32_t w, uint32_t h)
{
}

void AndroidWindowImpl::SetFullScreen(bool fullScreen)
{
}

void AndroidWindowImpl::SetMouseCursorVisible(bool visible)
{
}

GfxPlatformWindowHandle AndroidWindowImpl::GetNativeWindowHandle() const
{
    return gfxPlatformWindowHandleFromAndroid(m_app->window);
}
} // namespace prev::window::impl::android

#endif