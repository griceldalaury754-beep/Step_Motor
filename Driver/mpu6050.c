/*
 * mpu6050.c
 *
 *  Created on: 2026年6月12日
 *      Author: 张佳奇
 */

#include "mpu6050.h"

static void I2C_Start(void)
{
    GPIO_SetBits(MPU_PORT, MPU_SCL_PIN | MPU_SDA_PIN);
    Delay_Us(4);
    GPIO_ResetBits(MPU_PORT, MPU_SDA_PIN);
    Delay_Us(4);
    GPIO_ResetBits(MPU_PORT, MPU_SCL_PIN);
}

static void I2C_Stop(void)
{
    GPIO_ResetBits(MPU_PORT, MPU_SDA_PIN);
    GPIO_SetBits(MPU_PORT, MPU_SCL_PIN);
    Delay_Us(4);
    GPIO_SetBits(MPU_PORT, MPU_SDA_PIN);
    Delay_Us(4);
}

static void I2C_SendByte(uint8_t byte)
{
    uint8_t i;
    for(i=0; i<8; i++)
   {
        if(byte & 0x80)
            GPIO_SetBits(MPU_PORT, MPU_SDA_PIN);
        else
            GPIO_ResetBits(MPU_PORT, MPU_SDA_PIN);
        byte <<= 1;
        Delay_Us(2);
        GPIO_SetBits(MPU_PORT, MPU_SCL_PIN);//代表已经接收一位了
        Delay_Us(2);
        GPIO_ResetBits(MPU_PORT, MPU_SCL_PIN);
    }
    // 等待应答 (ACK)
    GPIO_SetBits(MPU_PORT, MPU_SDA_PIN);
    GPIO_SetBits(MPU_PORT, MPU_SCL_PIN);
    Delay_Us(2);
    GPIO_ResetBits(MPU_PORT, MPU_SCL_PIN);
}

static uint8_t I2C_ReadByte(uint8_t ack)
{
    uint8_t i, byte = 0;
    GPIO_SetBits(MPU_PORT, MPU_SDA_PIN);
    for(i=0; i<8; i++)
    {
        byte <<= 1;
        GPIO_SetBits(MPU_PORT, MPU_SCL_PIN);
        Delay_Us(2);
        if(GPIO_ReadInputDataBit(MPU_PORT, MPU_SDA_PIN)) byte++;
        GPIO_ResetBits(MPU_PORT, MPU_SCL_PIN);
        Delay_Us(2);
    }
    // 发送应答或非应答
    if(ack) GPIO_ResetBits(MPU_PORT, MPU_SDA_PIN);
    else    GPIO_SetBits(MPU_PORT, MPU_SDA_PIN);
    GPIO_SetBits(MPU_PORT, MPU_SCL_PIN);
    Delay_Us(2);
    GPIO_ResetBits(MPU_PORT, MPU_SCL_PIN);
    return byte;
}

// --- MPU6050 操作 ---
//找到抽屉，放进去东西
void MPU_Write_Reg(uint8_t reg, uint8_t data)
{
    I2C_Start();
    I2C_SendByte(0xD0); // 器件地址 + 写位
    I2C_SendByte(reg);//要往
    I2C_SendByte(data);
    I2C_Stop();
}

void MPU6050_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    RCC_APB2PeriphClockCmd(MPU_RCC, ENABLE);
    // 初始化 PB8, PB9 为开漏输出
    GPIO_InitStructure.GPIO_Pin = MPU_SCL_PIN | MPU_SDA_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(MPU_PORT, &GPIO_InitStructure);
    Delay_Ms(100); // 给传感器一点准备时间
    MPU_Write_Reg(0x6B, 0x00); // 唤醒 MPU6050
    MPU_Write_Reg(0x1B, 0x18); // 陀螺仪量程 +/-2000度/s
    MPU_Write_Reg(0x1C, 0x01); // 加速度计量程 +/-2g，启用低通滤波
}

void MPU6050_Read_Accel(short *ax, short *ay, short *az)
{
    I2C_Start();
    I2C_SendByte(0xD0);
    I2C_SendByte(0x3B); //我要看加速度的地址（0x3B）
    I2C_Start(); // 重启
    I2C_SendByte(0xD1); // 进入读取模式
//mpu6050发送的数据是16位的，但是I2C_ReadByte()只能读取8位
    *ax = (I2C_ReadByte(1) << 8) | I2C_ReadByte(1);
    *ay = (I2C_ReadByte(1) << 8) | I2C_ReadByte(1);
    *az = (I2C_ReadByte(1) << 8) | I2C_ReadByte(0); // 最后一个字节发 NACK，代表不读了
    I2C_Stop();
}






