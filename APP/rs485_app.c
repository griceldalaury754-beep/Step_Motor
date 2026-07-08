/*
 * rs485_app.c
 *
 *  Created on: 2026年6月19日
 *      Author: 张佳乐
 *
 *  功能: RS485 上位机监控 — 主动上报 + 控制指令处理
 *
 *  自动上报 (变化立即发 + 每 500ms 心跳):
 *    AA 20 [floor] 55     楼层
 *    AA 21 [0/1] 55       有人/无人
 *    AA 22 [0/1] 55       门状态
 *    AA 23 [status] 55    综合状态
 *
 *  控制指令: 0x01~0x12 (去楼层/开关门/灯/风扇/急停/查询)
 */

#include "rs485_app.h"
#include "step_motor_app.h"   // Motor_GoToFloor, Motor_EmergencyStop, Motor_GetCurrentFloor, Motor_IsMoving
#include "ceshi_app.h"        // Door_Open, Door_Close, Door_IsClosed
#include "mpu6050_app.h"      // g_vibration_intensity, g_vibration_alarm
#include "hx711_app.h"        // g_HX711
#include "radar_uart_app.h"   // g_radar_app
#include "led.h"              // LED_ON, LED_OFF, LED_PORT, LED_PIN
#include "relay.h"            // RELAY_ON, RELAY_OFF
#include <stdio.h>

/* ── 直接读 GPIO 硬件状态 (不管谁开的灯/风扇, 硬件不说谎) ─────── */
#define LED_IS_ON()   (GPIO_ReadOutputDataBit(LED_PORT, LED_PIN) != Bit_RESET)
#define FAN_IS_ON()   (GPIO_ReadOutputDataBit(RELAY_PORT, RELAY_PIN) != Bit_RESET)  // 高电平触发

/* ── 接收状态机 ──────────────────────────────────────────────── */
static uint8_t rx_buf[4];
static uint8_t rx_idx = 0;
static uint8_t rx_frame_ready = 0;
static uint8_t rx_cmd  = 0;
static uint8_t rx_data = 0;

/* ── 自动上报：上次状态 (用于变化检测) ──────────────────────── */
static uint8_t  last_floor    = 0;
static uint8_t  last_presence = 0xFF;  // 初始无效值，确保首次上报
static uint8_t  last_door     = 0xFF;
static uint8_t  last_moving   = 0xFF;
static uint8_t  last_vib_alarm = 0xFF;
static uint32_t last_report_ms = 0;

#define AUTO_REPORT_MS  500   // 心跳间隔 500ms

/* ── LED/风扇 直接硬件操作 ──────────────────────────────────── */
#define Light_On()   LED_ON()
#define Light_Off()  LED_OFF()
#define Fan_On()     RELAY_ON()
#define Fan_Off()    RELAY_OFF()

/* ── RS485 发送 ──────────────────────────────────────────────── */
void RS485_SendFrame(uint8_t cmd, uint8_t data)
{
    uint8_t frame[4] = {RS485_FRAME_HEAD, cmd, data, RS485_FRAME_TAIL};
    RS485_SendData(frame, 4);  // 4 bytes in one RS485 TX burst
}

/**
 * @brief 发送告警到 RS485 上位机
 * @param type  0x01=超重  0x02=振动  0x03=PA1紧急
 */
void RS485_SendAlarm(uint8_t type)
{
    RS485_SendFrame(RS485_RPT_ALARM, type);
}

/* ── 初始化 ──────────────────────────────────────────────────── */
void RS485_App_Init(void)
{
    BSP_USART1_Init(115200);
    RS485_EnableRxIT();

    printf("[RS485] OK. Auto-report every %dms, waiting commands...\r\n", AUTO_REPORT_MS);
}

