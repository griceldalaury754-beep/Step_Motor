/*
 * rs485_app.h
 *
 *  Created on: 2026年6月19日
 *      Author: 张佳乐
 *
 *  功能: RS485 上位机监控 — 主动上报 + 控制指令
 *
 *  ═══════════ 自动上报帧 (MCU → 上位机, 变化立即发 + 每 500ms 心跳) ═══════════
 *    AA 20 [floor] 55    楼层上报 (1~4)
 *    AA 21 [0/1] 55      有人/无人上报 (1=有人, 0=无人)
 *    AA 22 [0/1] 55      门状态上报 (1=已关, 0=未关)
 *    AA 23 [status] 55   综合状态 (bit7=运动中 bit6=灯 bit5=风扇 bit0=振动报警)
 *
 *  ═══════════ 控制指令 (上位机 → MCU) ═══════════
 *    0x01~0x04  去 1~4 楼     AA 0x 00 55
 *    0x05       查询楼层       AA 05 00 55  → AA 05 [楼层] 55
 *    0x06       开门           AA 06 00 55
 *    0x07       关门           AA 07 00 55
 *    0x08       查询状态       AA 08 00 55  → AA 08 [楼层] 55 + [运动中] + [灯] + [风扇]
 *    0x09       开灯           AA 09 00 55
 *    0x0A       关灯           AA 0A 00 55
 *    0x0B       开风扇         AA 0B 00 55
 *    0x0C       关风扇         AA 0C 00 55
 *    0x0D       紧急停止       AA 0D 00 55
 *    0x0E       查询是否有人   AA 0E 00 55  → AA 0E [0/1] 55
 *    0x0F       查询振动       AA 0F 00 55  → AA 0F [H] 55 + [L]
 *    0x10       查询载重       AA 10 00 55  → AA 10 [H] 55 + [L]
 *    0x11       查询门状态     AA 11 00 55  → AA 11 [0/1] 55
 *    0x12       一键查询全部   AA 12 00 55  → printf 文本输出全部状态
 */

#ifndef DRIVER_RS485_APP_H_
#define DRIVER_RS485_APP_H_

#include "bsp_system.h"
#include "ceshi_usart.h"

/* ── 协议常量 ────────────────────────────────────────────────── */
#define RS485_FRAME_HEAD    0xAA
#define RS485_FRAME_TAIL    0x55

/* ── 命令字 ──────────────────────────────────────────────────── */
#define RS485_CMD_FLOOR_1    0x01
#define RS485_CMD_FLOOR_2    0x02
#define RS485_CMD_FLOOR_3    0x03
#define RS485_CMD_FLOOR_4    0x04
#define RS485_CMD_QUERY      0x05
#define RS485_CMD_DOOR_OPEN  0x06
#define RS485_CMD_DOOR_CLOSE 0x07
#define RS485_CMD_STATUS     0x08
#define RS485_CMD_LIGHT_ON   0x09
#define RS485_CMD_LIGHT_OFF  0x0A
#define RS485_CMD_FAN_ON     0x0B
#define RS485_CMD_FAN_OFF    0x0C
#define RS485_CMD_EMG_STOP   0x0D
#define RS485_CMD_QUERY_PRES 0x0E
#define RS485_CMD_QUERY_VIB  0x0F
#define RS485_CMD_QUERY_WGT  0x10
#define RS485_CMD_QUERY_DOOR 0x11
#define RS485_CMD_QUERY_ALL  0x12

/* ── 主动上报帧命令字 ────────────────────────────────────────── */
#define RS485_RPT_FLOOR      0x20   // 楼层上报
#define RS485_RPT_PRESENCE   0x21   // 有人/无人上报
#define RS485_RPT_DOOR       0x22   // 门状态上报
#define RS485_RPT_SYS_STATUS 0x23   // 综合状态上报
#define RS485_RPT_ALARM      0x24   // 告警上报 (DATA: 0x01=超重 0x02=振动 0x03=PA1紧急)

/* ── API ─────────────────────────────────────────────────────── */
void RS485_App_Init(void);
void RS485_App_Process(void);
void RS485_SendFrame(uint8_t cmd, uint8_t data);
void RS485_SendAlarm(uint8_t type);   /* 0x01=超重 0x02=振动 0x03=PA1紧急 */

#endif /* DRIVER_RS485_APP_H_ */
