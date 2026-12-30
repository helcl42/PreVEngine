#ifndef __WINDOW_IMPL_COMMON_H__
#define __WINDOW_IMPL_COMMON_H__

#include <algorithm>
#include <array>
#include <cinttypes>
#include <string>
#include <vector>

#include "../../input/keyboard/KeyCodes.h"
#include "../WindowCommon.h"

namespace prev::window::impl {
struct Position {
    int32_t x{};

    int32_t y{};
};

inline bool operator==(const Position& a, const Position& b)
{
    return a.x == b.x && a.y == b.y;
}

inline bool operator!=(const Position& a, const Position& b)
{
    return !(a == b);
}

struct Size {
    uint32_t width{};

    uint32_t height{};
};

inline bool operator==(const Size& a, const Size& b)
{
    return a.width == b.width && a.height == b.height;
}

inline bool operator!=(const Size& a, const Size& b)
{
    return !(a == b);
}

struct WindowInfo {
    prev::window::WindowSystem windowSystem{};

    std::string title;

    Position position;

    Size size;

    bool fullScreen{};
};

enum class ActionType // keyboard / mouse / touchscreen actions
{
    UP = 0,
    DOWN = 1,
    MOVE = 2
};

enum class ButtonType {
    NONE = 0,
    LEFT = 1,
    MIDDLE = 2,
    RIGHT = 3
};

struct Event {
    enum class EventType // event type
    {
        NONE,
        MOUSE,
        MOUSE_SCROLL,
        KEY,
        TEXT,
        MOVE,
        RESIZE,
        FOCUS,
        FULLSCREEN,
        TOUCH,
        CLOSE,
        INIT,
        CHANGE,
        UNKNOWN
    };

    Event()
        : tag{ EventType::UNKNOWN }
        , body{}
    {
    }

    Event(EventType t)
        : tag{ t }
        , body{}
    {
    }

    EventType tag;

    union {
        struct // mouse move/click
        {
            ActionType action;
            int32_t x;
            int32_t y;
            ButtonType btn;
            uint32_t w;
            uint32_t h;
        } mouse;

        struct // mouse scroll
        {
            int32_t delta;
            int32_t x;
            int32_t y;
        } scroll;

        struct // Keyboard key state
        {
            ActionType action;
            prev::input::keyboard::KeyCode keyCode;
        } key;

        struct // Text entered
        {
            uint32_t unicode;
        } text;

        struct // Window move
        {
            int32_t x;
            int32_t y;
        } move;

        struct // Window resize
        {
            uint32_t width;
            uint32_t height;
        } resize;

        struct // Window gained/lost focus
        {
            bool hasFocus;
        } focus;

        struct // Window entered/left fullscreen
        {
            bool isFullScreen;
        } fullScreen;

        struct // multi-touch display
        {
            ActionType action;
            float x;
            float y;
            uint8_t id;
            float w;
            float h;
        } touch;

        struct
        {
        } init; // window is ready

        struct
        {
        } close; // Window is closing

        struct
        {

        } change;
    } body;

    void Clear()
    {
        tag = EventType::NONE;
    }
};

// Maps the platform's touch ids, which can be any number, to pointer ids from 0
class MultiTouch {
public:
    struct Pointer {
        uint64_t platformId{};
        bool active{};
        float x{};
        float y{};
    };

public:
    Event OnEvent(ActionType action, float x, float y, uint64_t platformId, float w, float h)
    {
        uint32_t id{ Find(platformId) };
        if (id == MAX_POINTER_COUNT && action == ActionType::DOWN) {
            id = FindFree();
        }
        if (id == MAX_POINTER_COUNT) {
            return {}; // too many fingers, or one that is not down
        }

        m_pointers[id] = { platformId, action != ActionType::UP, x, y };

        Event e{ Event::EventType::TOUCH };
        e.body.touch = { action, x, y, static_cast<uint8_t>(id), w, h };
        return e;
    }

    std::vector<Event> ReleaseAll(float w, float h)
    {
        std::vector<Event> events;
        for (const Pointer& pointer : m_pointers) {
            if (pointer.active) {
                events.push_back(OnEvent(ActionType::UP, pointer.x, pointer.y, pointer.platformId, w, h));
            }
        }
        return events;
    }

    Pointer GetPointer(uint64_t platformId) const
    {
        const uint32_t id{ Find(platformId) };
        return id < MAX_POINTER_COUNT ? m_pointers[id] : Pointer{};
    }

private:
    uint32_t Find(uint64_t platformId) const
    {
        const auto pointer{ std::find_if(m_pointers.begin(), m_pointers.end(), [platformId](const Pointer& p) { return p.active && p.platformId == platformId; }) };
        return static_cast<uint32_t>(pointer - m_pointers.begin());
    }

    uint32_t FindFree() const
    {
        const auto pointer{ std::find_if(m_pointers.begin(), m_pointers.end(), [](const Pointer& p) { return !p.active; }) };
        return static_cast<uint32_t>(pointer - m_pointers.begin());
    }

private:
    static const inline uint32_t MAX_POINTER_COUNT{ 10 }; // Max 10 fingers

private:
    std::array<Pointer, MAX_POINTER_COUNT> m_pointers{};
};

} // namespace prev::window::impl

#endif
