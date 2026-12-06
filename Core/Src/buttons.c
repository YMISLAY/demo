#include "buttons.h"
#include "gpio.h"

#define DEBOUNCE_MS      20U
#define POWER_HOLD_MS  2000U

typedef enum { NO_CHANGE, PRESSED, RELEASED } KeyChange;

typedef struct {
    uint8_t raw_down;      //最近一次读取的电平是否为按下
    uint8_t stable_down;   // 消抖后确认的状态
    uint32_t changed_at;   // 原始电平最后一次变化的时刻 
} Button;

static Button charger_key;
static Button power_key;
static uint32_t power_pressed_at;
static uint8_t waiting_for_release;

// 读取上拉按键，引脚为低电平时表示按下
static uint8_t IsPressed(GPIO_TypeDef *port, uint16_t pin)
{
    return HAL_GPIO_ReadPin(port, pin) == GPIO_PIN_RESET;
}

// 电平连续稳定 20 毫秒后，报告一次按下或松开
static KeyChange Debounce(Button *key, uint8_t down, uint32_t now)
{
    if (down != key->raw_down) {
        key->raw_down = down;
        key->changed_at = now;
    }
    if (down == key->stable_down || now - key->changed_at < DEBOUNCE_MS) {
        return NO_CHANGE;
    }
    key->stable_down = down;
    return down ? PRESSED : RELEASED;
}

// 记录上电时的按键状态，忽略复位前已经按住的键。 
void Buttons_Init(uint32_t now)
{
    charger_key.raw_down = IsPressed(KEY0_GPIO_Port, KEY0_Pin);
    charger_key.stable_down = charger_key.raw_down;
    charger_key.changed_at = now;
    power_key.raw_down = IsPressed(KEY1_GPIO_Port, KEY1_Pin);
    power_key.stable_down = power_key.raw_down;
    power_key.changed_at = now;
    waiting_for_release = 0U;
}

// KEY0 按下时切换充电，KEY1 短按在松手时报告，长按满两秒立刻报告。 
ButtonEvents Buttons_Poll(uint32_t now)
{
    ButtonEvents events = {0};
    KeyChange charger = Debounce(&charger_key, IsPressed(KEY0_GPIO_Port, KEY0_Pin), now);
    KeyChange power = Debounce(&power_key, IsPressed(KEY1_GPIO_Port, KEY1_Pin), now);

    events.charger_pressed = (charger == PRESSED);
    if (power == PRESSED) {
        power_pressed_at = power_key.changed_at;
        waiting_for_release = 1U;
    }
    if (!waiting_for_release) {
        return events;
    }
    if (power == RELEASED) {
        // 用实际松手的时刻算时长，松手后的消抖时间不计入长按。 
        if (power_key.changed_at - power_pressed_at < POWER_HOLD_MS) {
            events.power_click = 1U;
        } else {
            events.power_hold = 1U;
        }
        waiting_for_release = 0U;
    } else if (power_key.raw_down && now - power_pressed_at >= POWER_HOLD_MS) {
        events.power_hold = 1U;
        waiting_for_release = 0U;
    }
    return events;
}
