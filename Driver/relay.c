/*
 * relay.c
 *
 *  Created on: 2026年6月27日
 *      Author: 张佳奇
 *  Description: PB7 继电器 GPIO 初始化 — 推挽输出，默认高电平 (断开)
 */

#include "relay.h"

/**
 * @brief  初始化继电器控制引脚 PB7
 * @note   推挽输出，50MHz，默认输出高电平 (继电器断开，低电平触发)
 */
void Relay_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(RELAY_RCC, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = RELAY_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(RELAY_PORT, &GPIO_InitStructure);

    RELAY_OFF(); // 默认断开 (高电平)
}
