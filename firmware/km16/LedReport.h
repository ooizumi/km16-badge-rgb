#pragma once
#include "BadgePattern.h"

// Raw HID reports are 64 bytes, with no report-ID byte in the device buffer.
// The badge is a one-pixel chain. All three LED commands carry full RGB bytes.
template<class Pad>
void applyLedReport(Pad &pad, const uint8_t (&report)[64])
{
    const uint8_t command = report[0];
    const uint8_t chain = report[1];
    if (command < 0x04 || command > 0x06 || chain > 2)
        return;

    const unsigned count = chain == 0 ? 16 : (chain == 1 ? 6 : 1);
    const unsigned first = command == 0x06 ? report[2] : 0;
    if (first >= count)
        return;

    const unsigned end = command == 0x06 ? first + 1 : count;
    const uint8_t *color = report + (command == 0x06 ? 3 : 2);
    for (unsigned i = first; i < end; ++i)
    {
        const uint32_t rgb = badge::rgb(color[0], color[1], color[2]);
        if (chain == 0)
            pad.setKeyLed(i, rgb);
        else if (chain == 1)
            pad.setUnderglow(i, rgb);
        else
            pad.setIndicatorColor(rgb);
        if (command == 0x05)
            color += 3;
    }
}
