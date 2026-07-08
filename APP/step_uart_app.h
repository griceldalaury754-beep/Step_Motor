/*
 * step_uart_app.h — UART4 应用层头文件 (电梯串口通信)
 *
 *  Created on: 2026年6月19日
 *      Author: 张佳奇
 */

#ifndef APP_STEP_UART_APP_H_
#define APP_STEP_UART_APP_H_

#include "bsp_system.h"

void Step_UART_App_Init(void);
void Step_UART_App_Task(void);       /* 在调度器中每 10ms 调用 — 收指令 */
void Step_UART_Report_Task(void);    /* 每 500ms 调用 — 发全量状态上报 */

#endif /* APP_STEP_UART_APP_H_ */
