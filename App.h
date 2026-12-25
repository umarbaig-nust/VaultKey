#pragma once
#include <windows.h>
#include <wtsapi32.h>
#include <memory>
#pragma comment(lib, "wtsapi32.lib")
#include "Config.h"
#include "IniPath.h"
#include "KeyboardHook.h"
#include "StateMachine.h"
#include "VeraCrypt.h"
#include "VaultRegistry.h"
#include "Worker.h"
#include "BenchmarkCoordinator.h"
#include "RawHotkeyWatcher.h"

class App {
public:
    explicit App(const Config& config)
        : config_(config), vault_(config_.veraCryptPath), worker_(vault_, registry_),
          machine_(worker_, registry_), hook_(machine_) {
        registry_.loadFrom(IniPath::resolve());
    }

    int run(HINSTANCE instance) {
        if (!hook_.installed() || !createWindow(instance)) return 1;
        benchmark_ = std::make_unique<BenchmarkCoordinator>(config_.benchmarkEnabled, window_);
        hook_.attachBenchmark(benchmark_.get());

        hotkeys_ = std::make_unique<RawHotkeyWatcher>(window_, machine_);
        hook_.setHotkeysHandledExternally(hotkeys_->start());
        WTSRegisterSessionNotification(window_, NOTIFY_FOR_THIS_SESSION);
        SetTimer(window_, 1, 1000, nullptr);
        MSG message{};
        while (GetMessageW(&message, nullptr, 0, 0) > 0) DispatchMessageW(&message);
        WTSUnRegisterSessionNotification(window_);
        DestroyWindow(window_);
        shutdown();
        return 0;
    }

private:
    bool createWindow(HINSTANCE instance) {
        WNDCLASSW type{};
        type.lpfnWndProc = &App::procedure;
        type.hInstance = instance;
        type.lpszClassName = L"VaultKeyWindow";
        RegisterClassW(&type);
        window_ = CreateWindowExW(0, type.lpszClassName, L"", WS_OVERLAPPED, 0, 0, 0, 0,
                                  nullptr, nullptr, instance, this);
        return window_ != nullptr;
    }

    static LRESULT CALLBACK procedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
        if (message == WM_NCCREATE) {
            const auto* create = reinterpret_cast<const CREATESTRUCTW*>(lParam);
            SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(create->lpCreateParams));
        }
        auto* app = reinterpret_cast<App*>(GetWindowLongPtrW(window, GWLP_USERDATA));
        if (app) app->handle(message, wParam, lParam);
        return DefWindowProcW(window, message, wParam, lParam);
    }

    void handle(UINT message, WPARAM wParam, LPARAM lParam) {
        const bool locked = message == WM_WTSSESSION_CHANGE && wParam == WTS_SESSION_LOCK;
        const bool suspending = message == WM_POWERBROADCAST && wParam == PBT_APMSUSPEND;
        if (locked || suspending) {
            machine_.reset();
            worker_.dismountAll();
            registry_.lockAll();
        } else if (message == WM_TIMER) {
            machine_.onTick();
            checkIdle();
            if (benchmark_) benchmark_->onTick();
        } else if (message == WM_INPUT) {
            if (hotkeys_) hotkeys_->onRawInput(lParam);
            if (benchmark_) benchmark_->onRawInput(lParam);
        }
    }

    void checkIdle() {
        LASTINPUTINFO input{sizeof(LASTINPUTINFO), 0};
        if (config_.idleMinutes == 0 || !GetLastInputInfo(&input)) return;
        const bool idle = GetTickCount() - input.dwTime >= config_.idleMinutes * 60000u;
        if (idle && !idleHandled_) {
            worker_.dismountAll();
            registry_.lockAll();
        }
        idleHandled_ = idle;
    }

    void shutdown() {
        for (size_t i = 0; i < registry_.count(); ++i) {
            wchar_t drive;
            std::wstring volume;
            if (registry_.tryGetPath(i, drive, volume) && vault_.mounted(drive)) vault_.dismount(drive);
        }
        registry_.lockAll();
    }

    Config config_;
    VeraCrypt vault_;
    VaultRegistry registry_;
    Worker worker_;
    StateMachine machine_;
    KeyboardHook hook_;
    HWND window_ = nullptr;
    bool idleHandled_ = false;
    std::unique_ptr<BenchmarkCoordinator> benchmark_;
    std::unique_ptr<RawHotkeyWatcher> hotkeys_;
};
