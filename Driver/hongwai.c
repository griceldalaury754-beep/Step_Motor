#include "hongwai.h"
/*
 * hongwai.c
 *
 *  Created on: 2026年5月23日
 *      Author: 张佳奇
 */
void BSP_Sensor_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};

    // 开启 GPIOD 时钟
    RCC_APB2PeriphClockCmd(SENSOR_RCC_CLOCK, ENABLE);

    // 同时配置左右两个引脚为上拉输入
    GPIO_InitStructure.GPIO_Pin   = SENSOR_PIN_L | SENSOR_PIN_R;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPU;
    GPIO_Init(SENSOR_GPIO, &GPIO_InitStructure);
}

/**
 * @brief 读取传感器实时状态 (综合判断)
 * @return 1: 触发防夹 (任意一侧被遮挡) | 0: 安全 (均未被遮挡)
 */
uint8_t BSP_Sensor_IsTriggered(void)
{
    // 只要有任意一个输出低电平(0)，就说明被遮挡了
    if (GPIO_ReadInputDataBit(SENSOR_GPIO, SENSOR_PIN_L) == 0 ||
        GPIO_ReadInputDataBit(SENSOR_GPIO, SENSOR_PIN_R) == 0)
    {
        return 1; // 触发报警
    }
    return 0;     // 安全
}

