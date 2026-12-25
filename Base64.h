#pragma once
#include <windows.h>
#include <wincrypt.h>
#include <string>
#include <vector>

#pragma comment(lib, "crypt32.lib")

class Base64 {
public:
    static std::string encode(const unsigned char* data, size_t size) {
        DWORD length = 0;
        CryptBinaryToStringA(data, static_cast<DWORD>(size), CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF, nullptr, &length);
        std::string out(length, '\0');
        CryptBinaryToStringA(data, static_cast<DWORD>(size), CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF, &out[0], &length);
        while (!out.empty() && out.back() == '\0') out.pop_back();
        return out;
    }

    static std::string encode(const std::vector<unsigned char>& data) { return encode(data.data(), data.size()); }

    static bool decode(const std::wstring& text, std::vector<unsigned char>& out) {
        if (text.empty()) { out.clear(); return true; }
        DWORD length = 0;
        if (!CryptStringToBinaryW(text.c_str(), static_cast<DWORD>(text.size()), CRYPT_STRING_BASE64,
                                  nullptr, &length, nullptr, nullptr)) {
            return false;
        }
        out.resize(length);
        return CryptStringToBinaryW(text.c_str(), static_cast<DWORD>(text.size()), CRYPT_STRING_BASE64,
                                    out.data(), &length, nullptr, nullptr) != FALSE;
    }
};
