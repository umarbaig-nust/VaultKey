#pragma once
#include <windows.h>
#include <cstdio>
#include <memory>
#include "BenchmarkCounter.h"
#include "RawInputCapture.h"

enum class BenchmarkPhase { Hook, Raw, Done };

class BenchmarkCoordinator {
public:
    static constexpr ULONGLONG PhaseDurationMs = 30000;

    BenchmarkCoordinator(bool enabled, HWND window)
        : enabled_(enabled), window_(window), phaseStart_(GetTickCount64()) {}

    ~BenchmarkCoordinator() {
        if (rawInput_) rawInput_->stop();
    }

    void onHookKeyDown() {
        if (enabled_ && phase_ == BenchmarkPhase::Hook) hookCount_.increment();
    }

    void onRawInput(LPARAM handle) {
        if (!rawInput_) return;
        rawInput_->onRawInput(handle, [this] {
            if (phase_ == BenchmarkPhase::Raw) rawCount_.increment();
        });
    }

    void onTick() {
        if (!enabled_ || phase_ == BenchmarkPhase::Done) return;
        const ULONGLONG elapsed = GetTickCount64() - phaseStart_;
        if (elapsed < PhaseDurationMs) return;

        if (phase_ == BenchmarkPhase::Hook) {
            report(L"WH_KEYBOARD_LL", hookCount_.value());
            rawInput_ = std::make_unique<RawInputCapture>(window_);
            rawInput_->start();
            phase_ = BenchmarkPhase::Raw;
            phaseStart_ = GetTickCount64();
        } else if (phase_ == BenchmarkPhase::Raw) {
            report(L"RawInput/RIDEV_INPUTSINK", rawCount_.value());
            rawInput_->stop();
            rawInput_.reset();
            phase_ = BenchmarkPhase::Done;
        }
    }

private:
    static void report(const wchar_t* api, unsigned long count) {
#ifdef _DEBUG
        wchar_t message[160];
        swprintf_s(message, L"[VaultKey][Benchmark] %s captured %lu key(s) in %llus\n",
                   api, count, PhaseDurationMs / 1000);
        OutputDebugStringW(message);
#endif
    }

    bool enabled_;
    HWND window_;
    ULONGLONG phaseStart_;
    BenchmarkPhase phase_ = BenchmarkPhase::Hook;
    BenchmarkCounter hookCount_;
    BenchmarkCounter rawCount_;
    std::unique_ptr<RawInputCapture> rawInput_;
};
