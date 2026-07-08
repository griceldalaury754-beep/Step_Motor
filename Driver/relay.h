/*
 * relay.h
 *
 *  Created on: 2026年6月27日
 *      Author: 张佳奇
 *  Description: PB7 继电器控制 (低电平触发, L与COM短接)
 */

#ifndef DRIVER_RELAY_H_
#define DRIVER_RELAY_H_

#include "bsp_system.h"

/* PB7 — 继电器控制引脚 */
#define RELAY_PORT          GPIOB
#define RELAY_PIN           GPIO_Pin_7
#define RELAY_RCC           RCC_APB2Periph_GPIOB

/* GPIO 操作宏 — 高电平触发 */
#define RELAY_ON()          GPIO_SetBits(RELAY_PORT, RELAY_PIN)     // 高电平 → 吸合
#define RELAY_OFF()         GPIO_ResetBits(RELAY_PORT, RELAY_PIN)   // 低电平 → 断开

void Relay_Init(void);

#endif /* DRIVER_RELAY_H_ */
