/*
 * radar_hlk.c
 *
 *  Created on: 2026年6月17日
 *      Author: 张佳奇
 */

#include "radar_hlk.h"

/**
 * @brief  初始化雷达模块 (PB6 下拉输入 + EXTI外部中断)
 */
void Radar_HLK_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    EXTI_InitTypeDef EXTI_InitStructure = {0};
    NVIC_InitTypeDef NVIC_InitStructure = {0};

    // 1. 开启 GPIO 和 AFIO 时钟
    RCC_APB2PeriphClockCmd(RADAR_HLK_RCC | RADAR_HLK_AFIO_RCC, ENABLE);

    // 2. 配置 PB6 为下拉输入 (防止引脚悬空导致误触发)
    GPIO_InitStructure.GPIO_Pin = RADAR_HLK_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPD;
    GPIO_Init(RADAR_HLK_PORT, &GPIO_InitStructure);

    // 3. 配置外部中断线 (将 PB6 映射到 EXTI_Line6)
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOB, GPIO_PinSource6);

    EXTI_InitStructure.EXTI_Line = RADAR_HLK_EXTI_LINE;
    EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising_Falling; // 双边沿触发(人来上升，人走下降)
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_InitStructure);

    // 4. 配置 NVIC 中断优先级
    NVIC_InitStructure.NVIC_IRQChannel = RADAR_HLK_EXTI_IRQN;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1; // 根据您的工程实际情况调整
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 2;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}

/**
 * @brief  获取当前雷达引脚电平
 * @return 1: 有人 (高电平), 0: 无人 (低电平)
 */
uint8_t Radar_HLK_Get_Level(void)
{
    return GPIO_ReadInputDataBit(RADAR_HLK_PORT, RADAR_HLK_PIN);
}
void EXTI9_5_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void EXTI9_5_IRQHandler(void)
{
    if(EXTI_GetITStatus(RADAR_HLK_EXTI_LINE) != RESET)
    {
        // 如果系统处于深度休眠 (Deep Sleep / Stop)，只要中断触发 MCU 就会醒来。
        // 由于我们在调度器里有 Radar_HLK_Task 进行业务处理，这里只需要清中断标志即可。

        EXTI_ClearITPendingBit(RADAR_HLK_EXTI_LINE); // 清除中断标志位
    }
}
