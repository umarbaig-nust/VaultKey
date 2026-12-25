#pragma once
#include <windows.h>
#include <cwctype>
#include <mutex>
#include <string>
#include <vector>
#include "Base64.h"
#include "CryptoProvider.h"
#include "SecureBytes.h"
#include "VaultEntry.h"

class VaultRegistry {
public:
    VaultRegistry() = default;
    VaultRegistry(const VaultRegistry&) = delete;
    VaultRegistry& operator=(const VaultRegistry&) = delete;

    static constexpr int MaxVaults = 9;

    void loadFrom(const std::wstring& iniPath) {
        entries_.clear();
        masterSalt_.clear();

        Base64::decode(readString(iniPath, L"master", L"salt", L""), masterSalt_);
        iterations_ = GetPrivateProfileIntW(L"master", L"iterations", 200000, iniPath.c_str());

        for (int index = 1; index <= MaxVaults; ++index) {
            const std::wstring section = L"vault:" + std::to_wstring(index);
            const std::wstring drive = readString(iniPath, section, L"drive", L"");
            if (drive.empty()) break;

            VaultEntry entry;
            entry.driveLetter = static_cast<wchar_t>(towupper(drive[0]));
            entry.volumePath = readString(iniPath, section, L"volume", L"");
            Base64::decode(readString(iniPath, section, L"iv", L""), entry.iv);
            Base64::decode(readString(iniPath, section, L"cipher", L""), entry.cipher);
            Base64::decode(readString(iniPath, section, L"tag", L""), entry.tag);
            entries_.push_back(std::move(entry));
        }
    }

    bool unlock(const SecureString& masterPassword) {
        SecureBytes utf8;
        toUtf8(masterPassword, utf8);
        SecureBytes key;
        const bool derived = !masterSalt_.empty() && CryptoProvider::deriveKey(utf8, masterSalt_, iterations_, key);
        utf8.clear();
        if (!derived) return false;

        std::lock_guard<std::mutex> lock(mutex_);
        size_t succeeded = 0;
        for (auto& entry : entries_) {
            std::vector<unsigned char> plain;
            if (CryptoProvider::decrypt(key, entry.iv, entry.cipher, entry.tag, plain)) {
                fromUtf8(plain, entry.password);
                if (!plain.empty()) SecureZeroMemory(plain.data(), plain.size());
                entry.unlocked = true;
                ++succeeded;
            }
        }
        key.clear();
        return succeeded > 0;
    }

    void lockAll() {
        std::lock_guard<std::mutex> lock(mutex_);
        for (auto& entry : entries_) {
            entry.password.clear();
            entry.unlocked = false;
        }
    }

    size_t count() const { return entries_.size(); }

    bool tryGetPath(size_t index, wchar_t& drive, std::wstring& volume) const {
        if (index >= entries_.size()) return false;
        drive = entries_[index].driveLetter;
        volume = entries_[index].volumePath;
        return true;
    }

    bool tryGetMountInfo(size_t index, wchar_t& drive, std::wstring& volume, SecureString& password) const {
        std::lock_guard<std::mutex> lock(mutex_);
        if (index >= entries_.size() || !entries_[index].unlocked) return false;
        drive = entries_[index].driveLetter;
        volume = entries_[index].volumePath;
        password = entries_[index].password;
        return true;
    }

private:
    static std::wstring readString(const std::wstring& ini, const std::wstring& section,
                                   const std::wstring& key, const std::wstring& fallback) {
        wchar_t value[2048]{};
        GetPrivateProfileStringW(section.c_str(), key.c_str(), fallback.c_str(), value, 2048, ini.c_str());
        return std::wstring(value);
    }

    static void toUtf8(const SecureString& text, SecureBytes& out) {
        wchar_t wide[SecureString::Capacity + 1]{};
        for (size_t i = 0; i < text.size(); ++i) wide[i] = text[i];
        const int needed = WideCharToMultiByte(CP_UTF8, 0, wide, static_cast<int>(text.size()),
                                               nullptr, 0, nullptr, nullptr);
        out.resize(needed > 0 ? static_cast<size_t>(needed) : 0);
        if (needed > 0) {
            WideCharToMultiByte(CP_UTF8, 0, wide, static_cast<int>(text.size()),
                                reinterpret_cast<char*>(out.data()), needed, nullptr, nullptr);
        }
        SecureZeroMemory(wide, sizeof(wide));
    }

    static void fromUtf8(const std::vector<unsigned char>& bytes, SecureString& out) {
        out.clear();
        if (bytes.empty()) return;
        const int needed = MultiByteToWideChar(CP_UTF8, 0, reinterpret_cast<const char*>(bytes.data()),
                                               static_cast<int>(bytes.size()), nullptr, 0);
        if (needed <= 0) return;
        std::vector<wchar_t> wide(static_cast<size_t>(needed));
        MultiByteToWideChar(CP_UTF8, 0, reinterpret_cast<const char*>(bytes.data()),
                            static_cast<int>(bytes.size()), wide.data(), needed);
        for (int i = 0; i < needed; ++i) out.push(wide[static_cast<size_t>(i)]);
        SecureZeroMemory(wide.data(), wide.size() * sizeof(wchar_t));
    }

    std::vector<unsigned char> masterSalt_;
    ULONG iterations_ = 200000;
    std::vector<VaultEntry> entries_;
    mutable std::mutex mutex_;
};
