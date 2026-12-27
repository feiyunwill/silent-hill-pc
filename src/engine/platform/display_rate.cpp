// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/platform/display_rate.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <string>

#include "engine/log/sh_log.h"
#include "engine/loop/frame_caps.h"
#include "engine/platform/host_state.h"

#ifdef __ANDROID__
#include <android/native_window.h>
#include <dlfcn.h>
#include <jni.h>
#endif

namespace sh::platform {

namespace {

#ifdef __ANDROID__
// A static String method(String) of the activity (android/.../SilentHillActivity.java): displayRates, the rates of the
// display's modes at its current size joined by commas, displayRate, the one it runs at, or preferDisplayRate.
std::string ask_activity(const char* name, const char* with = "") {
    auto* env = static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
    auto activity = static_cast<jobject>(SDL_GetAndroidActivity());
    if (env == nullptr || activity == nullptr) return {};
    std::string out;
    jclass type = env->GetObjectClass(activity);
    jmethodID method = env->GetStaticMethodID(type, name, "(Ljava/lang/String;)Ljava/lang/String;");
    if (method != nullptr) {
        jstring arg = env->NewStringUTF(with);
        auto result = static_cast<jstring>(env->CallStaticObjectMethod(type, method, arg));
        if (result != nullptr) {
            if (const char* text = env->GetStringUTFChars(result, nullptr)) {
                out = text;
                env->ReleaseStringUTFChars(result, text);
            }
            env->DeleteLocalRef(result);
        }
        env->DeleteLocalRef(arg);
    }
    if (env->ExceptionCheck()) env->ExceptionClear();
    env->DeleteLocalRef(type);
    env->DeleteLocalRef(activity);
    return out;
}

// ANativeWindow_setFrameRate is Android 11 (API 30); the game starts from Android 9, so it is looked up.
using SetFrameRate = int32_t (*)(ANativeWindow*, float, int8_t);

SetFrameRate set_frame_rate_fn() {
    static SetFrameRate fn = [] {
        void* lib = dlopen("libandroid.so", RTLD_NOW);
        return lib != nullptr ? reinterpret_cast<SetFrameRate>(dlsym(lib, "ANativeWindow_setFrameRate")) : nullptr;
    }();
    return fn;
}
#endif

}  // namespace

const std::vector<int>& display_rates() {
    static std::vector<int> rates;
    static bool asked = false;
#ifdef __ANDROID__
    if (!asked) {
        asked = true;
        const std::string text = ask_activity("displayRates");
        std::size_t at = 0;
        while (at < text.size()) {
            std::size_t end = text.find(',', at);
            if (end == std::string::npos) end = text.size();
            const int hz = static_cast<int>(std::lround(std::atof(text.substr(at, end - at).c_str())));
            if (hz > 0 && std::find(rates.begin(), rates.end(), hz) == rates.end()) rates.push_back(hz);
            at = end + 1;
        }
        std::sort(rates.begin(), rates.end());
        SH_LOG("[DISPLAY] refresh rates offered: %s", text.empty() ? "unknown" : text.c_str());
    }
#endif
    (void)asked;
    return rates;
}

int display_rate_now() {
    static int rate = 0;
    static Uint64 next = 0;
    if (const Uint64 now = SDL_GetTicks(); now >= next && g_window != nullptr) {
        next = now + 1000;
#ifdef __ANDROID__
        const int hz = static_cast<int>(std::lround(std::atof(ask_activity("displayRate").c_str())));
        if (hz != rate) SH_LOG("[DISPLAY] the display runs at %d Hz", hz);
        rate = hz;
#else
        const SDL_DisplayMode* mode = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(g_window));
        rate = mode != nullptr ? static_cast<int>(std::lround(mode->refresh_rate)) : 0;
#endif
    }
    return rate;
}

std::vector<int> phone_frame_caps() { return sh::loop::frame_caps_of(display_rates()); }

void request_frame_rate(int fps) {
#ifdef __ANDROID__
    static void* asked_window = nullptr;
    static int asked_fps = -1;
    static int wished = 0, wished_for = 0;
    if (g_window == nullptr) return;
    void* window =
        SDL_GetPointerProperty(SDL_GetWindowProperties(g_window), SDL_PROP_WINDOW_ANDROID_WINDOW_POINTER, nullptr);
    // A new rate counts once it stays: a door or a message lasts a frame or two, and a change of the mode can be seen.
    wished_for = fps == wished ? wished_for + 1 : 0;
    wished = fps;
    if (window == nullptr || (window == asked_window && (fps == asked_fps || wished_for < 20))) return;
    asked_window = window;
    asked_fps = fps;
    // Above 60 the window names the mode as well: some systems keep to 60 Hz whatever the surface asks for.
    ask_activity("preferDisplayRate", std::to_string(fps > 60 ? fps : 0).c_str());
    const SetFrameRate fn = set_frame_rate_fn();
    if (fn == nullptr) {
        SH_LOG("[DISPLAY] the system cannot be asked for a frame rate (before Android 11)");
        return;
    }
    // A fixed source: the display runs at the rate or at a multiple of it, so every frame shows equally long. Above 60
    // that leaves a display whose system keeps to 60 where it is; only the default kind may go beyond.
    const int8_t kind =
        fps > 60 ? ANATIVEWINDOW_FRAME_RATE_COMPATIBILITY_DEFAULT : ANATIVEWINDOW_FRAME_RATE_COMPATIBILITY_FIXED_SOURCE;
    const int32_t r = fn(static_cast<ANativeWindow*>(window), static_cast<float>(std::max(fps, 0)), kind);
    SH_LOG("[DISPLAY] asked the display for %d Hz (%s)", fps, r == 0 ? "ok" : "refused");
#else
    (void)fps;
#endif
}

}  // namespace sh::platform
