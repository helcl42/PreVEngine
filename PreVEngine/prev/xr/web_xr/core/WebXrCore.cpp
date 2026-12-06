#include "WebXrCore.h"

#ifdef ENABLE_WEBXR

#include <emscripten.h>

#include "../../../common/Logger.h"

// clang-format off
EM_JS(int, prev_webxr_is_supported, (), {
    return (navigator.xr && navigator.xr.isSessionSupported) ? 1 : 0;
});

// Starts an immersive session and announces its start and end to the page
EM_JS(int, prev_webxr_start_session, (void* self, void* devicePtr, int ar), {
    if (!navigator.xr || typeof XRGPUBinding === 'undefined') { // a session draws through WebGPU's XR binding
        return 0;
    }
    const mode = ar ? 'immersive-ar' : 'immersive-vr';
    (async function() {
        try {
            const session = await navigator.xr.requestSession(mode, { requiredFeatures: ['webgpu'], optionalFeatures: ['hand-tracking', 'local-floor'] });
            let refSpace;
            try { refSpace = await session.requestReferenceSpace('local-floor'); }
            catch (e) { refSpace = await session.requestReferenceSpace('local'); }

            const state = { session: session, refSpace: refSpace, frame: null, running: true, visibility: session.visibilityState,
                            binding: null, layer: null, blendMode: session.environmentBlendMode,
                            colorTexturePtr: 0, devicePtr: devicePtr, extentW: 0, extentH: 0, deltaTime: 0.0 };
            Module.__prevWebXr = state;
            session.addEventListener('end', function() {
                if (Module.__prevWebXr === state) { state.running = false; }
                window.dispatchEvent(new Event('prev-webxr-session-end'));
            });
            session.addEventListener('visibilitychange', function() {
                state.visibility = session.visibilityState;
            });

            const device = WebGPU.Internals.jsObjects[devicePtr];
            const fmt = navigator.gpu.getPreferredCanvasFormat();
            state.binding = new XRGPUBinding(session, device); // VERIFY: experimental API
            state.attachLayer = function() { // also when a headset that slept has left the layer without textures
                const textureUsage = GPUTextureUsage.RENDER_ATTACHMENT | GPUTextureUsage.COPY_DST; // a relay copies into them
                state.layer = state.binding.createProjectionLayer({ colorFormat: fmt, textureType: 'texture-array', textureUsage: textureUsage });
                session.updateRenderState({ layers: [state.layer] });
            };
            state.attachLayer();
            state.extentW = state.layer.textureWidth | 0;   // undefined -> 0
            state.extentH = state.layer.textureHeight | 0;
            window.dispatchEvent(new Event('prev-webxr-session-start'));

            // An engine frame that yields to the event loop (Asyncify: a remote call on a page that is not cross-origin
            // isolated) has given up its XR frame; another must not start inside it
            const engineWaits = function() {
                return typeof Asyncify !== 'undefined' && !!Asyncify.currData;
            };

            const onXrFrame = function(time, frame) {
                if (!state.running) { return; }
                session.requestAnimationFrame(onXrFrame); // first: a frame that throws must not end the loop
                if (state.visibility === 'hidden') { // visible-blurred (the browser's UI over the session) still shows frames
                    state.prevTime = undefined; // the first frame back: no delta across the hidden time
                    return;
                }
                if (engineWaits()) {
                    if (!state.warnedWaits) {
                        console.warn('WebXR: an engine frame outlasts its XR frame and shows nothing; serve the page cross-origin isolated');
                        state.warnedWaits = true;
                    }
                    return;
                }
                if (state.prevTime !== undefined) { state.deltaTime = (time - state.prevTime) / 1000.0; }
                state.prevTime = time;
                state.frame = frame;
                _prev_webxr_dispatch_frame(self);
            };
            session.requestAnimationFrame(onXrFrame);
        } catch (e) {
            console.error('WebXR: failed to start ' + mode + ' session:', e);
        }
    })();
    return 1;
});

