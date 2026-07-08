/*
 * ceshi.h — 28BYJ-48 门控步进电机驱动头文件
 */

#ifndef DRIVER_CESHI_H_
#define DRIVER_CESHI_H_

#include "bsp_system.h"

#define DOOR_MOTOR_PORT   GPIOA
#define DOOR_MOTOR_PINS   (GPIO_Pin_4 | GPIO_Pin_5 | GPIO_Pin_6 | GPIO_Pin_7)

void Door_Motor_Init(void);
void Door_Motor_SetPhase(uint8_t phase);
void Door_Motor_Off(void);

#endif /* DRIVER_CESHI_H_ */
