#include "led_display.h"
#include "tim.h"

#define LED_COUNT           5U
#define PERCENT_PER_LED    20U
#define MAX_BRIGHTNESS    500U
#define LOW_BRIGHTNESS    125U
#define CHARGE_STEP_MS    250U
#define BLINK_HALF_MS     500U
#define BREATH_HALF_MS   1500U

typedef struct {
    TIM_HandleTypeDef *timer;
    uint32_t channel;
} LedChannel;

// 数组从左到右对应板上的 LED1 到 LED5
static const LedChannel leds[LED_COUNT] = {
    {&htim1, TIM_CHANNEL_1},   // PE9  
    {&htim1, TIM_CHANNEL_2},   // PE11 
    {&htim1, TIM_CHANNEL_3},   // PE13 
    {&htim1, TIM_CHANNEL_4},   // PE14 
    {&htim2, TIM_CHANNEL_3}    // PA2  
};

// 把一颗灯的 0～500 亮度换算成对应定时器的比较值
static void SetLed(unsigned int index, uint16_t brightness)
{
    uint32_t period = __HAL_TIM_GET_AUTORELOAD(leds[index].timer) + 1U;
    uint32_t compare = (brightness * period + MAX_BRIGHTNESS / 2U) / MAX_BRIGHTNESS;
    __HAL_TIM_SET_COMPARE(leds[index].timer, leds[index].channel, compare);
}

// 逐路启动 PWM，让五颗灯从熄灭状态开始
void LedDisplay_Init(void)
{
    unsigned int i;
    for (i = 0U; i < LED_COUNT; ++i) {
        SetLed(i, 0U);
        if (HAL_TIM_PWM_Start(leds[i].timer, leds[i].channel) != HAL_OK) {
            Error_Handler();
        }
    }
}

// 前 full_count 颗全亮，下一颗按指定亮度显示，其余熄灭 
static void ShowBar(unsigned int full_count, uint16_t next_brightness)
{
    unsigned int i;
    for (i = 0U; i < LED_COUNT; ++i) {
        if (i < full_count) {
            SetLed(i, MAX_BRIGHTNESS);
        } else if (i == full_count) {
            SetLed(i, next_brightness);
        } else {
            SetLed(i, 0U);
        }
    }
}

// 每 250 毫秒多亮一颗，到当前电量档位后全灭一拍再循环
static void ShowCharging(uint8_t percent, uint32_t elapsed_ms)
{
    unsigned int target = (percent + PERCENT_PER_LED - 1U) / PERCENT_PER_LED;
    unsigned int count;
    if (target == 0U) {
        target = 1U;
    }
    count = (elapsed_ms / CHARGE_STEP_MS) % (target + 1U) + 1U;
    if (count > target) {
        count = 0U;
    }
    ShowBar(count, 0U);
}

// 五颗灯用 1.5 秒一起变亮，再用 1.5 秒一起变暗
static void ShowBreathing(uint32_t elapsed_ms)
{
    uint32_t phase = elapsed_ms % (2U * BREATH_HALF_MS);
    uint16_t brightness;
    unsigned int i;
    if (phase > BREATH_HALF_MS) {
        phase = 2U * BREATH_HALF_MS - phase;
    }
    brightness = (uint16_t)(phase * MAX_BRIGHTNESS / BREATH_HALF_MS);
    for (i = 0U; i < LED_COUNT; ++i) {
        SetLed(i, brightness);
    }
}

// 根据当前模式画一帧灯效，elapsed_ms 是进入该模式后的毫秒数
void LedDisplay_Show(DisplayMode mode, uint8_t percent, uint32_t elapsed_ms)
{
    uint16_t next_brightness;
    switch (mode) {
    case DISPLAY_LEVEL:
    case DISPLAY_PREVIEW:
        // 每颗灯代表 20%，例如 50% 是两颗全亮，第三颗半亮
        next_brightness = (percent % PERCENT_PER_LED) * MAX_BRIGHTNESS / PERCENT_PER_LED;
        if (mode == DISPLAY_PREVIEW && percent == 0U) {
            next_brightness = LOW_BRIGHTNESS;
        }
        ShowBar(percent / PERCENT_PER_LED, next_brightness);
        break;
    case DISPLAY_CHARGE:
        ShowCharging(percent, elapsed_ms);
        break;
    case DISPLAY_FULL:
        ShowBar(LED_COUNT, 0U);
        break;
    case DISPLAY_LOW:
        if ((elapsed_ms / BLINK_HALF_MS) % 2U == 0U) {
            ShowBar(0U, LOW_BRIGHTNESS);
        } else {
            ShowBar(0U, 0U);
        }
        break;
    case DISPLAY_BREATHE:
        ShowBreathing(elapsed_ms);
        break;
    case DISPLAY_DARK:
        ShowBar(0U, 0U);
        break;
    }
}
