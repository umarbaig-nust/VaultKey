#pragma once
#include <windows.h>
#include "KeyClassifier.h"
#include "StateMachine.h"

class RawHotkeyWatcher {
public:
    RawHotkeyWatcher(HWND window, StateMachine& machine) : window_(window), machine_(machine) {}

    bool start() const {
        RAWINPUTDEVICE device{};
        device.usUsagePage = 0x01;
        device.usUsage = 0x06;
        device.dwFlags = RIDEV_INPUTSINK;
        device.hwndTarget = window_;
        return RegisterRawInputDevices(&device, 1, sizeof(device)) != FALSE;
    }

    void onRawInput(LPARAM handle) {
        UINT size = 0;
        GetRawInputData(reinterpret_cast<HRAWINPUT>(handle), RID_INPUT, nullptr, &size, sizeof(RAWINPUTHEADER));
        if (size == 0 || size > sizeof(buffer_)) return;
        if (GetRawInputData(reinterpret_cast<HRAWINPUT>(handle), RID_INPUT, buffer_, &size, sizeof(RAWINPUTHEADER)) != size) {
            return;
        }
        const auto& raw = *reinterpret_cast<const RAWINPUT*>(buffer_);
        if (raw.header.dwType != RIM_TYPEKEYBOARD) return;
        if (raw.data.keyboard.Flags & RI_KEY_BREAK) return;
        if (!machine_.idle()) return;

        const DWORD vk = raw.data.keyboard.VKey;
        if (vk > 255 || KeyClassifier::isModifier(vk)) return;

        const bool leftCtrlAlt = KeyClassifier::down(VK_LCONTROL) && KeyClassifier::down(VK_LMENU);
        if (!leftCtrlAlt) return;

        Key key{};
        key.code = vk;
        key.leftCtrlAlt = true;
        key.shift = KeyClassifier::down(VK_SHIFT);
        key.command = false;
        key.character = 0;
        machine_.onKeyDown(key);
    }

private:
    HWND window_;
    StateMachine& machine_;
    BYTE buffer_[256]{};
};
