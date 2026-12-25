#pragma once
#include <windows.h>
#include <string>

class IniPath {
public:
    static std::wstring resolve() {
        wchar_t module[MAX_PATH]{};
        GetModuleFileNameW(nullptr, module, MAX_PATH);
        std::wstring path(module);
        return path.substr(0, path.find_last_of(L'\\') + 1) + L"vaultkey.ini";
    }
};
