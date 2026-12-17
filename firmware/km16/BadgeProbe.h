#pragma once
#include "KM16.h"
#include "BadgePattern.h"

// This branch runs before RawHID.begin(). A regular power cycle exits it.
class BadgeProbe final : public KM16 {
public:
    static bool requested() {
        // Lower-right switch, row 3 / column 3. The upper-left key is for DFU.
        pinMode(PA2, INPUT_PULLUP);
        pinMode(PB1, OUTPUT);
        digitalWrite(PB1, LOW);
        delayMicroseconds(20);
        bool held = digitalRead(PA2) == LOW;
        for (int i = 0; held && i < 8; ++i) {
            delay(5);
            held = digitalRead(PA2) == LOW;
        }
        digitalWrite(PB1, HIGH);
        return held;
    }

    void onKey(int key, bool pressed) override {
        control.key(key, pressed, millis());
    }

    void onEncoder(int index, int delta) override {
        control.adjust(index, delta, millis());
    }

    [[noreturn]] void run() {
        KM16::setup();                 // PB14 off, PB13 blank, PB9 driven low
        setEnableLeds(true);           // includes power settling delay
        digitalWrite(PB12, LOW);
        delay(30);
        control.restart(millis());
        uint32_t lastPixel = 0xffffffffu;
        uint8_t lastSlots = 0;
        for (;;) {
            update();                  // local input callbacks only
            const badge::Frame frame = control.current(millis());
            setIndicatorColor(badge::rgb(frame.r, frame.g, frame.b));
            if (lastSlots != frame.slots || lastPixel != frame.pixel) {
                uint32_t pixels[8];
                badge::fillSlots(frame, pixels);
                sendProbePixels(pixels);
                lastSlots = frame.slots;
                lastPixel = frame.pixel;
            }
            delay(1);                  // latch underglow and poll controls at ~1 ms
        }
    }

private:
    badge::Control control;
};
