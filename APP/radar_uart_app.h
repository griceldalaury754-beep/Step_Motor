/*
 * radar_uart_app.h
 *
 *  Created on: 2026年6月17日
 *      Author: 张佳奇
 */

#ifndef APP_RADAR_UART_APP_H_
#define APP_RADAR_UART_APP_H_

#include "bsp_system.h"

typedef struct {
    uint8_t is_someone_present; // 当前屏幕/系统状态
    uint8_t leave_filter_cnt;   // 离开防抖计数器
} Radar_UART_Dev_t;

extern Radar_UART_Dev_t g_radar_app;

void Radar_UART_App_Init(void);
void Radar_UART_Task(void);

#endif /* APP_RADAR_UART_APP_H_ */
