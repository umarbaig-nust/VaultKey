#pragma once
#include <string>
#include <vector>
#include "SecureString.h"

struct VaultEntry {
    wchar_t driveLetter = L'\0';
    std::wstring volumePath;
    std::vector<unsigned char> iv;
    std::vector<unsigned char> cipher;
    std::vector<unsigned char> tag;
    SecureString password;
    bool unlocked = false;
};
