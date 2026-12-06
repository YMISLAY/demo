#ifndef BUTTONS_H
#define BUTTONS_H

#include <stdint.h>

/* 保存本轮检测到的按键操作。 */
typedef struct {
    uint8_t charger_pressed;
    uint8_t power_click;
    uint8_t power_hold;
} ButtonEvents;

/* 初始化按键检测状态。 */
void Buttons_Init(uint32_t now);
/* 扫描按键并返回本轮发生的操作。 */
ButtonEvents Buttons_Poll(uint32_t now);

#endif
