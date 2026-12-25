#pragma once
#include <windows.h>
#include <vector>

class SecureBytes {
public:
    SecureBytes() = default;
    explicit SecureBytes(size_t size) : data_(size) {}
    SecureBytes(const SecureBytes&) = default;
    SecureBytes& operator=(const SecureBytes&) = default;
    ~SecureBytes() { clear(); }

    void clear() {
        if (!data_.empty()) SecureZeroMemory(data_.data(), data_.size());
        data_.clear();
    }

    unsigned char* data() { return data_.data(); }
    const unsigned char* data() const { return data_.data(); }
    size_t size() const { return data_.size(); }
    void resize(size_t size) { data_.resize(size); }
    std::vector<unsigned char>& raw() { return data_; }
    const std::vector<unsigned char>& raw() const { return data_; }

private:
    std::vector<unsigned char> data_;
};
