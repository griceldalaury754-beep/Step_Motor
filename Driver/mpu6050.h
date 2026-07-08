/*
 * mpu6050.h
 *
 *  Created on: 2026年6月12日
 *      Author: 张佳奇
 */

#ifndef DRIVER_MPU6050_H_
#define DRIVER_MPU6050_H_

#include "bsp_system.h"
// 引脚修改为 PB8 和 PB9
#define MPU_SCL_PIN  GPIO_Pin_8
#define MPU_SDA_PIN  GPIO_Pin_9
#define MPU_PORT     GPIOB
#define MPU_RCC      RCC_APB2Periph_GPIOB

void MPU6050_Init(void);
void MPU6050_Read_Accel(short *ax, short *ay, short *az);

#endif /* DRIVER_MPU6050_H_ */
