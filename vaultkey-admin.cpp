#include <windows.h>
#include <bcrypt.h>
#include <iostream>
#include <string>
#include <vector>
#include "Base64.h"
#include "CryptoProvider.h"
#include "SecureBytes.h"
#include "IniPath.h"

namespace {

std::wstring readHidden(const wchar_t* prompt) {
    std::wcout << prompt;
    const HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode = 0;
    GetConsoleMode(input, &mode);
    SetConsoleMode(input, mode & ~ENABLE_ECHO_INPUT);
    std::wstring value;
    std::getline(std::wcin, value);
    SetConsoleMode(input, mode);
    std::wcout << L"\n";
    return value;
}

void toUtf8Bytes(const std::wstring& text, SecureBytes& out) {
    const int needed = WideCharToMultiByte(CP_UTF8, 0, text.c_str(), static_cast<int>(text.size()),
                                           nullptr, 0, nullptr, nullptr);
    out.resize(needed > 0 ? static_cast<size_t>(needed) : 0);
    if (needed > 0) {
        WideCharToMultiByte(CP_UTF8, 0, text.c_str(), static_cast<int>(text.size()),
                            reinterpret_cast<char*>(out.data()), needed, nullptr, nullptr);
    }
}

std::wstring toWide(const std::string& text) { return std::wstring(text.begin(), text.end()); }

std::vector<unsigned char> loadOrCreateMasterSalt(const std::wstring& iniPath) {
    wchar_t existing[1024]{};
    GetPrivateProfileStringW(L"master", L"salt", L"", existing, 1024, iniPath.c_str());
    std::vector<unsigned char> salt;
    if (existing[0] != L'\0') {
        Base64::decode(existing, salt);
        return salt;
    }
    salt.resize(16);
    BCryptGenRandom(nullptr, salt.data(), static_cast<ULONG>(salt.size()), BCRYPT_USE_SYSTEM_PREFERRED_RNG);
    WritePrivateProfileStringW(L"master", L"salt", toWide(Base64::encode(salt)).c_str(), iniPath.c_str());
    WritePrivateProfileStringW(L"master", L"iterations", L"200000", iniPath.c_str());
    return salt;
}

int nextFreeIndex(const std::wstring& iniPath) {
    for (int i = 1; i <= 9; ++i) {
        wchar_t drive[8]{};
        const std::wstring section = L"vault:" + std::to_wstring(i);
        GetPrivateProfileStringW(section.c_str(), L"drive", L"", drive, 8, iniPath.c_str());
        if (drive[0] == L'\0') return i;
    }
    return 0;
}

}  // namespace

int wmain() {
    const std::wstring iniPath = IniPath::resolve();

    const std::wstring masterPassword = readHidden(L"Master password: ");
    const std::wstring masterConfirm = readHidden(L"Confirm master password: ");
    if (masterPassword != masterConfirm) {
        std::wcerr << L"Master passwords did not match.\n";
        return 1;
    }

    const std::vector<unsigned char> salt = loadOrCreateMasterSalt(iniPath);
    const ULONG iterations = GetPrivateProfileIntW(L"master", L"iterations", 200000, iniPath.c_str());

    SecureBytes masterUtf8;
    toUtf8Bytes(masterPassword, masterUtf8);
    SecureBytes key;
    const bool derived = CryptoProvider::deriveKey(masterUtf8, salt, iterations, key);
    masterUtf8.clear();
    if (!derived) {
        std::wcerr << L"Key derivation failed.\n";
        return 1;
    }

    bool more = true;
    while (more) {
        const int index = nextFreeIndex(iniPath);
        if (index == 0) {
            std::wcerr << L"Already at the 9-vault limit.\n";
            break;
        }

        std::wcout << L"Drive letter for vault " << index << L": ";
        std::wstring drive;
        std::getline(std::wcin, drive);

        std::wcout << L"Volume path for vault " << index << L": ";
        std::wstring volume;
        std::getline(std::wcin, volume);

        const std::wstring vaultPassword = readHidden(L"Vault password: ");
        const std::wstring vaultConfirm = readHidden(L"Confirm vault password: ");
        if (vaultPassword != vaultConfirm) {
            std::wcerr << L"Vault passwords did not match, skipping.\n";
            continue;
        }

        SecureBytes plainUtf8;
        toUtf8Bytes(vaultPassword, plainUtf8);
        std::vector<unsigned char> iv, cipher, tag;
        const bool encrypted = CryptoProvider::encrypt(key, plainUtf8.raw(), iv, cipher, tag);
        plainUtf8.clear();
        if (!encrypted) {
            std::wcerr << L"Encryption failed, skipping.\n";
            continue;
        }

        const std::wstring section = L"vault:" + std::to_wstring(index);
        WritePrivateProfileStringW(section.c_str(), L"drive", drive.c_str(), iniPath.c_str());
        WritePrivateProfileStringW(section.c_str(), L"volume", volume.c_str(), iniPath.c_str());
        WritePrivateProfileStringW(section.c_str(), L"iv", toWide(Base64::encode(iv)).c_str(), iniPath.c_str());
        WritePrivateProfileStringW(section.c_str(), L"cipher", toWide(Base64::encode(cipher)).c_str(), iniPath.c_str());
        WritePrivateProfileStringW(section.c_str(), L"tag", toWide(Base64::encode(tag)).c_str(), iniPath.c_str());

        std::wcout << L"Vault " << index << L" saved.\n";

        std::wcout << L"Add another vault? (y/n): ";
        std::wstring answer;
        std::getline(std::wcin, answer);
        more = !answer.empty() && (answer[0] == L'y' || answer[0] == L'Y');
    }

    key.clear();
    return 0;
}
