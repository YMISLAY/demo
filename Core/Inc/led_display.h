#ifndef LED_DISPLAY_H
#define LED_DISPLAY_H

#include <stdint.h>

typedef enum {
    DISPLAY_DARK,
    DISPLAY_PREVIEW,
    DISPLAY_BREATHE,
    DISPLAY_CHARGE,
    DISPLAY_FULL,
    DISPLAY_LEVEL,
    DISPLAY_LOW
} DisplayMode;

/* 启动五路 LED PWM 输出。 */
void LedDisplay_Init(void);
/* 按显示模式更新五颗 LED 的亮度。 */
void LedDisplay_Show(DisplayMode mode, uint8_t percent, uint32_t elapsed_ms);

#endif
