/*
 * ceshi_usart.h
 *
 *  Created on: 2026年5月22日
 *      Author: 张佳乐
 *
 *  功能: USART1 RS485 双向通信声明 (TX: PA9, RX: PA10, DE/RE: PB11)
 *
 *  使用示例:
 *    // 接收
 *    if (RS485_RxAvailable()) {
 *        uint8_t byte;
 *        while (RS485_ReadByte(&byte))
 *            Process(byte);
 *    }
 *    // 发送
 *    RS485_SendData(buf, len);
 */

#ifndef DRIVER_CESHI_USART_H_
#define DRIVER_CESHI_USART_H_
#include "bsp_system.h"
#include <stdio.h> // printf 需要的头文件

/* ── RS485 环形缓冲区大小 (必须是 2 的幂) ──────────────────── */
#define RS485_RX_BUF_SIZE   256

/* ── USART1 初始化 ──────────────────────────────────────────── */
void BSP_USART1_Init(uint32_t baudrate);   // 初始化 (默认仅发送，接收中断不开启)
void RS485_EnableRxIT(void);               // 按需开启接收中断 + NVIC 配置

/* ── RS485 方向控制 ─────────────────────────────────────────── */
void RS485_SetTxMode(void);   // 切换到发送模式 (DE=1)
void RS485_SetRxMode(void);   // 切换到接收模式 (DE=0)

/* ── RS485 发送 (带 DE 自动控制) ────────────────────────────── */
void RS485_SendByte(uint8_t data);
void RS485_SendData(uint8_t *data, uint16_t len);

/* ── RS485 接收 (环形缓冲区) ────────────────────────────────── */
uint16_t RS485_RxAvailable(void);        // 可读字节数
uint8_t  RS485_ReadByte(uint8_t *data);  // 读取一个字节, 返回 1=成功 0=空
void     RS485_FlushRx(void);            // 清空接收缓冲区

#endif /* DRIVER_CESHI_USART_H_ */
