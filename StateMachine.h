#pragma once
#include <windows.h>
#include "SecureString.h"
#include "Worker.h"
#include "VaultRegistry.h"

struct Key {
    DWORD code;
    wchar_t character;
    bool leftCtrlAlt;
    bool shift;
    bool command;
};

// Hotkeys (left Ctrl + left Alt, pressed over any window):
//   U            begin typing the master password, Enter to unlock
//   1-9          mount the matching vault (requires unlock)
//   Shift+1-9    dismount the matching vault
//   D            dismount every mounted vault
//   L            wipe decrypted passwords from memory (re-lock)
//   Q            dismount everything, wipe secrets, quit
class StateMachine {
public:
    StateMachine(Worker& worker, VaultRegistry& registry) : worker_(worker), registry_(registry) {}

    bool onKeyDown(const Key& key) {
        if (key.leftCtrlAlt && !key.shift) {
            if (key.code == 'U') { reset(); state_ = State::CaptureMaster; touch(); return true; }
            if (key.code == 'D') { reset(); worker_.dismountAll(); return true; }
            if (key.code == 'L') { reset(); registry_.lockAll(); return true; }
            if (key.code == 'Q') { reset(); worker_.dismountAll(); registry_.lockAll(); PostQuitMessage(0); return true; }
            if (key.code >= '1' && key.code <= '9') {
                reset();
                worker_.mount(static_cast<size_t>(key.code - '1'));
                return true;
            }
        }
        if (key.leftCtrlAlt && key.shift && key.code >= '1' && key.code <= '9') {
            reset();
            worker_.dismount(static_cast<size_t>(key.code - '1'));
            return true;
        }

        if (state_ == State::Idle || key.command) return false;

        touch();
        switch (key.code) {
        case VK_RETURN:
            if (!buffer_.empty()) worker_.unlock(buffer_);
            reset();
            return true;
        case VK_ESCAPE:
            reset();
            return true;
        case VK_BACK:
            buffer_.pop();
            return true;
        }
        if (key.character >= L' ') buffer_.push(key.character);
        return true;
    }

    void onTick() {
        if (state_ == State::CaptureMaster && GetTickCount64() - lastKey_ > TimeoutMs) reset();
    }

    void reset() {
        buffer_.clear();
        state_ = State::Idle;
    }

    bool idle() const { return state_ == State::Idle; }

private:
    enum class State { Idle, CaptureMaster };
    static constexpr ULONGLONG TimeoutMs = 10000;

    void touch() { lastKey_ = GetTickCount64(); }

    Worker& worker_;
    VaultRegistry& registry_;
    SecureString buffer_;
    State state_ = State::Idle;
    ULONGLONG lastKey_ = 0;
};
