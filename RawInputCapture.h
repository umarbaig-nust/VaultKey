#pragma once
#include <windows.h>
#include <functional>

class RawInputCapture {
public:
    explicit RawInputCapture(HWND window) : window_(window) {}

    bool start() const { return registerDevice(RIDEV_INPUTSINK, window_); }
    void stop() const { registerDevice(RIDEV_REMOVE, nullptr); }

    void onRawInput(LPARAM handle, const std::function<void()>& onKeyDown) {
        UINT size = 0;
        GetRawInputData(reinterpret_cast<HRAWINPUT>(handle), RID_INPUT, nullptr, &size, sizeof(RAWINPUTHEADER));
        if (size == 0 || size > sizeof(buffer_)) return;
        if (GetRawInputData(reinterpret_cast<HRAWINPUT>(handle), RID_INPUT, buffer_, &size, sizeof(RAWINPUTHEADER)) != size) {
            return;
        }
        const auto& raw = *reinterpret_cast<const RAWINPUT*>(buffer_);
        if (raw.header.dwType != RIM_TYPEKEYBOARD) return;
        if (raw.data.keyboard.Flags & RI_KEY_BREAK) return;
        onKeyDown();
    }

private:
    static bool registerDevice(DWORD flags, HWND target) {
        RAWINPUTDEVICE device{};
        device.usUsagePage = 0x01;
        device.usUsage = 0x06;
        device.dwFlags = flags;
        device.hwndTarget = target;
        return RegisterRawInputDevices(&device, 1, sizeof(device)) != FALSE;
    }

    HWND window_;
    BYTE buffer_[256]{};
};
