#include <windows.h>
#include "App.h"
#include "IniPath.h"

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    const HANDLE mutex = CreateMutexW(nullptr, TRUE, L"Local\\VaultKeySingleInstance");
    if (!mutex || GetLastError() == ERROR_ALREADY_EXISTS) return 0;

    const std::wstring iniPath = IniPath::resolve();
    const Config config = Config::load(iniPath);
    if (!config.valid()) {
        MessageBoxW(nullptr, L"Check vaultkey.ini: VeraCrypt path is missing.", L"VaultKey", MB_ICONERROR);
        return 1;
    }

    App app(config);
    const int result = app.run(instance);
    CloseHandle(mutex);
    return result;
}