/* ── 主动上报：检测变化并立即发送 ────────────────────────────── */
static void RS485_AutoReport(void)
{
    uint8_t floor     = Motor_GetCurrentFloor();
    uint8_t presence  = g_radar_app.is_someone_present;
    uint8_t door      = Door_IsClosed();
    uint8_t moving    = Motor_IsMoving();
    uint8_t vib_alarm = g_vibration_alarm;
    uint8_t changed   = 0;  // 跟踪是否有任何变化

    /* ─── 超重检测 (>3000g) + RS485 告警 ─── */
    {
        static uint8_t last_overload = 0;
        uint8_t overload = (g_HX711.CurrentWeight > 3000) ? 1 : 0;
        if (overload && !last_overload) {
            RS485_SendAlarm(0x01);  // 超重告警 → RS485上位机
        }
        last_overload = overload;
    }

    /* ─── 变化立即上报 ─── */
    if (floor != last_floor) {
        RS485_SendFrame(RS485_RPT_FLOOR, floor);
        last_floor = floor;
        changed = 1;
    }
    if (presence != last_presence) {
        RS485_SendFrame(RS485_RPT_PRESENCE, presence);
        last_presence = presence;
        changed = 1;
    }
    if (door != last_door) {
        RS485_SendFrame(RS485_RPT_DOOR, door);
        last_door = door;
        changed = 1;
    }

    /* ─── 综合状态变化上报 ─── */
    uint8_t sys_status = (moving      ? 0x80 : 0x00)
                       | (LED_IS_ON()   ? 0x40 : 0x00)
                       | (FAN_IS_ON() ? 0x20 : 0x00)
                       | (vib_alarm   ? 0x01 : 0x00);

    if (moving != last_moving || vib_alarm != last_vib_alarm) {
        RS485_SendFrame(RS485_RPT_SYS_STATUS, sys_status);
        last_moving    = moving;
        last_vib_alarm = vib_alarm;
        changed = 1;
    }

    /* ─── 状态变化时打印日志 ─── */
    if (changed) {
        printf("[RS485 ↑] %d楼 %s %s %s 振动=%d\r\n",
               floor,
               presence ? "有人" : "无人",
               door    ? "门关" : "门开",
               moving  ? "运行中" : "停止",
               g_vibration_intensity);
    }
}

