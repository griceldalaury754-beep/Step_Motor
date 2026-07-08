/*
 * hx711_app.h
 *
 *  Created on: 2026年6月10日
 *      Author: 张佳奇
 */

#ifndef APP_HX711_APP_H_
#define APP_HX711_APP_H_

#include "bsp_system.h"

typedef struct {
    int32_t  CurrentWeight; // 当前测算的重量(g)
    int32_t  TareOffset;    // 皮重（零点偏移）
    float    GapValue;      // 比例系数（校准值）
    uint8_t  IsReady;       // 初始化是否完成
} HX711_Dev_t;

extern HX711_Dev_t g_HX711;

void HX711_App_Init(void);
void HX711_Task_Handler(void); // 供调度器调用

#endif /* APP_HX711_APP_H_ */
