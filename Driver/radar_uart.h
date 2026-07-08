/*
 * radar_uart.h
 *
 *  Created on: 2026年6月17日
 *      Author: 张佳奇
 */

#ifndef DRIVER_RADAR_UART_H_
#define DRIVER_RADAR_UART_H_

#include "bsp_system.h"

extern uint8_t  g_radar_frame_ready;
extern uint8_t  g_radar_state;
extern uint16_t g_radar_distance;

void Radar_UART_Init(void);

#endif /* DRIVER_RADAR_UART_H_ */
