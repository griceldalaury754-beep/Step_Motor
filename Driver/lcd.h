/*
 * lcd.h
 *
 *  Created on: 2026年6月11日
 *      Author: 张佳奇
 */

#ifndef DRIVER_LCD_H_
#define DRIVER_LCD_H_

#include "bsp_system.h"

/* ========== LCD 引脚定义 ========== */
/* SPI2: PB13=SCK, PB15=MOSI */
#define LCD_SPI              SPI2
#define LCD_SPI_RCC          RCC_APB1Periph_SPI2

/* CS: PB12, RST: PB0, DC: PB1, BLK: PB14 */
#define LCD_CS_PORT          GPIOB
#define LCD_CS_PIN           GPIO_Pin_12
#define LCD_CS_RCC           RCC_APB2Periph_GPIOB

#define LCD_RST_PORT         GPIOB
#define LCD_RST_PIN          GPIO_Pin_0
#define LCD_RST_RCC          RCC_APB2Periph_GPIOB

#define LCD_DC_PORT          GPIOB
#define LCD_DC_PIN           GPIO_Pin_1

#define LCD_BLK_PORT         GPIOB
#define LCD_BLK_PIN          GPIO_Pin_14

/* 背光: PB14 GPIO 控制 (低功耗开关) */

/* ========== 引脚操作宏 ========== */
#define LCD_CS_SET           GPIO_SetBits(LCD_CS_PORT, LCD_CS_PIN)
#define LCD_CS_CLR           GPIO_ResetBits(LCD_CS_PORT, LCD_CS_PIN)

#define LCD_RS_SET           GPIO_SetBits(LCD_DC_PORT, LCD_DC_PIN)
#define LCD_RS_CLR           GPIO_ResetBits(LCD_DC_PORT, LCD_DC_PIN)

#define LCD_RST_SET          GPIO_SetBits(LCD_RST_PORT, LCD_RST_PIN)
#define LCD_RST_CLR          GPIO_ResetBits(LCD_RST_PORT, LCD_RST_PIN)

/* 背光 GPIO 操控宏 */
#define LCD_BLK_ON           GPIO_SetBits(LCD_BLK_PORT, LCD_BLK_PIN)
#define LCD_BLK_OFF          GPIO_ResetBits(LCD_BLK_PORT, LCD_BLK_PIN)

/* ========== 屏幕参数 ========== */
#define X_MAX_PIXEL          128
#define Y_MAX_PIXEL          128

/* ========== 颜色定义 ========== */
#define WHITE                0xFFFF
#define BLACK                0x0000
#define BLUE                 0x001F
#define RED                  0xF800
#define GREEN                0x07E0
#define YELLOW               0xFFE0

/* ========== 函数声明 ========== */
void LCD_GPIO_Init(void);
void Lcd_Init(void);
void Lcd_Clear(uint16_t Color);
void Lcd_SetRegion(uint16_t x_start, uint16_t y_start, uint16_t x_end, uint16_t y_end);
void Lcd_WriteIndex(uint8_t Index);
void Lcd_WriteData(uint8_t Data);
void LCD_WriteData_16Bit(uint16_t Data);
void SPI_WriteData(uint8_t Data);

void LCD_ShowChar(uint16_t x, uint16_t y, char ch, uint16_t Color, uint16_t BackColor);
void LCD_ShowString(uint16_t x, uint16_t y, char *str, uint16_t Color, uint16_t BackColor);
void LCD_ShowChinese16(uint16_t x, uint16_t y, uint8_t *cn, uint16_t Color, uint16_t BackColor);
void LCD_ShowChineseString(uint16_t x, uint16_t y, const char *str, uint16_t Color, uint16_t BackColor);
void LCD_ShowNum32(uint16_t x, uint16_t y, uint8_t index, uint16_t Color, uint16_t BackColor);
void LCD_ShowNum16(uint16_t x, uint16_t y, uint8_t index, uint16_t Color, uint16_t BackColor);
void LCD_ShowArrow(uint16_t x, uint16_t y, uint8_t dir, uint16_t Color, uint16_t BackColor);

/* ========== 低功耗显示控制 ========== */
void LCD_DisplayOn(void);     // 打开显示面板 (0x29)
void LCD_DisplayOff(void);    // 关闭显示面板 (0x28)，GRAM 内容保留
void LCD_Backlight_On(void);  // PB14 拉高 -> 背光亮
void LCD_Backlight_Off(void); // PB14 拉低 -> 背光灭 (低功耗)

#endif /* DRIVER_LCD_H_ */