/* ── 主任务 (调度器每 10ms 调用) ─────────────────────────────── */
void RS485_App_Process(void)
{
    uint8_t byte;

    /* ═══════ 1. 接收字节 → 状态机拼帧 ═══════ */
    while (RS485_ReadByte(&byte))
    {
        switch (rx_idx)
        {
            case 0:
                if (byte == RS485_FRAME_HEAD)
                    rx_buf[rx_idx++] = byte;
                break;
            case 1:
                rx_buf[rx_idx++] = byte;  /* CMD */
                break;
            case 2:
                rx_buf[rx_idx++] = byte;  /* DATA */
                break;
            case 3:
                if (byte == RS485_FRAME_TAIL)
                {
                    rx_cmd  = rx_buf[1];
                    rx_data = rx_buf[2];
                    rx_frame_ready = 1;
                }
                rx_idx = 0;
                break;
        }
    }

    /* ═══════ 2. 处理完整帧 ═══════ */
    if (rx_frame_ready)
    {
        rx_frame_ready = 0;
        printf("[RS485 RX] CMD=0x%02X\r\n", rx_cmd);

        switch (rx_cmd)
        {
            /* 去楼层 1~4 */
            case RS485_CMD_FLOOR_1:
            case RS485_CMD_FLOOR_2:
            case RS485_CMD_FLOOR_3:
                Motor_GoToFloor(rx_cmd);
                break;

            /* 查询楼层 */
            case RS485_CMD_QUERY:
                RS485_SendFrame(RS485_CMD_QUERY, Motor_GetCurrentFloor());
                break;

            /* 开门 */
            case RS485_CMD_DOOR_OPEN:
                Door_Open();
                break;

            /* 关门 */
            case RS485_CMD_DOOR_CLOSE:
                Door_Close();
                break;

            /* 查询状态 */
            case RS485_CMD_STATUS:
                {
                    uint8_t f = Motor_GetCurrentFloor();
                    uint8_t m = Motor_IsMoving() ? 0x01 : 0x00;
                    RS485_SendFrame(RS485_CMD_STATUS, f);
                    RS485_SendByte(m);
                    RS485_SendByte(LED_IS_ON());
                    RS485_SendByte(FAN_IS_ON());
                }
                break;

            /* 开灯 */
            case RS485_CMD_LIGHT_ON:
                Light_On();
                printf("[RS485] 灯 → 开\r\n");
                break;

            /* 关灯 */
            case RS485_CMD_LIGHT_OFF:
                Light_Off();
                printf("[RS485] 灯 → 关\r\n");
                break;

            /* 开风扇 */
            case RS485_CMD_FAN_ON:
                Fan_On();
                printf("[RS485] 风扇 → 开\r\n");
                break;

            /* 关风扇 */
            case RS485_CMD_FAN_OFF:
                Fan_Off();
                printf("[RS485] 风扇 → 关\r\n");
                break;

            /* 紧急停止 */
            case RS485_CMD_EMG_STOP:
                Motor_EmergencyStop();
                printf("[RS485] ⚠ 紧急停止!\r\n");
                break;

            /* 查询是否有人 */
            case RS485_CMD_QUERY_PRES:
                RS485_SendFrame(RS485_CMD_QUERY_PRES,
                    g_radar_app.is_someone_present ? 0x01 : 0x00);
                break;

            /* 查询振动 */
            case RS485_CMD_QUERY_VIB:
                {
                    uint16_t v = g_vibration_intensity;
                    RS485_SendFrame(RS485_CMD_QUERY_VIB, (uint8_t)(v >> 8));
                    RS485_SendByte((uint8_t)(v & 0xFF));
                }
                break;

            /* 查询载重 */
            case RS485_CMD_QUERY_WGT:
                {
                    int32_t w = g_HX711.CurrentWeight;
                    if (w < 0) w = 0;
                    RS485_SendFrame(RS485_CMD_QUERY_WGT, (uint8_t)(w >> 8));
                    RS485_SendByte((uint8_t)(w & 0xFF));
                }
                break;

            /* 查询门状态 */
            case RS485_CMD_QUERY_DOOR:
                RS485_SendFrame(RS485_CMD_QUERY_DOOR,
                    Door_IsClosed() ? 0x01 : 0x00);
                break;

            /* 一键查询全部 (printf 文本输出) */
            case RS485_CMD_QUERY_ALL:
                printf("══════ 电梯状态 ══════\r\n");
                printf("  楼层: %d / 3\r\n", Motor_GetCurrentFloor());
                printf("  状态: %s\r\n", Motor_IsMoving() ? "运行中" : "停止");
                printf("  门:   %s\r\n", Door_IsClosed() ? "已关" : "未关");
                printf("  有人: %s\r\n", g_radar_app.is_someone_present ? "是" : "否");
                printf("  灯光: %s\r\n", LED_IS_ON() ? "开" : "关");
                printf("  风扇: %s\r\n", FAN_IS_ON() ? "开" : "关");
                printf("  振动: %d (%s)\r\n", g_vibration_intensity,
                       g_vibration_alarm ? "⚠异常" : "正常");
                printf("  载重: %ld g\r\n", g_HX711.CurrentWeight);
                printf("══════════════════════\r\n");
                break;

            default:
                printf("[RS485] 未知命令: 0x%02X\r\n", rx_cmd);
                break;
        }
    }

    /* ═══════ 3. 自动上报 (变化 + 周期心跳) ═══════ */
    RS485_AutoReport();

    // 周期心跳: 每 500ms 强制发送一次全部状态
    if (System_Tick_Ms - last_report_ms >= AUTO_REPORT_MS)
    {
        last_report_ms = System_Tick_Ms;

        uint8_t floor    = Motor_GetCurrentFloor();
        uint8_t presence = g_radar_app.is_someone_present;
        uint8_t door     = Door_IsClosed();
        uint8_t moving   = Motor_IsMoving();
        uint8_t sys_status = (moving      ? 0x80 : 0x00)
                           | (LED_IS_ON()   ? 0x40 : 0x00)
                           | (FAN_IS_ON() ? 0x20 : 0x00)
                           | (g_vibration_alarm ? 0x01 : 0x00);

        // 4 帧合并为一次 RS485 发送 (单次 DE 翻转, 原子传输)
        uint8_t beat[16] = {
            RS485_FRAME_HEAD, RS485_RPT_FLOOR,      floor,      RS485_FRAME_TAIL,
            RS485_FRAME_HEAD, RS485_RPT_PRESENCE,   presence,   RS485_FRAME_TAIL,
            RS485_FRAME_HEAD, RS485_RPT_DOOR,       door,       RS485_FRAME_TAIL,
            RS485_FRAME_HEAD, RS485_RPT_SYS_STATUS, sys_status, RS485_FRAME_TAIL,
        };
        RS485_SendData(beat, 16);
    }
}
