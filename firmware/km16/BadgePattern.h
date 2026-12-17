#pragma once
#include <stdint.h>

namespace badge {
constexpr uint32_t rgb(uint8_t r, uint8_t g, uint8_t b) {
    return (uint32_t(r) << 16) | (uint32_t(g) << 8) | b;
}

struct Frame {
    uint8_t r, g, b;  // Brightness. 0 is dark, 255 is fully on.
    uint8_t slots;    // Bit n names underglow position n+1, never a pointer/index.
    uint32_t pixel;
};

constexpr uint32_t periodMs = 30000;
constexpr uint32_t ticks = 36000;  // 72 MHz / 36000 = 2 kHz

// PWM1 output is high until CCR. The KM16 indicator sinks current at LOW.
inline uint32_t compareTicks(uint8_t level) {
    return ((255u - level) * ticks + 127u) / 255u;
}

inline Frame pattern(uint32_t elapsed) {
    const uint32_t ms = elapsed % periodMs;
    // RGB mask endpoints for linear fades. Each new segment starts at the
    // preceding end time. Equal endpoints hold the reference color.
    enum : uint8_t { K = 0, B = 1, G = 2, C = 3, R = 4, M = 5, Y = 6 };
    struct Segment { uint16_t end; uint8_t from, to; };
    static constexpr Segment segments[] = {
        {2000, R, R}, {4000, G, G}, {6000, B, B}, {12000, B, R},
        {13000, R, Y}, {14000, Y, G}, {15000, G, C}, {16000, C, B},
        {17000, B, M}, {18000, M, R}, {22000, R, K}
    };
    uint32_t start = 0;
    for (const auto &s : segments) {
        if (ms < s.end) {
            const uint32_t span = s.end - start;
            const uint32_t up = ((ms - start) * 255 + span / 2) / span;
            const auto mix = [&](int mask) -> uint8_t {
                return ((s.from & mask) ? 255 - up : 0) + ((s.to & mask) ? up : 0);
            };
            return {mix(R), mix(G), mix(B), 0, 0};
        }
        start = s.end;
    }
    if (ms < 24000) return {0, 0, 0, 0x3f, 0x101010}; // known positions 1-6
    if (ms < 26000) return {0, 0, 0, 0x40, 0x106010}; // only position 7
    if (ms < 28000) return {0, 0, 0, 0x80, 0x501050}; // only position 8
    return {};
}

inline void fillSlots(const Frame &f, uint32_t (&pixels)[8]) {
    for (unsigned i = 0; i < 8; ++i)
        pixels[i] = (f.slots & (1u << i)) ? f.pixel : 0;
}

class Control {
public:
    void restart(uint32_t now) {
        automatic = true;
        start = now;
    }

    Frame current(uint32_t now) const {
        return automatic ? pattern(now - start) : manual;
    }

    void key(int k, bool pressed, uint32_t now) {
        if (!pressed) return;
        if (k == 15) restart(now);
        if (k >= 0 && k < 8) {
            automatic = false;
            manual = {0, 0, 0, uint8_t(1u << k), 0x404040};
        }
        if (k >= 16 && k <= 18) adjust(k, 0, now);
    }

    void adjust(int knob, int delta, uint32_t now) {
        if (knob < 16 || knob > 18) return;
        manual = current(now);
        automatic = false;
        manual.slots = 0;
        manual.pixel = 0;
        // PA7/PC15 large = blue, PC14/PA6 left = red, PA5/PC13 right = green.
        uint8_t &channel = knob == 17 ? manual.r : (knob == 18 ? manual.g : manual.b);
        const int next = delta ? int(channel) + delta * 4 : 0;
        channel = uint8_t(next < 0 ? 0 : next > 255 ? 255 : next);
    }

private:
    bool automatic = true;
    uint32_t start = 0;
    Frame manual = {};
};
}
