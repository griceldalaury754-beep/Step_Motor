/*
 * radar_uart_app.c
 *
 *  Created on: 2026年6月17日
 *      Author: 张佳奇
 */

#include "radar_uart_app.h"
#include "radar_uart.h"
#include "lcd.h"
#include "led.h"
#include <stdio.h>

Radar_UART_Dev_t g_radar_app;

void Radar_UART_App_Init(void)
{
    Radar_UART_Init();
    g_radar_app.is_someone_present = 0;
    g_radar_app.leave_filter_cnt = 0;
    // printf("[RADAR UART] Init OK. PA3 @ 115200 bps\r\n");
}

/**
 * @brief  雷达业务逻辑任务 (每 10ms 由调度器调用)
 * @note   距离判定逻辑:
 *         state == 0x02        -> 雷达上报静止目标 -> 判定有人
 *         state == 0x00/0x01   -> 无人/运动目标    -> 判定无人
 *         state == 0x03        -> 运动+静止        -> 判定无人
 *                                   (按硬件要求，仅 02 才视为有人)
 *         dist <= 50cm         -> 人在范围内   -> 亮屏
 *         dist > 50cm 连续5次  -> 人已离开     -> 灭屏 (防抖约 0.5s)
 */
void Radar_UART_Task(void)
{
    // 没有收到完整帧则退出
    if (!g_radar_frame_ready) return;

    g_radar_frame_ready = 0; // 清除标志，准备接收下一帧

    uint8_t  state = g_radar_state;
    uint16_t dist  = g_radar_distance;

    // printf("[RAW DATA] State: 0x%02X, Dist: %d cm\r\n", g_radar_state, g_radar_distance);

    // 情况 1：仅收到 02 (静止目标) 才判定有人，其他状态 (00/01/03) 一律视为无人
    if (state == 0x02)
    {
        if (dist <= 50)
        {
            // 目标在 50cm 以内 -> 有人在
            g_radar_app.leave_filter_cnt = 0; // 清零离开计数器

            if (!g_radar_app.is_someone_present) {
                // printf("[RADAR] Person nearby! dist=%d cm -> LCD on!\r\n", dist);
                g_radar_app.is_someone_present = 1;
                LCD_DisplayOn();
                LCD_Backlight_On();
                LED_ON();    // 有人 -> 开灯
            }
        }
        else // dist > 50
        {
            // 目标在 50cm 以外 -> 人走远了
            // 防抖：连续 5 次 (~50ms) 才判定离开，防止临界抖动闪屏
            g_radar_app.leave_filter_cnt++;
            if (g_radar_app.leave_filter_cnt >= 5)
            {
                if (g_radar_app.is_someone_present) {
                    // printf("[RADAR] Person left! dist=%d cm -> LCD off!\r\n", dist);
                    g_radar_app.is_someone_present = 0;
                    LCD_DisplayOff();
                    LCD_Backlight_Off();
                    LED_OFF();   // 无人 -> 关灯
                }
                g_radar_app.leave_filter_cnt = 5; // 防止溢出
            }
        }
    }
    // 情况 2：雷达上报无人(0x00)/运动目标(0x01)/运动+静止(0x03) -> 判定无人
    else
    {
        if (g_radar_app.is_someone_present) {
            // printf("[RADAR] State 0x%02X -> no one! LCD off!\r\n", state);
            g_radar_app.is_someone_present = 0;
            g_radar_app.leave_filter_cnt = 0;
            LCD_DisplayOff();
            LCD_Backlight_Off();
            LED_OFF();   // 无人 -> 关灯
        }
    }
}
