/*
 * led.h
 *
 *  Created on: 2026年6月27日
 *      Author: 张佳奇
 *  Description: PA8 灯光控制 (有人亮/无人灭)
 */

#ifndef DRIVER_LED_H_
#define DRIVER_LED_H_

#include "bsp_system.h"

/* PA8 — 灯光控制引脚 */
#define LED_PORT            GPIOA
#define LED_PIN             GPIO_Pin_8
#define LED_RCC             RCC_APB2Periph_GPIOA

/* GPIO 操作宏 */
#define LED_ON()            GPIO_SetBits(LED_PORT, LED_PIN)
#define LED_OFF()           GPIO_ResetBits(LED_PORT, LED_PIN)

void LED_Init(void);

#endif /* DRIVER_LED_H_ */
