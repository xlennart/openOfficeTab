#pragma once
#include <windows.h>

namespace tabshortcut {
enum Modifiers { control = 1, alt = 2, shift = 4 };

// Keep the beta.1 values for Ctrl+Alt+Shift+F2 through F12.
inline constexpr int encode(unsigned key, int modifiers) {
    if (modifiers < 1 || modifiers > 7 || !(modifiers & (control | alt))) return 0;
    if (modifiers == (control | alt | shift) && key >= VK_F2 && key <= VK_F12)
        return static_cast<int>(key - VK_F1 + 1);
    if ((modifiers & alt) && (key == VK_F4 || key == VK_TAB)) return 0;
    const bool supported = (key >= 'A' && key <= 'Z') || (key >= '0' && key <= '9') ||
        (key >= VK_F1 && key <= VK_F12) || (key >= VK_PRIOR && key <= VK_DOWN) || key == VK_TAB;
    return supported ? (modifiers << 8) | static_cast<int>(key) : 0;
}

inline constexpr int normalize(int value) {
    if (value >= 2 && value <= 12) return value;
    return value >= 0x100 && value <= 0x7ff ? encode(value & 0xff, value >> 8) : 0;
}
}