// The page's Enter VR / AR buttons: shown where the browser supports the mode, hidden while a session runs. A click
// starts the session in JS, as a call into the engine could land while a frame waits (Asyncify).
EM_JS(void, prev_webxr_install_enter_buttons, (void* self, void* devicePtr), {
    const buttons = [];
    const showButtons = function() {
        if (Module.__prevWebXr && Module.__prevWebXr.running) { return; }
        buttons.forEach(function(b) { b.btn.style.display = b.supported ? 'inline-block' : 'none'; });
    };
    const hideButtons = function() {
        buttons.forEach(function(b) { b.btn.style.display = 'none'; });
    };
    window.addEventListener('prev-webxr-session-start', hideButtons);
    window.addEventListener('prev-webxr-session-end', showButtons); // enter again, in either mode

    const MODES = [
        { id: 'prev-enter-vr', label: 'Enter VR', ar: 0 },
        { id: 'prev-enter-ar', label: 'Enter AR', ar: 1 }
    ];
    // One corner bar holds them, so neither button carries any positioning of its own and an
    // unsupported mode (display:none) simply leaves the other with the corner.
    let bar = document.getElementById('prev-xr-buttons');
    if (!bar) {
        bar = document.createElement('div');
        bar.id = 'prev-xr-buttons';
        bar.style.cssText = 'position:fixed;right:12px;top:12px;z-index:9999;white-space:nowrap;';
        document.body.appendChild(bar);
    }
    const canRender = typeof XRGPUBinding !== 'undefined'; // a session draws through WebGPU's XR binding
    if (!canRender) {
        console.warn('WebXR: this browser has no XRGPUBinding, so Enter VR / Enter AR stay hidden');
    }
    MODES.forEach(function(m) {
        let btn = document.getElementById(m.id);
        if (!btn) {
            btn = document.createElement('button');
            btn.id = m.id;
            btn.textContent = m.label;
            btn.style.cssText = 'display:none;margin-left:6px;padding:8px 16px;font-size:15px;cursor:pointer;';
            bar.appendChild(btn);
        }
        const entry = { btn: btn, supported: false };
        buttons.push(entry);
        btn.onclick = function() { prev_webxr_start_session(self, devicePtr, m.ar); };
        if (canRender && navigator.xr && navigator.xr.isSessionSupported) {
            navigator.xr.isSessionSupported(m.ar ? 'immersive-ar' : 'immersive-vr').then(function(ok) { entry.supported = ok; showButtons(); });
        }
    });
});

EM_JS(void, prev_webxr_end_session, (), {
    const state = Module.__prevWebXr;
    if (state && state.running) {
        state.running = false;
        state.session.end();
    }
});

EM_JS(void, prev_webxr_release_session, (), {
    Module.__prevWebXr = null;
});

EM_JS(int, prev_webxr_has_session, (), {
    return Module.__prevWebXr ? 1 : 0;
});

EM_JS(int, prev_webxr_is_ended, (), {
    const state = Module.__prevWebXr;
    return (state && !state.running) ? 1 : 0;
});

EM_JS(int, prev_webxr_is_running, (), {
    const state = Module.__prevWebXr;
    return (state && state.running) ? 1 : 0;
});

EM_JS(int, prev_webxr_is_focused, (), {
    const state = Module.__prevWebXr;
    return (state && state.running && state.visibility === 'visible') ? 1 : 0;
});

EM_JS(double, prev_webxr_delta_time, (), {
    const state = Module.__prevWebXr;
    return state ? (state.deltaTime || 0.0) : 0.0;
});
// clang-format on

extern "C" EMSCRIPTEN_KEEPALIVE void prev_webxr_dispatch_frame(void* self)
{
    if (self) {
        static_cast<prev::xr::web_xr::core::WebXrCore*>(self)->DispatchFrame();
    }
}

namespace prev::xr::web_xr::core {
WebXrCore::WebXrCore()
{
    if (!prev_webxr_is_supported()) {
        LOGW("WebXr: navigator.xr unavailable - WebXR is not supported in this browser");
    }
}

void WebXrCore::UpdateGraphicsBinding(GfxDevice device)
{
    m_nativeDevice = nullptr;
    if (device) {
        gfxDeviceGetNativeHandle(device, &m_nativeDevice);
    }
}

void WebXrCore::InstallEnterButtons()
{
    prev_webxr_install_enter_buttons(this, m_nativeDevice);
    LOGI("WebXr: 'Enter VR' / 'Enter AR' buttons installed - click one to start the immersive session");
}

bool WebXrCore::CreateSession(bool ar)
{
    return prev_webxr_start_session(this, m_nativeDevice, ar ? 1 : 0) != 0;
}

void WebXrCore::RequestSessionExit()
{
    prev_webxr_end_session();
}

void WebXrCore::DestroySession()
{
    prev_webxr_end_session();
    prev_webxr_release_session();
}

bool WebXrCore::HasSession() const
{
    return prev_webxr_has_session() != 0;
}

bool WebXrCore::IsSessionEnded() const
{
    return prev_webxr_is_ended() != 0;
}

bool WebXrCore::IsSessionRunning() const
{
    return prev_webxr_is_running() != 0;
}

bool WebXrCore::IsSessionFocused() const
{
    return prev_webxr_is_focused() != 0;
}

float WebXrCore::GetCurrentDeltaTime() const
{
    return static_cast<float>(prev_webxr_delta_time());
}

void WebXrCore::RunFrameLoop(const std::function<bool()>& tick)
{
    // Arm only; the rAF loop starts from the 'Enter VR' click (immersive sessions need a user gesture).
    m_frameCallback = tick;
}

void WebXrCore::DispatchFrame()
{
    // Do NOT reassign m_frameCallback from in here - it is the callable currently executing.
    if (m_frameCallback && !m_frameCallback()) {
        prev_webxr_end_session(); // the app quit: out of the headset too
    }
}
} // namespace prev::xr::web_xr::core

#endif
