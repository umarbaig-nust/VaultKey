#pragma once
#include <windows.h>
#include <bcrypt.h>
#include <vector>
#include "SecureBytes.h"

#pragma comment(lib, "bcrypt.lib")

class CryptoProvider {
public:
    static constexpr size_t KeySize = 32;
    static constexpr size_t IvSize = 12;
    static constexpr size_t TagSize = 16;

    static bool deriveKey(const SecureBytes& password, const std::vector<unsigned char>& salt,
                          ULONG iterations, SecureBytes& outKey) {
        BCRYPT_ALG_HANDLE alg = nullptr;
        if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, BCRYPT_ALG_HANDLE_HMAC_FLAG) != 0) {
            return false;
        }
        outKey.resize(KeySize);
        const NTSTATUS status = BCryptDeriveKeyPBKDF2(
            alg,
            const_cast<unsigned char*>(password.data()), static_cast<ULONG>(password.size()),
            const_cast<unsigned char*>(salt.data()), static_cast<ULONG>(salt.size()),
            iterations,
            outKey.data(), static_cast<ULONG>(outKey.size()),
            0);
        BCryptCloseAlgorithmProvider(alg, 0);
        if (status != 0) { outKey.clear(); return false; }
        return true;
    }

    static bool encrypt(const SecureBytes& key, const std::vector<unsigned char>& plaintext,
                        std::vector<unsigned char>& outIv, std::vector<unsigned char>& outCipher,
                        std::vector<unsigned char>& outTag) {
        BCRYPT_ALG_HANDLE alg = nullptr;
        if (!openGcm(alg)) return false;

        BCRYPT_KEY_HANDLE keyHandle = nullptr;
        if (BCryptGenerateSymmetricKey(alg, &keyHandle, nullptr, 0, const_cast<unsigned char*>(key.data()),
                                       static_cast<ULONG>(key.size()), 0) != 0) {
            BCryptCloseAlgorithmProvider(alg, 0);
            return false;
        }

        outIv.resize(IvSize);
        if (BCryptGenRandom(nullptr, outIv.data(), static_cast<ULONG>(outIv.size()),
                            BCRYPT_USE_SYSTEM_PREFERRED_RNG) != 0) {
            BCryptDestroyKey(keyHandle);
            BCryptCloseAlgorithmProvider(alg, 0);
            return false;
        }

        outTag.resize(TagSize);
        outCipher.resize(plaintext.size());

        BCRYPT_AUTHENTICATED_CIPHER_MODE_INFO info;
        BCRYPT_INIT_AUTH_MODE_INFO(info);
        info.pbNonce = outIv.data();
        info.cbNonce = static_cast<ULONG>(outIv.size());
        info.pbTag = outTag.data();
        info.cbTag = static_cast<ULONG>(outTag.size());

        ULONG written = 0;
        const NTSTATUS status = BCryptEncrypt(
            keyHandle, plaintext.empty() ? nullptr : const_cast<unsigned char*>(plaintext.data()),
            static_cast<ULONG>(plaintext.size()), &info, nullptr, 0,
            outCipher.empty() ? nullptr : outCipher.data(), static_cast<ULONG>(outCipher.size()), &written, 0);

        BCryptDestroyKey(keyHandle);
        BCryptCloseAlgorithmProvider(alg, 0);
        return status == 0;
    }

    static bool decrypt(const SecureBytes& key, const std::vector<unsigned char>& iv,
                        const std::vector<unsigned char>& cipher, const std::vector<unsigned char>& tag,
                        std::vector<unsigned char>& outPlain) {
        BCRYPT_ALG_HANDLE alg = nullptr;
        if (!openGcm(alg)) return false;

        BCRYPT_KEY_HANDLE keyHandle = nullptr;
        if (BCryptGenerateSymmetricKey(alg, &keyHandle, nullptr, 0, const_cast<unsigned char*>(key.data()),
                                       static_cast<ULONG>(key.size()), 0) != 0) {
            BCryptCloseAlgorithmProvider(alg, 0);
            return false;
        }

        outPlain.resize(cipher.size());

        BCRYPT_AUTHENTICATED_CIPHER_MODE_INFO info;
        BCRYPT_INIT_AUTH_MODE_INFO(info);
        info.pbNonce = const_cast<unsigned char*>(iv.data());
        info.cbNonce = static_cast<ULONG>(iv.size());
        info.pbTag = const_cast<unsigned char*>(tag.data());
        info.cbTag = static_cast<ULONG>(tag.size());

        ULONG written = 0;
        const NTSTATUS status = BCryptDecrypt(
            keyHandle, cipher.empty() ? nullptr : const_cast<unsigned char*>(cipher.data()),
            static_cast<ULONG>(cipher.size()), &info, nullptr, 0,
            outPlain.empty() ? nullptr : outPlain.data(), static_cast<ULONG>(outPlain.size()), &written, 0);

        BCryptDestroyKey(keyHandle);
        BCryptCloseAlgorithmProvider(alg, 0);
        if (status != 0) {
            if (!outPlain.empty()) SecureZeroMemory(outPlain.data(), outPlain.size());
            outPlain.clear();
            return false;
        }
        return true;
    }

private:
    static bool openGcm(BCRYPT_ALG_HANDLE& alg) {
        if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_AES_ALGORITHM, nullptr, 0) != 0) return false;
        if (BCryptSetProperty(alg, BCRYPT_CHAINING_MODE,
                              reinterpret_cast<PUCHAR>(const_cast<wchar_t*>(BCRYPT_CHAIN_MODE_GCM)),
                              sizeof(BCRYPT_CHAIN_MODE_GCM), 0) != 0) {
            BCryptCloseAlgorithmProvider(alg, 0);
            return false;
        }
        return true;
    }
};
