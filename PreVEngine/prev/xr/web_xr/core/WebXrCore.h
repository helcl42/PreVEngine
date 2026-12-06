#ifndef __WEB_XR_CORE_H__
#define __WEB_XR_CORE_H__

#ifdef ENABLE_WEBXR

#include "../../../core/Core.h"

#include <functional>

namespace prev::xr::web_xr::core {
// Session lifecycle + frame loop. Owns the shared JS state (Module.__prevWebXr); render/input only read it.
class WebXrCore final {
public:
    WebXrCore();

    ~WebXrCore() = default;

public:
    // The device sessions draw with
    void UpdateGraphicsBinding(GfxDevice device);

    // The page's Enter VR / AR buttons; each starts a session as CreateSession does
    void InstallEnterButtons();

    // Browsers start a session only shortly after a user gesture
    bool CreateSession(bool ar);

    void RequestSessionExit();

    void DestroySession();

    bool HasSession() const;

    bool IsSessionEnded() const;

    bool IsSessionRunning() const;

    bool IsSessionFocused() const;

    float GetCurrentDeltaTime() const;

    void RunFrameLoop(const std::function<bool()>& tick);

    // Invoked from the XR session's requestAnimationFrame.
    void DispatchFrame();

private:
    std::function<bool()> m_frameCallback{}; // engine tick; false => stop the loop

    void* m_nativeDevice{};
};
} // namespace prev::xr::web_xr::core

#endif

#endif
