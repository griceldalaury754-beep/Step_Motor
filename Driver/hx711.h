/*
 * hx711.h
 *
 *  Created on: 2026��6��10��
 *      Author: �ż���
 */

#ifndef DRIVER_HX711_H_
#define DRIVER_HX711_H_
#include "bsp_system.h"

// ���飺PD8 ��Ϊ DATA��PD9 ��Ϊ SCK (���߷��㣬��������)
// ���飺PD8 ��Ϊ DATA��PD9 ��Ϊ SCK
#define HX711_DATA_PIN      GPIO_Pin_9
#define HX711_DATA_PORT     GPIOD
#define HX711_DATA_RCC      RCC_APB2Periph_GPIOD

#define HX711_SCK_PIN       GPIO_Pin_8
#define HX711_SCK_PORT      GPIOD
#define HX711_SCK_RCC       RCC_APB2Periph_GPIOD

// ����λ��������Ĵ�������
#define HX711_SCK_H         GPIO_SetBits(HX711_SCK_PORT, HX711_SCK_PIN)
#define HX711_SCK_L         GPIO_ResetBits(HX711_SCK_PORT, HX711_SCK_PIN)
#define HX711_DATA_READ     GPIO_ReadInputDataBit(HX711_DATA_PORT, HX711_DATA_PIN)

void HX711_Init(void);
uint32_t HX711_ReadRaw(void);


#endif /* DRIVER_HX711_H_ */
