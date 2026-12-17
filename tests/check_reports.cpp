#include "../firmware/km16/LedReport.h"
#include <assert.h>
#include <stdio.h>

struct Pad {
    uint32_t keys[16] = {};
    uint32_t bottom[6] = {};
    uint32_t indicator = 0;
    unsigned writes = 0;

    void setIndicatorColor(uint32_t value) {
        indicator = value;
        ++writes;
    }
    void setKeyLed(unsigned i, uint32_t value) {
        assert(i < 16);
        keys[i] = value;
        ++writes;
    }
    void setUnderglow(unsigned i, uint32_t value) {
        assert(i < 6);
        bottom[i] = value;
        ++writes;
    }
};

int main() {
    for (int command = 4; command <= 6; ++command) {
        for (int channel = 0; channel < 3; ++channel) {
            for (int level = 0; level < 256; ++level) {
                Pad pad;
                uint8_t packet[64] = {uint8_t(command), 2};
                packet[(command == 6 ? 3 : 2) + channel] = uint8_t(level);
                applyLedReport(pad, packet);
                assert(pad.writes == 1);
                assert(pad.indicator == uint32_t(level) << (16 - 8 * channel));
            }
        }
        for (int chain = 0; chain < 3; ++chain) {
            const unsigned count = chain == 0 ? 16 : (chain == 1 ? 6 : 1);
            for (int pos = 0; pos < 256; ++pos) {
                Pad pad;
                uint8_t packet[64] = {uint8_t(command), uint8_t(chain)};
                for (unsigned i = 0; i < 16; ++i) {
                    packet[2 + i * 3] = uint8_t(64 + i);
                    packet[3 + i * 3] = 1;
                    packet[4 + i * 3] = 191;
                }
                if (command == 6) {
                    packet[2] = uint8_t(pos);
                    packet[3] = 64;
                    packet[4] = 1;
                    packet[5] = 191;
                }
                applyLedReport(pad, packet);
                assert(pad.writes == (command == 6 ? unsigned(unsigned(pos) < count) : count));
                for (unsigned i = 0; i < count; ++i) {
                    uint32_t expected = 0x4001bfu;
                    if (command == 5) expected += i << 16;
                    if (command == 6 && unsigned(pos) != i) expected = 0;
                    const uint32_t actual = chain == 0 ? pad.keys[i] :
                                            chain == 1 ? pad.bottom[i] : pad.indicator;
                    assert(actual == expected);
                }
            }
        }
    }
    Pad pad;
    uint8_t bad[64] = {6, 3, 0, 2, 4, 6};
    applyLedReport(pad, bad);
    bad[0] = 0xff;
    bad[1] = 2;
    applyLedReport(pad, bad);
    assert(!pad.writes);
    puts("PASS all 8-bit channel levels, fill, arrays, single pixels and invalid indices");
}
