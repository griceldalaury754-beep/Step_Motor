/*
 * radar_uart.c
 *
 *  Created on: 2026年6月17日
 *      Author: 张佳奇
 */

#include "radar_uart.h"

// 接收状态机缓存
static uint8_t rx_buffer[5];
static uint8_t rx_index = 0;

// 暴露给 APP 层的全局变量
uint8_t  g_radar_frame_ready = 0;  // 一帧数据接收完成标志
uint8_t  g_radar_state = 0;        // 目标状态：0-无人，1-运动，2-静止
uint16_t g_radar_distance = 0;     // 目标距离，单位：厘米(cm)

/**
 * @brief  初始化雷达串口 USART2 (PA3=RX) 115200 bps
 */
void Radar_UART_Init(void)
{
    GPIO_InitTypeDef  GPIO_InitStructure = {0};
    USART_InitTypeDef USART_InitStructure = {0};
    NVIC_InitTypeDef  NVIC_InitStructure = {0};

    // 开启 USART2 和 GPIOA 时钟
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    // 配置 PA3 (USART2_RX) 为浮空输入
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    // 配置 USART2: 115200, 8N1, 仅接收
    USART_InitStructure.USART_BaudRate = 115200;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Rx;

    USART_Init(USART2, &USART_InitStructure);

    // 开启接收中断
    USART_ITConfig(USART2, USART_IT_RXNE, ENABLE);

    // 配置 NVIC 中断优先级
    NVIC_InitStructure.NVIC_IRQChannel = USART2_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    // 使能 USART2
    USART_Cmd(USART2, ENABLE);
}

/**
 * @brief  USART2 接收中断服务函数
 * @note   极简状态机解析 5 字节数据帧: 6E [State] [DistL] [DistH] 62
 */
void USART2_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void USART2_IRQHandler(void)
{
    if (USART_GetITStatus(USART2, USART_IT_RXNE) != RESET)
    {
        uint8_t data = USART_ReceiveData(USART2);

        // 极简协议状态机解析
        if (rx_index == 0 && data == 0x6E) {
            rx_buffer[rx_index++] = data;
        } else if (rx_index > 0) {
            rx_buffer[rx_index++] = data;
            if (rx_index == 5) {
                if (rx_buffer[4] == 0x62) { // 校验帧尾
                    g_radar_state = rx_buffer[1];
                    g_radar_distance = rx_buffer[2] | (rx_buffer[3] << 8); // 小端组合
                    g_radar_frame_ready = 1;
                }
                rx_index = 0; // 无论成功与否，复位状态机
            }
        }
    }
}
