/*
 * step_motor.h
 *
 *  Created on: 2026年5月24日
 *      Author: 张佳奇
 */

#ifndef DRIVER_STEP_MOTOR_H_
#define DRIVER_STEP_MOTOR_H_

#include "bsp_system.h"

/* 步进电机引脚: PD4=STEP, PD3=DIR */
#define PIN_STEP      GPIO_Pin_4
#define PIN_DIR       GPIO_Pin_3
#define PORT_MOTOR    GPIOD

/* 4细分: 一圈 = 3200步 */
#define STEPS_PER_REV 3200

void Motor_Init(void);
void Motor_SetDir(uint8_t dir);
void Motor_StepPulse(void);

#endif /* DRIVER_STEP_MOTOR_H_ */
