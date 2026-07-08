/*
 * radar_hlk.h
 *
 *  Created on: 2026年6月17日
 *      Author: 张佳奇
 */

#ifndef DRIVER_RADAR_HLK_H_
#define DRIVER_RADAR_HLK_H_

#include "bsp_system.h" // 包含基础库文件，如 ch32v30x.h

// 硬件引脚定义
#define RADAR_HLK_PORT       GPIOB
#define RADAR_HLK_PIN        GPIO_Pin_6
#define RADAR_HLK_RCC        RCC_APB2Periph_GPIOB
#define RADAR_HLK_AFIO_RCC   RCC_APB2Periph_AFIO
#define RADAR_HLK_EXTI_LINE  EXTI_Line6
#define RADAR_HLK_EXTI_IRQN  EXTI9_5_IRQn

void Radar_HLK_Init(void);
uint8_t Radar_HLK_Get_Level(void);

#endif /* DRIVER_RADAR_HLK_H_ */
