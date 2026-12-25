#pragma once
#include <windows.h>
#include <bitset>
#include "StateMachine.h"
#include "BenchmarkCoordinator.h"
#include "KeyClassifier.h"

class KeyboardHook {
public:
    explicit KeyboardHook(StateMachine& machine) : machine_(machine) {
        instance_ = this;
        hook_ = SetWindowsHookExW(WH_KEYBOARD_LL, &KeyboardHook::callback, GetModuleHandleW(nullptr), 0);
    }

    void attachBenchmark(BenchmarkCoordinator* benchmark) { benchmark_ = benchmark; }

    // Call once a RawHotkeyWatcher is confirmed registered: the hook then leaves
    // Idle-state hotkey detection to raw input and only swallows during Capture.
    // Leave false (the default) if raw registration failed, so the hook keeps
    // handling hotkeys itself as a fallback.
    void setHotkeysHandledExternally(bool enabled) { externalHotkeys_ = enabled; }

    ~KeyboardHook() {
        if (hook_) UnhookWindowsHookEx(hook_);
        instance_ = nullptr;
    }

    KeyboardHook(const KeyboardHook&) = delete;
    KeyboardHook& operator=(const KeyboardHook&) = delete;

    bool installed() const { return hook_ != nullptr; }

private:
    static LRESULT CALLBACK callback(int code, WPARAM message, LPARAM data) {
        if (code == HC_ACTION && instance_) {
            const auto& event = *reinterpret_cast<const KBDLLHOOKSTRUCT*>(data);
            if (instance_->handle(message, event)) return 1;
        }
        return CallNextHookEx(nullptr, code, message, data);
    }

    bool handle(WPARAM message, const KBDLLHOOKSTRUCT& event) {
        const DWORD vk = event.vkCode;
        if ((event.flags & LLKHF_INJECTED) || vk > 255 || KeyClassifier::isModifier(vk)) return false;

        if (message == WM_KEYUP || message == WM_SYSKEYUP) {
            const bool was = swallowed_.test(vk);
            swallowed_.reset(vk);
            return was;
        }

        if (benchmark_) benchmark_->onHookKeyDown();

        // Idle-state hotkeys (the V/D/Q leader combos) are now matched by the
        // RawHotkeyWatcher. The hook only takes over once Capture has begun,
        // where swallowing the typed password requires the low-level hook.
        if (externalHotkeys_ && machine_.idle()) return false;

        const bool altGr = KeyClassifier::down(VK_RMENU) && KeyClassifier::down(VK_LCONTROL);
        Key key{};
        key.code = vk;
        key.leftCtrlAlt = KeyClassifier::down(VK_LCONTROL) && KeyClassifier::down(VK_LMENU);
        key.shift = KeyClassifier::down(VK_SHIFT);
        key.command = KeyClassifier::down(VK_LWIN) || KeyClassifier::down(VK_RWIN) ||
                      (!altGr && (KeyClassifier::down(VK_CONTROL) || KeyClassifier::down(VK_MENU)));
        key.character = translate(event, altGr);

        const bool swallow = machine_.onKeyDown(key);
        if (swallow) swallowed_.set(vk);
        return swallow;
    }

    static wchar_t translate(const KBDLLHOOKSTRUCT& event, bool altGr) {
        BYTE state[256]{};
        GetKeyState(VK_SHIFT);
        if (KeyClassifier::down(VK_SHIFT)) state[VK_SHIFT] = 0x80;
        if (GetKeyState(VK_CAPITAL) & 1) state[VK_CAPITAL] = 0x01;
        if (altGr) state[VK_CONTROL] = state[VK_MENU] = 0x80;

        const HKL layout = GetKeyboardLayout(GetWindowThreadProcessId(GetForegroundWindow(), nullptr));
        wchar_t out[8]{};
        const int count = ToUnicodeEx(event.vkCode, event.scanCode, state, out, 8, 4, layout);
        const wchar_t result = count == 1 ? out[0] : L'\0';
        SecureZeroMemory(out, sizeof(out));
        return result;
    }

    static inline KeyboardHook* instance_ = nullptr;
    HHOOK hook_ = nullptr;
    StateMachine& machine_;
    std::bitset<256> swallowed_;
    BenchmarkCoordinator* benchmark_ = nullptr;
    bool externalHotkeys_ = false;
};
