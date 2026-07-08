/*
 * step_uart_app.c — UART4 应用层 (电梯串口指令解析)
 *
 *  Created on: 2026年6月19日
 *      Author: 张佳奇
 *
 *  协议格式 (4 字节定长帧):
 *    0xAA [CMD] [DATA] 0x55
 *
 *  命令列表:
 *    0x01~0x04  去 1~4 楼
 *    0x05       查询当前楼层  回复: 0xAA 0x05 [楼层] 0x55
 *    0x06       开门
 *    0x07       关门
 *    0x08       查询状态      回复: 0xAA 0x08 [楼层] [运动中?] 0x55
 */

#include "step_uart_app.h"
#include "step_uart.h"         /* Driver 层 */
#include "step_motor_app.h"
#include "ceshi_app.h"
#include "relay.h"
#include <stdio.h>

void Step_UART_App_Init(void)
{
    Step_UART_Init();
    Step_UART_SendString("[STEP UART] UART4 PC10/PC11 @ 115200 bps OK\r\n");
}

/**
 * @brief  UART4 指令处理任务 (每 10ms 由调度器轮询)
 * @note   收到完整帧后解析命令，执行电梯控制动作
 */
void Step_UART_App_Task(void)
{
    if (!step_uart_rx_ready) return;

    uint8_t cmd  = step_uart_rx_cmd;
    uint8_t data = step_uart_rx_data;
    step_uart_rx_ready = 0;  /* 清除标志 */

    /* 调试回发已关闭 — 无线半双工模式下 TX 期间无法收包，导致丢指令 */
    // {
    //     char buf[48];
    //     sprintf(buf, "[UART4 RX] CMD=0x%02X DATA=0x%02X\r\n", cmd, data);
    //     Step_UART_SendString(buf);
    // }

    switch (cmd)
    {
        /* ===== 去楼层 1~4 ===== */
        case CMD_GO_FLOOR_1:
        case CMD_GO_FLOOR_2:
        case CMD_GO_FLOOR_3:
            Motor_GoToFloor(cmd);  /* cmd 值恰好对应楼层 1~3 */
            break;

        /* ===== 查询当前楼层 ===== */
        case CMD_QUERY_FLOOR:
            Step_UART_SendFrame(CMD_QUERY_FLOOR, Motor_GetCurrentFloor());
            break;

        /* ===== 光电开关到站 (DATA=楼层号) ===== */
        case CMD_STOP:
            Motor_Arrive(data);
            break;

        /* ===== 上电设置当前楼层 (DATA=楼层号) ===== */
        case CMD_SET_FLOOR:
            Motor_SetCurrentFloor(data);
            break;

        /* ===== 开门 ===== */
        case CMD_DOOR_OPEN:
            Door_Open();
            break;

        /* ===== 关门 ===== */
        case CMD_DOOR_CLOSE:
            Door_Close();
            break;

        /* ===== 风扇 ===== */
        case CMD_FAN_ON:
            RELAY_ON();
            break;
        case CMD_FAN_OFF:
            RELAY_OFF();
            break;

        /* ===== 查询状态 ===== */
        case CMD_QUERY_STATUS:
            Step_UART_SendFrame(CMD_QUERY_STATUS, Motor_GetCurrentFloor());
            Step_UART_SendByte(Motor_IsMoving() ? 0x01 : 0x00);
            break;

        default:
            {
                char buf[32];
                sprintf(buf, "[UART4] Unknown CMD: 0x%02X\r\n", cmd);
                Step_UART_SendString(buf);
            }
            break;
    }
}

/**
 * @brief  全量状态上报任务 (每 500ms 由调度器调用)
 * @note   发送 12 字节状态包给 CH32_STEP 主控
 *         包含: 灯光/风扇/当前楼层/运行状态/目标楼层/重量/振动
 */
void Step_UART_Report_Task(void)
{
    Step_UART_SendStatusReport();
}
