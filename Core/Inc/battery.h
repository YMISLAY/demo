#ifndef BATTERY_H
#define BATTERY_H

#include <stdint.h>

typedef struct {
    uint16_t adc;
    uint8_t percent;
    uint8_t valid;
} BatteryReading;

/* 初始化电量采样状态。 */
void Battery_Init(uint32_t now);
/* 按固定间隔读取旋钮并返回平滑后的电量。 */
BatteryReading Battery_Poll(uint32_t now);

#endif
