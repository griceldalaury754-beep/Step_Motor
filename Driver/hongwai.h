/*
 * hongwai.h
 *
 *  Created on: 2026年5月23日
 *      Author: 张佳奇
 */

#ifndef DRIVER_HONGWAI_H_
#define DRIVER_HONGWAI_H_

#include "bsp_system.h"

/* ====== 硬件引脚宏定义 ====== */
#define SENSOR_RCC_CLOCK    RCC_APB2Periph_GPIOD
#define SENSOR_GPIO         GPIOD
#define SENSOR_PIN_L        GPIO_Pin_5   // 左侧红外对管
#define SENSOR_PIN_R        GPIO_Pin_6   // 右侧红外对管

/* ====== 接口函数声明 ====== */
void    BSP_Sensor_Init(void);
uint8_t BSP_Sensor_IsTriggered(void);

#endif /* DRIVER_HONGWAI_H_ */
