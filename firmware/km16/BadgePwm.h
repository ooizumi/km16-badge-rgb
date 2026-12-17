#pragma once
#include <Arduino.h>
#include "BadgePattern.h"

namespace badge {
inline void writePwm(uint32_t rgb) {
    // Preloaded CCR values become active together at the next wrap.
    TIM4->CR1 |= TIM_CR1_UDIS;
    TIM4->CCR1 = compareTicks(uint8_t(rgb >> 8));
    TIM4->CCR2 = compareTicks(uint8_t(rgb));
    TIM4->CCR3 = compareTicks(uint8_t(rgb >> 16));
    TIM4->CR1 &= ~TIM_CR1_UDIS;
}

inline void startPwm() {
    __HAL_RCC_AFIO_CLK_ENABLE();
    __HAL_AFIO_REMAP_TIM4_DISABLE();
    __HAL_RCC_TIM4_CLK_ENABLE();
    __HAL_RCC_TIM4_FORCE_RESET();
    __HAL_RCC_TIM4_RELEASE_RESET();
    TIM4->CR1 = TIM_CR1_ARPE;
    TIM4->PSC = 0;
    TIM4->ARR = ticks - 1;
    TIM4->CCMR1 = TIM_CCMR1_OC1M_2 | TIM_CCMR1_OC1M_1 | TIM_CCMR1_OC1PE |
                  TIM_CCMR1_OC2M_2 | TIM_CCMR1_OC2M_1 | TIM_CCMR1_OC2PE;
    TIM4->CCMR2 = TIM_CCMR2_OC3M_2 | TIM_CCMR2_OC3M_1 | TIM_CCMR2_OC3PE;
    writePwm(0);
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
} // namespace badge
