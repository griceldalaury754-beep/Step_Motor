/*
 * ceshi.c — 28BYJ-48 门控步进电机底层驱动 (ULN2003)
 *
 *  PA4=IN1  PA5=IN2  PA6=IN3  PA7=IN4
 *  8步半拍序列，BSRR 原子写入
 */

#include "ceshi.h"

/* 8步半拍序列 (PA7 PA6 PA5 PA4) */
static const uint16_t half_step_seq[8] = {
    0x0010,  /* Step 0: IN1                */
    0x0030,  /* Step 1: IN1 + IN2          */
    0x0020,  /* Step 2: IN2                */
    0x0060,  /* Step 3: IN2 + IN3          */
    0x0040,  /* Step 4: IN3                */
    0x00C0,  /* Step 5: IN3 + IN4          */
    0x0080,  /* Step 6: IN4                */
    0x0090,  /* Step 7: IN4 + IN1          */
};

void Door_Motor_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = DOOR_MOTOR_PINS;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DOOR_MOTOR_PORT, &GPIO_InitStructure);

    Door_Motor_Off();
}

/**
 * @brief 输出一个半拍相位 (0~7)
 *        用 BSRR 原子写入，避免中间态毛刺
 */
void Door_Motor_SetPhase(uint8_t phase)
{
    uint16_t pins = half_step_seq[phase & 0x07];
    DOOR_MOTOR_PORT->BSHR = pins | ((uint32_t)(DOOR_MOTOR_PINS & ~pins) << 16);
}

void Door_Motor_Off(void)
{
    DOOR_MOTOR_PORT->BSHR = ((uint32_t)DOOR_MOTOR_PINS) << 16;
}
