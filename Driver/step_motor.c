/*
 * step_motor.c
 *
 *  Created on: 2026年5月24日
 *      Author: 张佳奇
 */

#include "step_motor.h"

void Motor_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD, ENABLE);

    GPIO_InitStructure.GPIO_Pin = PIN_STEP | PIN_DIR;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(PORT_MOTOR, &GPIO_InitStructure);

    GPIO_WriteBit(PORT_MOTOR, PIN_STEP, Bit_RESET);
    GPIO_WriteBit(PORT_MOTOR, PIN_DIR, Bit_RESET);
}

void Motor_SetDir(uint8_t dir)
{
    GPIO_WriteBit(PORT_MOTOR, PIN_DIR, dir ? Bit_SET : Bit_RESET);
}

void Motor_StepPulse(void)
{
    GPIO_WriteBit(PORT_MOTOR, PIN_STEP, Bit_SET);
    Delay_Us(200);
    GPIO_WriteBit(PORT_MOTOR, PIN_STEP, Bit_RESET);
    Delay_Us(200);
}
