#include "indicator_app.h"
#include "battery.h"
#include "buttons.h"
#include "led_display.h"
#include "usart.h"
#include <stdio.h>

#define PREVIEW_MS        200U
#define REPORT_PERIOD_MS  500U

typedef enum {
    POWER_ON,
    POWER_STANDBY,
    POWER_OFF,
    POWER_OFF_PREVIEW   // 仍然关机，只是暂时亮灯查电量
} PowerState;

static PowerState power_state;
static uint8_t charging;
static uint32_t preview_started;
static DisplayMode display_mode;
static uint32_t mode_started;
static uint32_t last_report;

// KEY0 切换充电，KEY1 短按切换待机或查电，长按切换开关机
static void HandleButtons(ButtonEvents keys, uint32_t now)
{
    if (keys.charger_pressed) {
        charging = !charging;
    }
    if (keys.power_hold) {
        if (power_state == POWER_OFF || power_state == POWER_OFF_PREVIEW) {
            power_state = POWER_ON;
        } else {
            power_state = POWER_OFF;
        }
    } else if (keys.power_click) {
        switch (power_state) {
        case POWER_ON:
            power_state = POWER_STANDBY;
            break;
        case POWER_STANDBY:
            power_state = POWER_ON;
            break;
        case POWER_OFF:
        case POWER_OFF_PREVIEW:
            power_state = POWER_OFF_PREVIEW;
            preview_started = now;
            break;
        }
    }
    if (power_state == POWER_OFF_PREVIEW && now - preview_started >= PREVIEW_MS) {
        power_state = POWER_OFF;
    }
}

//先判断关机和查电，再依次判断充电、待机、放电
static DisplayMode ChooseDisplay(BatteryReading battery)
{
    if (power_state == POWER_OFF) {
        return DISPLAY_DARK;
    }
    if (power_state == POWER_OFF_PREVIEW) {
        return battery.valid ? DISPLAY_PREVIEW : DISPLAY_DARK;
    }
    if (charging && battery.valid) {
        if (battery.percent == 100U) {
            return DISPLAY_FULL;
        }
        return DISPLAY_CHARGE;
    }
    if (power_state == POWER_STANDBY) {
        return DISPLAY_BREATHE;
    }
    if (!battery.valid) {
        return DISPLAY_DARK;
    }
    if (battery.percent < 20U) {
        return DISPLAY_LOW;
    }
    return DISPLAY_LEVEL;
}

// 从串口发出一行状态、电量和灯效，方便对照板上的灯
static void ReportStatus(BatteryReading battery)
{
    static const char *const states[] = {"on", "standby", "off", "off"};
    static const char *const effects[] = {"dark", "preview", "breathing", "charging", "full", "level", "low"};
    char line[100];
    int length = snprintf(line, sizeof(line), "power=%s charge=%u adc=%u valid=%u level=%u%% led=%s\r\n",
                          states[power_state], (unsigned int)charging, (unsigned int)battery.adc,
                          (unsigned int)battery.valid, (unsigned int)battery.percent, effects[display_mode]);
    if (length > 0 && (unsigned int)length < sizeof(line)) {
        HAL_UART_Transmit(&huart1, (uint8_t *)line, (uint16_t)length, 10U);
    }
}

// 初始化按键、采样和五路灯，上电默认进入放电显示
void IndicatorApp_Init(void)
{
    uint32_t now = HAL_GetTick();
    Buttons_Init(now);
    Battery_Init(now);
    LedDisplay_Init();
    power_state = POWER_ON;
    charging = 0U;
    display_mode = DISPLAY_DARK;
    mode_started = now;
    last_report = now - REPORT_PERIOD_MS;
}

// 主循环每次读取输入、选择灯效、更新五灯，按需打印状态
void IndicatorApp_Poll(void)
{
    uint32_t now = HAL_GetTick();
    ButtonEvents keys = Buttons_Poll(now);
    BatteryReading battery = Battery_Poll(now);
    DisplayMode previous = display_mode;

    HandleButtons(keys, now);
    display_mode = ChooseDisplay(battery);
    if (display_mode != previous) {
        mode_started = now;
    }
    LedDisplay_Show(display_mode, battery.percent, now - mode_started);

    // 有按键或灯效切换时立即打印，其余时间每半秒打印一次
    if (display_mode != previous || keys.charger_pressed || keys.power_click || keys.power_hold ||
        now - last_report >= REPORT_PERIOD_MS) {
        ReportStatus(battery);
        last_report = now;
    }
}
