#ifndef __OPEN_XR_CORE_H__
#define __OPEN_XR_CORE_H__

#ifdef ENABLE_OPENXR

#include "OpenXrDebugMessenger.h"

#include "../common/IOpenXrEventObserver.h"
#include "../common/OpenXrCommon.h"

#include "../../../common/pattern/Observer.h"

#include <memory>
#include <vector>

namespace prev::xr::open_xr::core {
class OpenXrCore final {
public:
    OpenXrCore();

    ~OpenXrCore();

public:
    bool RegisterOpenXrEventObserver(open_xr::common::IOpenXrEventObserver& o);

    bool UnregisterOpenXrEventObserver(open_xr::common::IOpenXrEventObserver& o);

    std::vector<std::string> GetVulkanInstanceExtensions() const;

    std::vector<std::string> GetVulkanDeviceExtensions() const;

    GfxAdapter GetAdapter(GfxInstance instance) const;

    bool CreateSession(const XrGraphicsBindingVulkanKHR& graphicsBinding, const XrViewConfigurationType viewConfiguration);

    void DestroySession();

    void RequestSessionExit();

    void PollEvents();

    bool IsSessionRunning() const;

    bool IsSessionFocused() const;

    bool IsExitRequested() const;

    XrSession GetSession() const;

    XrSpace GetReferenceSpace() const;

    XrInstance GetInstance() const;

    XrSystemId GetSystemId() const;

    bool IsHandTrackingSupported() const;

    bool IsPassthroughSupported() const;

private:
    void CreateInstance();

    void DestroyInstance();

    void ShowRuntimeInfo();

    void CreateSystemId();

    void DestroySystemId();

    void CreateReferenceSpace();

    void DestroyReferenceSpace();

private:
    XrInstance m_instance;
    XrSystemId m_systemId;

    XrSystemProperties m_systemProperties;
    XrSystemHandTrackingPropertiesEXT m_handTrackingSystemProperties;

    XrGraphicsBindingVulkanKHR m_graphicsBinding;
    XrViewConfigurationType m_viewConfiguration;

    XrSession m_session;
    XrSessionState m_sessionState;

    XrSpace m_localSpace;

    bool m_instanceLossPending;

    bool m_sessionExitRequested; // exit requested before the session began

    bool m_passthroughSupported{ false };

    prev::common::pattern::Observer<open_xr::common::IOpenXrEventObserver> m_eventObserver;

    std::unique_ptr<open_xr::core::OpenXrDebugMessenger> m_debugMessenger;
};
} // namespace prev::xr::open_xr::core

#endif

#endif