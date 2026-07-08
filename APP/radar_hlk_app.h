/*
 * radar_hlk_app.h
 *
 *  Created on: 2026年6月17日
 *      Author: 张佳奇
 *
 *  注意: 此模块仅用于 EXTI 唤醒，不再控制 LCD。
 *        LCD 开关由 radar_uart_app 根据距离数据决策。
 */

#ifndef APP_RADAR_HLK_APP_H_
#define APP_RADAR_HLK_APP_H_
#include "bsp_system.h"

// 雷达 EXTI 唤醒设备结构体 (精简版)
typedef struct {
    uint8_t last_level;   // 上一次引脚电平
} Radar_HLK_Dev_t;

extern Radar_HLK_Dev_t g_radar_hlk;

void Radar_HLK_App_Init(void);
void Radar_HLK_Task(void);


#endif /* APP_RADAR_HLK_APP_H_ */
