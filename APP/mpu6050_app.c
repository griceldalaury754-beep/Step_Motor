/*
 * mpu6050_app.c
 *
 *  Created on: 2026年6月12日
 *      Author: 张佳乐
 */

#include "mpu6050_app.h"
#include "rs485_app.h"       // RS485_SendAlarm
#include "math.h"
#define SHAKE_THRESHOLD  20000

/* 全局变量 — 供 RS485 上位机查询 */
uint16_t g_vibration_intensity = 0;  // 当前振动强度
uint8_t  g_vibration_alarm     = 0;  // 振动报警 (1=异常晃动)

void MPU6050_Task(void)
{
    static short last_ax, last_ay, last_az;
    short ax, ay, az;
    MPU6050_Read_Accel(&ax, &ay, &az);
    long diff = abs(ax - last_ax) + abs(ay - last_ay) + abs(az - last_az);

    // 更新全局振动强度
    g_vibration_intensity = (uint16_t)(diff > 65535 ? 65535 : diff);

    // 第一次运行，跳过比较
    static uint8_t first_run = 1;
    if(first_run)
    {
        first_run = 0;
        last_ax = ax; last_ay = ay; last_az = az;
        g_vibration_alarm = 0;
        return;
    }

    if(diff > SHAKE_THRESHOLD)
    {
        if (!g_vibration_alarm) {
            RS485_SendAlarm(0x02);  // 振动告警 → RS485上位机
        }
        g_vibration_alarm = 1;
        printf("alarm!,inclined step, intensity: %ld\r\n", diff);
    }
    else
    {
        g_vibration_alarm = 0;
    }

    // 更新历史值
    last_ax = ax;
    last_ay = ay;
    last_az = az;
}
