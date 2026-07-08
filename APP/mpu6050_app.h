/*
 * mpu6050_app.h
 *
 *  Created on: 2026��6��12��
 *      Author: �ż���
 */

#ifndef APP_MPU6050_APP_H_
#define APP_MPU6050_APP_H_
#include "bsp_system.h"

extern uint16_t g_vibration_intensity;  // 振动强度 (供 RS485 上报)
extern uint8_t  g_vibration_alarm;      // 振动报警标志 (1=异常)

void MPU6050_Task(void);

#endif /* APP_MPU6050_APP_H_ */
