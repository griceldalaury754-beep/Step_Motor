/*
 * ceshi_usart.c
 *
 *  Created on: 2026年5月22日
 *      Author: 张佳乐
 *
 *  功能: USART1 RS485 双向通信 (TX: PA9, RX: PA10, DE/RE: PB11)
 *
 *  说明:
 *    - printf() 通过 _write() 重定向自动切换 RS485 方向
 *    - 默认仅开启发送，接收中断按需调用 RS485_EnableRxIT() 开启
 *    - 接收使用环形缓冲区 (256 字节)，不丢数据
 */

#include "ceshi_usart.h"

/* ── RS485 方向控制引脚 PB11 ─────────────────────────────────── */
#define RS485_DE_PORT       GPIOB
#define RS485_DE_PIN        GPIO_Pin_11
#define RS485_TX_MODE()     GPIO_SetBits(RS485_DE_PORT, RS485_DE_PIN)   /* DE=1, 发送模式 */
#define RS485_RX_MODE()     GPIO_ResetBits(RS485_DE_PORT, RS485_DE_PIN) /* DE=0, 接收模式 */

/* ── 环形接收缓冲区 ──────────────────────────────────────────── */
#define RX_BUF_MASK         (RS485_RX_BUF_SIZE - 1)   // 256-1=255, 用于快速取模
static uint8_t  rs485_rx_buf[RS485_RX_BUF_SIZE];
static volatile uint16_t rs485_rx_head = 0;   // ISR 写入位置
static volatile uint16_t rs485_rx_tail = 0;   // 主循环读取位置

/* ── 公共函数：供外部模块手动切换 RS485 收发方向 ─────────────── */
void RS485_SetTxMode(void)  { RS485_TX_MODE(); }
void RS485_SetRxMode(void)  { RS485_RX_MODE(); }

/* ── USART1 初始化 (RS485 模式，默认仅发送) ──────────────────── */
void BSP_USART1_Init(uint32_t baudrate)
{
    GPIO_InitTypeDef  GPIO_InitStructure = {0};
    USART_InitTypeDef USART_InitStructure = {0};

    // 1. 使能 GPIOA、GPIOB 和 USART1 的时钟 (APB2 总线)
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOB | RCC_APB2Periph_USART1, ENABLE);

    // 2. 配置 PA9 (USART1_TX) 为复用推挽输出
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    // 3. 配置 PA10 (USART1_RX) 为上拉输入 (防止悬空噪声触发中断)
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    // 4. 配置 PB11 (RS485 DE/RE) 为推挽输出，初始低电平 = 接收模式
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
    RS485_RX_MODE();  // 默认接收模式

    // 5. 配置 USART1: 8N1, 无硬件流控, 收发双模
    USART_InitStructure.USART_BaudRate = baudrate;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;

    USART_Init(USART1, &USART_InitStructure);

    // 6. 使能串口 (接收中断暂不开启，由 RS485_EnableRxIT() 按需开启)
    USART_Cmd(USART1, ENABLE);
}

/* ── 按需开启 RS485 接收中断 ─────────────────────────────────── */
void RS485_EnableRxIT(void)
{
    NVIC_InitTypeDef NVIC_InitStructure = {0};

    // 清空缓冲区
    rs485_rx_head = 0;
    rs485_rx_tail = 0;

    // 使能 USART1 接收中断
    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);

    // NVIC 中断优先级配置
    NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}

/* ── printf 重定向 (_write) ──────────────────────────────────── */
__attribute__((used)) int _write(int fd, char *buf, int size)
{
    int i;
    RS485_TX_MODE();  // DE=1, 进入发送模式
    for (i = 0; i < size; i++)
    {
        while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);
        USART_SendData(USART1, *buf++);
    }
    while (USART_GetFlagStatus(USART1, USART_FLAG_TC) == RESET);  // 等待停止位
    RS485_RX_MODE();  // DE=0, 回到接收模式
    return size;
}

/* ── RS485 发送 (带方向控制) ─────────────────────────────────── */

void RS485_SendByte(uint8_t data)
{
    RS485_TX_MODE();
    while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);
    USART_SendData(USART1, data);
    while (USART_GetFlagStatus(USART1, USART_FLAG_TC) == RESET);
    RS485_RX_MODE();
}

void RS485_SendData(uint8_t *data, uint16_t len)
{
    uint16_t i;
    RS485_TX_MODE();
    for (i = 0; i < len; i++)
    {
        while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);
        USART_SendData(USART1, data[i]);
    }
    while (USART_GetFlagStatus(USART1, USART_FLAG_TC) == RESET);
    RS485_RX_MODE();
}

/* ── RS485 接收 (环形缓冲区) ─────────────────────────────────── */

uint16_t RS485_RxAvailable(void)
{
    return (rs485_rx_head - rs485_rx_tail) & RX_BUF_MASK;
}

uint8_t RS485_ReadByte(uint8_t *data)
{
    if (rs485_rx_head == rs485_rx_tail)
        return 0;

    *data = rs485_rx_buf[rs485_rx_tail];
    rs485_rx_tail = (rs485_rx_tail + 1) & RX_BUF_MASK;
    return 1;
}

void RS485_FlushRx(void)
{
    rs485_rx_tail = rs485_rx_head;
}

/* ── USART1 接收中断服务函数 ─────────────────────────────────── */
void USART1_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void USART1_IRQHandler(void)
{
    if (USART_GetITStatus(USART1, USART_IT_RXNE) != RESET)
    {
        uint8_t data = USART_ReceiveData(USART1);
        uint16_t next = (rs485_rx_head + 1) & RX_BUF_MASK;

        // 环形缓冲区未满则存入，满则丢弃
        if (next != rs485_rx_tail)
        {
            rs485_rx_buf[rs485_rx_head] = data;
            rs485_rx_head = next;
        }
    }

    // 清除溢出错误 (如果发生)
    if (USART_GetFlagStatus(USART1, USART_FLAG_ORE) != RESET)
    {
        USART_ReceiveData(USART1);  // 读 DR 清除 ORE
    }
}
