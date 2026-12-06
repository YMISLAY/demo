#ifndef INDICATOR_APP_H
#define INDICATOR_APP_H

/* 初始化按键、电量、LED 和业务状态。 */
void IndicatorApp_Init(void);
/* 循环处理按键、电量、显示和串口输出。 */
void IndicatorApp_Poll(void);

#endif
