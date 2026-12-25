#pragma once
#include <windows.h>
#include <array>

class SecureString {
public:
    static constexpr size_t Capacity = 128;

    SecureString() = default;
    SecureString(const SecureString&) = default;
    SecureString& operator=(const SecureString&) = default;
    ~SecureString() { clear(); }

    void push(wchar_t c) { if (length_ < Capacity) data_[length_++] = c; }
    void pop() { if (length_ > 0) data_[--length_] = L'\0'; }
    void clear() {
        SecureZeroMemory(data_.data(), sizeof(data_));
        length_ = 0;
    }
    bool empty() const { return length_ == 0; }
    size_t size() const { return length_; }
    wchar_t operator[](size_t i) const { return data_[i]; }

private:
    std::array<wchar_t, Capacity> data_{};
    size_t length_ = 0;
};
