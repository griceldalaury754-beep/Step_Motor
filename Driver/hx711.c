/*
 * hx711.c
 *
 *  Created on: 2026年6月10日
 *      Author: 张佳奇
 */

#include "hx711.h"

void HX711_Init(void) {
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(HX711_DATA_RCC | HX711_SCK_RCC, ENABLE);

    // SCK 推挽输出
    GPIO_InitStructure.GPIO_Pin = HX711_SCK_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(HX711_SCK_PORT, &GPIO_InitStructure);

    // DATA 浮空输入
    GPIO_InitStructure.GPIO_Pin = HX711_DATA_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(HX711_DATA_PORT, &GPIO_InitStructure);

    HX711_SCK_L; // 初始状态时钟线拉低
}

/**
 * @brief 读取一次24位原始值
 * @return 24位无符号原始数据
 */
uint32_t HX711_ReadRaw(void) {
    uint32_t count;
    uint8_t i;
    HX711_SCK_L;
    count = 0;
    uint16_t timeout = 10000;
    while(HX711_DATA_READ && timeout--) {
        Delay_Us(1);
    }
    for(i=0; i<24; i++) {
        HX711_SCK_H;
        count = count << 1;
        Delay_Us(1);
        HX711_SCK_L;
        if(HX711_DATA_READ) count++;
        Delay_Us(1);
    }
    // 第25个脉冲，选择增益128 (通道A)
    HX711_SCK_H;
    count = count ^ 0x800000; // 偏移二进制转补码
    Delay_Us(1);
    HX711_SCK_L;
    Delay_Us(1);
    return count;
}
