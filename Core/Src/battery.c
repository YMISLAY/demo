#include "battery.h"
#include "adc.h"

#define SAMPLE_INTERVAL_MS  20U
#define SAMPLE_COUNT         4U
#define ADC_FULL_SCALE    4071U        //按理来说4095是满量程，但是读最高读数时adc值会有浮动，影响显示
#define FULL_MARGIN_ADC      8U

static BatteryReading battery;
static uint16_t samples[SAMPLE_COUNT];  // 第 0 项始终是最新读数
static uint8_t sample_count;
static uint32_t last_sample_at;

// 清空有效样本数，让下一次轮询立即采样 
void Battery_Init(uint32_t now)
{
    sample_count = 0U;
    battery.adc = 0U;
    battery.percent = 0U;
    battery.valid = 0U;
    last_sample_at = now - SAMPLE_INTERVAL_MS;
}

// 新读数放在最前面，取最近最多四次有效读数的平均值 
static uint16_t AverageSample(uint16_t raw)
{
    unsigned int i;
    uint32_t sum = 0U;
    if (sample_count < SAMPLE_COUNT) {
        ++sample_count;
    }
    for (i = sample_count - 1U; i > 0U; --i) {
        samples[i] = samples[i - 1U];
    }
    samples[0] = raw;
    for (i = 0U; i < sample_count; ++i) {
        sum += samples[i];
    }
    return (uint16_t)((sum + sample_count / 2U) / sample_count);
}

// 每 20 毫秒采一次电压并换算成电量，采样失败就沿用上一次结果
BatteryReading Battery_Poll(uint32_t now)
{
    if (now - last_sample_at < SAMPLE_INTERVAL_MS) {
        return battery;
    }
    last_sample_at = now;
    if (HAL_ADC_Start(&hadc1) != HAL_OK) {
        return battery;
    }
    if (HAL_ADC_PollForConversion(&hadc1, 2U) == HAL_OK) {
        battery.adc = AverageSample((uint16_t)HAL_ADC_GetValue(&hadc1));
        battery.percent = (uint8_t)(battery.adc * 100U / ADC_FULL_SCALE);
        // 旋钮到顶时允许有 8 个计数的误差
        if (battery.adc >= ADC_FULL_SCALE - FULL_MARGIN_ADC) {
            battery.percent = 100U;
        }
        battery.valid = 1U;
    }
    HAL_ADC_Stop(&hadc1);
    return battery;
}
