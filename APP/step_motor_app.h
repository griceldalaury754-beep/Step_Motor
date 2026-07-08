/*
 * step_motor_app.h
 *
 *  Created on: 2026年5月24日
 *      Author: 张佳奇
 */

#ifndef APP_STEP_MOTOR_APP_H_
#define APP_STEP_MOTOR_APP_H_

#include "bsp_system.h"

#define FLOOR_COUNT      3
#define REVS_PER_FLOOR   8                                     /* 一层楼大致圈数 */
#define FLOOR_SAFETY_MULT 3.0f                                  /* 安全系数 */
#define SAFETY_STEPS_FOR(dist)  ((uint32_t)((dist) * STEPS_PER_REV * REVS_PER_FLOOR * FLOOR_SAFETY_MULT))

void Motor_GoToFloor(uint8_t floor);
void Motor_Arrive(uint8_t floor);        /* 光电开关触发: 停电机+开门，floor=传感器确认的楼层 */
void Motor_SetCurrentFloor(uint8_t floor); /* 上电时设置当前楼层 (不移动) */
void Motor_EmergencyStop(void);    // 紧急停止
void Motor_StartupSpin5Revs(void);
void Motor_Task(void);
uint8_t Motor_GetCurrentFloor(void);
uint8_t Motor_IsMoving(void);
uint8_t Motor_GetTargetFloor(void);

#endif /* APP_STEP_MOTOR_APP_H_ */
