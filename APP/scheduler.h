/*
 * scheduler.h
 *
 *  Created on: 2026年4月24日
 *      Author: 张佳奇
 */

#ifndef APP_SCHEDULER_H_
#define APP_SCHEDULER_H_
#include "bsp_system.h"
uint32_t HAL_GetTick(void);
void scheduler_init(void);
void scheduler_run(void);
void Tick_Timer_Init(void);
#endif /* APP_SCHEDULER_H_ */
