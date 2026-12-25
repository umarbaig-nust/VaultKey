#pragma once
#include <windows.h>
#include <string>

struct Config {
    std::wstring veraCryptPath;
    DWORD idleMinutes = 15;
    bool benchmarkEnabled = false;

    static Config load(const std::wstring& iniPath) {
        auto read = [&iniPath](const wchar_t* key, const wchar_t* fallback) {
            wchar_t value[1024]{};
            GetPrivateProfileStringW(L"vault", key, fallback, value, 1024, iniPath.c_str());
            return std::wstring(value);
        };

        Config config;
        config.veraCryptPath = read(L"veracrypt", L"C:\\Program Files\\VeraCrypt\\VeraCrypt.exe");
        config.idleMinutes = GetPrivateProfileIntW(L"vault", L"idle_minutes", 15, iniPath.c_str());
        config.benchmarkEnabled = GetPrivateProfileIntW(L"vault", L"benchmark", 0, iniPath.c_str()) != 0;
        return config;
    }

    bool valid() const {
        return GetFileAttributesW(veraCryptPath.c_str()) != INVALID_FILE_ATTRIBUTES;
    }
};
