/*
 * radar_hlk_app.c
 *
 *  Created on: 2026年6月17日
 *      Author: 张佳奇
 *
 *  此模块仅用于 PB6 EXTI 唤醒 CPU 休眠。
 *  实际的人员检测和 LCD 控制由 radar_uart_app 模块负责。
 */

#include "radar_hlk_app.h"
#include "radar_hlk.h"
#include <stdio.h>

Radar_HLK_Dev_t g_radar_hlk;

void Radar_HLK_App_Init(void)
{
    Radar_HLK_Init(); // 初始化 PB6 EXTI (双沿触发)
    g_radar_hlk.last_level = 0;
    // printf("[RADAR HLK] EXTI wake-up on PB6 OK\r\n");
}

/**
 * @brief  EXTI 唤醒状态跟踪 (仅记录电平变化，不做 LCD 控制)
 */
void Radar_HLK_Task(void)
{
    uint8_t current_level = Radar_HLK_Get_Level();

    if (current_level != g_radar_hlk.last_level)
    {
        g_radar_hlk.last_level = current_level;
        // 仅记录状态，LCD 开关由 radar_uart_app 决策
    }
}
