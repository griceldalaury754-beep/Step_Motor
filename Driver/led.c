/*
 * led.c
 *
 *  Created on: 2026年6月27日
 *      Author: 张佳奇
 *  Description: PA8 灯光控制 GPIO 初始化 — 推挽输出，默认灭
 */

#include "led.h"

/**
 * @brief  初始化灯光控制引脚 PA8
 * @note   推挽输出，50MHz，默认输出低电平 (灯灭)
 */
void LED_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(LED_RCC, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = LED_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(LED_PORT, &GPIO_InitStructure);

    LED_OFF(); // 默认灭
}
