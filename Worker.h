#pragma once
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>
#include "SecureString.h"
#include "VeraCrypt.h"
#include "VaultRegistry.h"

class Worker {
public:
    Worker(VeraCrypt& vault, VaultRegistry& registry)
        : vault_(vault), registry_(registry), thread_([this] { loop(); }) {}

    ~Worker() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            stopping_ = true;
        }
        ready_.notify_one();
        thread_.join();
    }

    void mount(size_t index) { post({Kind::Mount, index, {}}); }
    void dismount(size_t index) { post({Kind::Dismount, index, {}}); }
    void dismountAll() { post({Kind::DismountAll, 0, {}}); }
    void unlock(const SecureString& masterPassword) { post({Kind::Unlock, 0, masterPassword}); }

private:
    enum class Kind { Mount, Dismount, DismountAll, Unlock };

    struct Job {
        Kind kind;
        size_t index;
        SecureString password;
    };

    void post(const Job& job) {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            jobs_.push_back(job);
        }
        ready_.notify_one();
    }

    void loop() {
        for (;;) {
            std::unique_lock<std::mutex> lock(mutex_);
            ready_.wait(lock, [this] { return stopping_ || !jobs_.empty(); });
            if (jobs_.empty()) return;
            Job job = jobs_.front();
            jobs_.pop_front();
            lock.unlock();
            run(job);
        }
    }

    void run(const Job& job) {
        switch (job.kind) {
        case Kind::Mount: {
            wchar_t drive;
            std::wstring volume;
            SecureString password;
            if (!registry_.tryGetMountInfo(job.index, drive, volume, password) ||
                !vault_.mount(drive, volume, password)) {
                MessageBeep(MB_ICONWARNING);
            }
            return;
        }
        case Kind::Dismount: {
            wchar_t drive;
            std::wstring volume;
            if (!registry_.tryGetPath(job.index, drive, volume) || !vault_.dismount(drive)) {
                MessageBeep(MB_ICONWARNING);
            }
            return;
        }
        case Kind::DismountAll: {
            for (size_t i = 0; i < registry_.count(); ++i) {
                wchar_t drive;
                std::wstring volume;
                if (registry_.tryGetPath(i, drive, volume) && vault_.mounted(drive)) vault_.dismount(drive);
            }
            return;
        }
        case Kind::Unlock: {
            if (!registry_.unlock(job.password)) MessageBeep(MB_ICONWARNING);
            return;
        }
        }
    }

    VeraCrypt& vault_;
    VaultRegistry& registry_;
    std::mutex mutex_;
    std::condition_variable ready_;
    std::deque<Job> jobs_;
    bool stopping_ = false;
    std::thread thread_;
};
