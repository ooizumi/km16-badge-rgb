#include "../firmware/km16/BadgePattern.h"
#include <assert.h>
#include <stdio.h>

int main() {
    using namespace badge;
    assert(compareTicks(0) == ticks && compareTicks(255) == 0);
    for (int i = 1; i <= 255; ++i)
        assert(compareTicks(i - 1) > compareTicks(i));
    unsigned levels = 0;
    int previous = -1;
    for (unsigned ms = 0; ms < periodMs; ++ms) {
        const Frame f = pattern(ms);
        uint32_t pixels[8];
        fillSlots(f, pixels);
        if (ms >= 6000 && ms < 12000) {
            assert(f.g == 0 && f.r + f.b == 255);
            assert(f.r == previous || f.r == previous + 1);
            levels += f.r != previous;
            previous = f.r;
        }
        if (ms >= 22000) assert((f.r | f.g | f.b) == 0);
        for (int i = 0; i < 8; ++i) {
            uint32_t expectation = 0;
            if (ms >= 22000 && ms < 24000 && i < 6) expectation = 0x101010;
            if (ms >= 24000 && ms < 26000 && i == 6) expectation = 0x106010;
            if (ms >= 26000 && ms < 28000 && i == 7) expectation = 0x501050;
            assert(pixels[i] == expectation);
        }
    }
    assert(levels == 256);
    Control c;
    for (int k = 0; k < 8; ++k) {
        c.key(k, true, 10);
        c.key(k, false, 20);
        Frame f = c.current(30000);
        assert(f.slots == (1u << k) && f.pixel == 0x404040);
        assert((f.r | f.g | f.b) == 0);
    }
    c.adjust(17, 1, 10);
    c.adjust(18, 1, 11);
    c.adjust(18, 1, 12);
    c.adjust(16, 1, 13);
    c.adjust(16, 1, 14);
    c.adjust(16, 1, 15);
    Frame f = c.current(30000);
    assert(f.r == 4 && f.g == 8 && f.b == 12 && !f.slots && !f.pixel);
    for (int k = 16; k <= 18; ++k) {
        for (int i = 0; i < 80; ++i) c.adjust(k, 1, 20);
    }
    f = c.current(30000);
    assert(f.r == 255 && f.g == 255 && f.b == 255);
    c.key(17, true, 100);
    c.key(18, true, 110);
    c.key(16, true, 120);
    c.adjust(16, -1, 125);
    f = c.current(30000);
    assert(f.r == 0 && f.g == 0 && f.b == 0);
    c.key(15, true, 0xfffffff0u);
    f = c.current(8984);
    assert(f.r == 128 && f.g == 0 && f.b == 127);
    puts("PASS 30000 ms, 256 blue-red levels, 8 one-hot slots, RGB knobs, press/reset, rollover");
}
