#pragma once
#include <windows.h>
#include <cwctype>
#include <string>
#include "SecureString.h"

class VeraCrypt {
public:
    explicit VeraCrypt(std::wstring executablePath) : path_(std::move(executablePath)) {}

    bool mounted(wchar_t driveLetter) const {
        return (GetLogicalDrives() & (1u << (towupper(driveLetter) - L'A'))) != 0;
    }

    bool mount(wchar_t driveLetter, const std::wstring& volumePath, const SecureString& password) const {
        if (mounted(driveLetter)) return false;
        std::wstring command;
        command.reserve(4096);
        command += quoted(path_);
        command += L" /volume " + quoted(volumePath);
        command += L" /letter ";
        command += driveLetter;
        command += L" /cache n /quit /silent /password ";
        appendPassword(command, password);
        const bool ran = run(command);
        SecureZeroMemory(&command[0], command.size() * sizeof(wchar_t));
        return ran && mounted(driveLetter);
    }

    bool dismount(wchar_t driveLetter) const {
        if (!mounted(driveLetter)) return true;
        std::wstring command = quoted(path_);
        command += L" /dismount /force";
        command += driveLetter;
        command += L" /wipecache /quit /silent";
        return run(command) && !mounted(driveLetter);
    }

private:
    static std::wstring quoted(const std::wstring& value) { return L"\"" + value + L"\""; }

    static void appendPassword(std::wstring& out, const SecureString& password) {
        out += L'"';
        size_t slashes = 0;
        for (size_t i = 0; i < password.size(); ++i) {
            const wchar_t c = password[i];
            if (c == L'\\') {
                ++slashes;
            } else {
                if (c == L'"') out.append(slashes + 1, L'\\');
                slashes = 0;
            }
            out += c;
        }
        out.append(slashes, L'\\');
        out += L'"';
    }

    bool run(std::wstring& command) const {
        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        PROCESS_INFORMATION process{};
        if (!CreateProcessW(path_.c_str(), &command[0], nullptr, nullptr, FALSE,
                            CREATE_NO_WINDOW, nullptr, nullptr, &startup, &process)) {
            return false;
        }
        DWORD code = 1;
        if (WaitForSingleObject(process.hProcess, 120000) == WAIT_OBJECT_0) {
            GetExitCodeProcess(process.hProcess, &code);
        }
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
        return code == 0;
    }

    std::wstring path_;
};
