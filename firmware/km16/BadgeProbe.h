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
        startPwm();
        setEnableLeds(true);           // includes power settling delay
        digitalWrite(PB12, LOW);
        delay(30);
        control.restart(millis());
        uint32_t lastPixel = 0xffffffffu;
        uint8_t lastSlots = 0;
        for (;;) {
            update();                  // local input callbacks only
            const badge::Frame frame = control.current(millis());
            color(frame);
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

    static void color(const badge::Frame &f) {
        // Preloaded CCR values become active together at the next wrap.
        TIM4->CR1 |= TIM_CR1_UDIS;
        TIM4->CCR1 = badge::compareTicks(f.g);
        TIM4->CCR2 = badge::compareTicks(f.b);
        TIM4->CCR3 = badge::compareTicks(f.r);
        TIM4->CR1 &= ~TIM_CR1_UDIS;
    }

    static void startPwm() {
        __HAL_RCC_AFIO_CLK_ENABLE();
        __HAL_AFIO_REMAP_TIM4_DISABLE();
        __HAL_RCC_TIM4_CLK_ENABLE();
        __HAL_RCC_TIM4_FORCE_RESET();
        __HAL_RCC_TIM4_RELEASE_RESET();
        TIM4->CR1 = TIM_CR1_ARPE;
        TIM4->PSC = 0;
        TIM4->ARR = badge::ticks - 1;
        TIM4->CCMR1 = TIM_CCMR1_OC1M_2 | TIM_CCMR1_OC1M_1 | TIM_CCMR1_OC1PE |
                      TIM_CCMR1_OC2M_2 | TIM_CCMR1_OC2M_1 | TIM_CCMR1_OC2PE;
        TIM4->CCMR2 = TIM_CCMR2_OC3M_2 | TIM_CCMR2_OC3M_1 | TIM_CCMR2_OC3PE;
        color({});
        TIM4->EGR = TIM_EGR_UG;
        TIM4->SR = 0;
        TIM4->CCER = TIM_CCER_CC1E | TIM_CCER_CC2E | TIM_CCER_CC3E;
        TIM4->CR1 |= TIM_CR1_CEN;
        // PB9 is also TIM4_CH4. Leave it as the WS2812 data pin.
        GPIO_InitTypeDef pins = {};
        pins.Pin = GPIO_PIN_6 | GPIO_PIN_7 | GPIO_PIN_8;
        pins.Mode = GPIO_MODE_AF_PP;
        pins.Speed = GPIO_SPEED_FREQ_LOW;
        HAL_GPIO_Init(GPIOB, &pins);
    }
};
