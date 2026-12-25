#pragma once
#include <windows.h>

class KeyClassifier {
public:
    static bool down(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }

    static bool isModifier(DWORD vk) {
        return (vk >= VK_LSHIFT && vk <= VK_RMENU) || vk == VK_SHIFT || vk == VK_CONTROL ||
               vk == VK_MENU || vk == VK_CAPITAL || vk == VK_LWIN || vk == VK_RWIN;
    }
};
