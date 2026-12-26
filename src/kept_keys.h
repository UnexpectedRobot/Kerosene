// One key press that reaches the menu twice: from Kerosene's window guard, which kept its message from the game (ui.cpp,
// guardProc), and from the host's key handler, where the host reads the keyboard another way. Which copy comes first
// depends on the host, and one that hears its keys from the window's messages never gives the second. The two are told
// to be one press by the key's state, not by how close they come: a frame can take long.
// Script thread only. Times in ms (GetTickCount, GetMessageTime).
#pragma once
#include <cstdint>

namespace keptkeys {
constexpr uint32_t kLate = 250;  // a copy this long after the other's key was let go is another press
constexpr uint32_t kStep = 20;   // the clock's own steps

class Pairing {
    struct Key {
        uint32_t gUpAt = 0, hAt = 0, hUpAt = 0;
        bool gOpen = false, gDown = false;  // a press the guard gave, with no copy from the host yet; its key is down
        bool hOpen = false, hDown = false;  // the same for the host's
    };
    Key k_[256];

public:
    // The guard kept a press whose message is from pressedAt. false: the host gave this very press already.
    bool guardPress(int vk, uint32_t pressedAt, uint32_t now) {
        Key& k = k_[vk & 0xFF];
        // The host's press is this one if it came no earlier than the key went down, and is still held or just let go.
        const bool same = k.hOpen && int32_t(k.hAt + kStep - pressedAt) >= 0 && (k.hDown || now - k.hUpAt < kLate);
        k.hOpen = false;
        k.gDown = true;
        k.gOpen = !same;
        return !same;
    }
    void guardRelease(int vk, uint32_t now) {
        Key& k = k_[vk & 0xFF];
        k.gDown = false;
        k.gUpAt = now;
    }
    // The host's handler gave a press. false: the guard gave this very press already.
    bool hostPress(int vk, uint32_t now) {
        Key& k = k_[vk & 0xFF];
        const bool same = k.gOpen && (k.gDown || now - k.gUpAt < kLate);
        k.gOpen = false;
        k.hDown = true;
        k.hOpen = !same;
        k.hAt = now;
        return !same;
    }
    void hostRelease(int vk, uint32_t now) {
        Key& k = k_[vk & 0xFF];
        k.hDown = false;
        k.hUpAt = now;
    }
};
}  // namespace keptkeys
