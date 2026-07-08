/*
 * step_uart_app.c — UART4 驱动层 (PC10=TX, PC11=RX, 115200 bps)
 *
 *  Created on: 2026年6月19日
 *      Author: 张佳奇
 *
 *  协议: 0xAA [CMD] [DATA] 0x55  (4 字节固定帧)
 */

#include "step_uart.h"
#include "ceshi_app.h"       /* Door_IsClosed */
#include "radar_uart_app.h"  /* g_radar_app */

/* 接收缓冲区与状态机 */
static uint8_t rx_buf[4];
static uint8_t rx_idx = 0;

uint8_t step_uart_rx_ready = 0;
uint8_t step_uart_rx_cmd   = 0;
uint8_t step_uart_rx_data  = 0;

/**
 * @brief 初始化 UART4 — PC10(TX)/PC11(RX), 115200-8N1, 接收中断
 */
void Step_UART_Init(void)
{
    GPIO_InitTypeDef  GPIO_InitStructure = {0};
    USART_InitTypeDef USART_InitStructure = {0};
    NVIC_InitTypeDef  NVIC_InitStructure = {0};

    /* 时钟: GPIOC + AFIO + UART4 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC | RCC_APB2Periph_AFIO, ENABLE);
    RCC_APB1PeriphClockCmd(STEP_UART_RCC, ENABLE);

    /* PC10 = TX (复用推挽) */
    GPIO_InitStructure.GPIO_Pin = STEP_UART_TX_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOC, &GPIO_InitStructure);

    /* PC11 = RX (浮空输入) */
    GPIO_InitStructure.GPIO_Pin = STEP_UART_RX_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOC, &GPIO_InitStructure);

    /* UART4 配置: 9600, 8N1, 收发双模 */
    USART_InitStructure.USART_BaudRate = STEP_UART_BAUDRATE;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(STEP_UART, &USART_InitStructure);

    /* 接收中断 */
    USART_ITConfig(STEP_UART, USART_IT_RXNE, ENABLE);

    /* NVIC */
    NVIC_InitStructure.NVIC_IRQChannel = UART4_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 2;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    USART_Cmd(STEP_UART, ENABLE);
}

/**
 * @brief 发送单个字节 (阻塞)
 */
void Step_UART_SendByte(uint8_t data)
{
    while (USART_GetFlagStatus(STEP_UART, USART_FLAG_TXE) == RESET);
    USART_SendData(STEP_UART, data);
    while (USART_GetFlagStatus(STEP_UART, USART_FLAG_TC) == RESET);
}

/**
 * @brief 发送一帧: 0xAA + CMD + DATA + 0x55
 */
void Step_UART_SendFrame(uint8_t cmd, uint8_t data)
{
    Step_UART_SendByte(STEP_UART_FRAME_HEAD);
    Step_UART_SendByte(cmd);
    Step_UART_SendByte(data);
    Step_UART_SendByte(STEP_UART_FRAME_TAIL);
}

/**
 * @brief 发送多个字节 (阻塞)
 */
void Step_UART_SendBuf(uint8_t *buf, uint16_t len)
{
    while (len--)
    {
        Step_UART_SendByte(*buf++);
    }
}

/**
 * @brief 发送字符串 (阻塞, 调试用)
 */
void Step_UART_SendString(const char *str)
{
    while (*str)
    {
        Step_UART_SendByte((uint8_t)*str++);
    }
}

/**
 * @brief 发送全量状态上报数据包 (14字节固定帧)
 * @note  帧格式: 0xAA 0x09 [LIGHT] [FAN] [CUR_FLOOR] [RUNNING]
 *         [TARGET] [WEIGHT_H] [WEIGHT_L] [VIBE_H] [VIBE_L] [DOOR_OPEN] [PRESENCE] 0x55
 */
void Step_UART_SendStatusReport(void)
{
    uint8_t pkt[14];

    pkt[0]  = STEP_UART_FRAME_HEAD;          // 0xAA
    pkt[1]  = CMD_REPORT_ALL;                 // 0x09

    /* 灯光: PA8 高电平=亮 */
    pkt[2]  = (GPIO_ReadOutputDataBit(GPIOA, GPIO_Pin_8) == Bit_SET) ? 1 : 0;

    /* 风扇: PB7 高电平=吸合(ON) */
    pkt[3]  = (GPIO_ReadOutputDataBit(GPIOB, GPIO_Pin_7) != Bit_RESET) ? 1 : 0;

    /* 当前楼层 + 运行状态 + 目标楼层 */
    pkt[4]  = Motor_GetCurrentFloor();
    pkt[5]  = Motor_IsMoving();
    pkt[6]  = Motor_GetTargetFloor();

    /* 重量 (g_HX711.CurrentWeight, int32_t → uint16_t, 0~65535g) */
    {
        int32_t raw_w = g_HX711.CurrentWeight;
        uint16_t w = (raw_w < 0) ? 0 :
                     (raw_w > 65535) ? 65535 :
                     (uint16_t)raw_w;
        pkt[7]  = (w >> 8) & 0xFF;
        pkt[8]  = w & 0xFF;
    }

    /* 振动强度 (uint16_t) */
    {
        uint16_t v = g_vibration_intensity;
        pkt[9]  = (v >> 8) & 0xFF;
        pkt[10] = v & 0xFF;
    }

    /* 门状态: 1=已开, 0=关闭中/已关 */
    pkt[11] = Door_IsClosed() ? 0 : 1;

    /* 有人/无人: 1=有人, 0=无人 */
    pkt[12] = g_radar_app.is_someone_present;

    pkt[13] = STEP_UART_FRAME_TAIL;           // 0x55

    Step_UART_SendBuf(pkt, 14);
}

/**
 * @brief UART4 接收中断服务函数
 * @note  状态机: 等帧头 0xAA → 收 CMD → 收 DATA → 等帧尾 0x55
 *         帧尾匹配则置 ready 标志，否则丢弃整帧重来
 */
void UART4_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void UART4_IRQHandler(void)
{
    if (USART_GetITStatus(STEP_UART, USART_IT_RXNE) != RESET)
    {
        uint8_t byte = USART_ReceiveData(STEP_UART);

        switch (rx_idx)
        {
            case 0:
                if (byte == STEP_UART_FRAME_HEAD)
                    rx_buf[rx_idx++] = byte;
                /* 不是帧头则忽略，保持 rx_idx=0 */
                break;

            case 1:
                rx_buf[rx_idx++] = byte;  /* CMD */
                break;

            case 2:
                rx_buf[rx_idx++] = byte;  /* DATA */
                break;

            case 3:
                if (byte == STEP_UART_FRAME_TAIL)
                {
                    step_uart_rx_cmd  = rx_buf[1];
                    step_uart_rx_data = rx_buf[2];
                    step_uart_rx_ready = 1;
                }
                /* 帧尾不匹配 → 整帧丢弃 */
                rx_idx = 0;
                break;
        }
    }
}
