/*
 * step_uart_app.h — UART4 驱动层头文件 (PC10=TX, PC11=RX)
 *
 *  Created on: 2026年6月19日
 *      Author: 张佳奇
 */

#ifndef DRIVER_STEP_UART_H_
#define DRIVER_STEP_UART_H_

#include "bsp_system.h"

/* UART4 引脚: PC10=TX, PC11=RX (默认映射，无需重映射) */
#define STEP_UART             UART4
#define STEP_UART_RCC         RCC_APB1Periph_UART4
#define STEP_UART_BAUDRATE    9600

#define STEP_UART_TX_PORT     GPIOC
#define STEP_UART_TX_PIN      GPIO_Pin_10
#define STEP_UART_RX_PORT     GPIOC
#define STEP_UART_RX_PIN      GPIO_Pin_11

/* 协议常量 */
#define STEP_UART_FRAME_HEAD  0xAA  // 帧头
#define STEP_UART_FRAME_TAIL  0x55  // 帧尾
#define STEP_UART_RX_BUF_SIZE 16

/* 命令字 */
#define CMD_GO_FLOOR_1        0x01  // 去 1 楼
#define CMD_GO_FLOOR_2        0x02  // 去 2 楼
#define CMD_GO_FLOOR_3        0x03  // 去 3 楼
#define CMD_STOP              0x04  // 停止电机 (光电开关触发)
#define CMD_QUERY_FLOOR       0x05  // 查询当前楼层
#define CMD_DOOR_OPEN         0x06  // 开门
#define CMD_DOOR_CLOSE        0x07  // 关门
#define CMD_QUERY_STATUS      0x08  // 查询状态
#define CMD_REPORT_ALL        0x09  // 全量状态上报 (发给 CH32_STEP)
#define CMD_SET_FLOOR         0x0A  // 上电设置当前楼层 (CH32_STEP → MOTOR)
#define CMD_BTN_REQ           0x0B  // 按键请求楼层 (MOTOR → CH32_STEP)
#define CMD_ALARM             0x0C  // 紧急报警 PA1 (MOTOR → CH32_STEP)
#define CMD_FAN_ON           0x0D  // 开风扇 (CH32_STEP → MOTOR)
#define CMD_FAN_OFF          0x0E  // 关风扇 (CH32_STEP → MOTOR)
#define CMD_IR_BLOCK         0x0F  // 红外防夹触发 (MOTOR → CH32_STEP)

/* 状态上报数据包字节偏移 (12字节固定帧) */
#define REPORT_LIGHT_IDX      2     // 灯光
#define REPORT_FAN_IDX        3     // 风扇
#define REPORT_CUR_FLOOR_IDX  4     // 当前楼层
#define REPORT_RUNNING_IDX    5     // 运行状态
#define REPORT_TARGET_IDX     6     // 目标楼层
#define REPORT_WEIGHT_H_IDX   7     // 重量高字节
#define REPORT_WEIGHT_L_IDX   8     // 重量低字节
#define REPORT_VIBE_H_IDX     9     // 振动高字节
#define REPORT_VIBE_L_IDX     10    // 振动低字节

/* 全局变量 */
extern uint8_t step_uart_rx_ready;   // 一帧接收完成标志
extern uint8_t step_uart_rx_cmd;     // 接收到的命令
extern uint8_t step_uart_rx_data;    // 接收到的数据

void Step_UART_Init(void);
void Step_UART_SendByte(uint8_t data);
void Step_UART_SendFrame(uint8_t cmd, uint8_t data);
void Step_UART_SendBuf(uint8_t *buf, uint16_t len);
void Step_UART_SendString(const char *str);
void Step_UART_SendStatusReport(void);

#endif /* DRIVER_STEP_UART_H_ */
