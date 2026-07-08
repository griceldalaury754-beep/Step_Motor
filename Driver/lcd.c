/*
 * lcd.c
 *
 *  Created on: 2026年6月11日
 *      Author: 张佳奇
 */
#include "lcd.h"

void LCD_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    SPI_InitTypeDef  SPI_InitStructure = {0};

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    RCC_APB1PeriphClockCmd(LCD_SPI_RCC, ENABLE);

    // PB13:SCK, PB15:MOSI (SPI2 复用推挽)
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_13 | GPIO_Pin_15;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    // PB0:RST, PB1:DC, PB12:CS, PB14:BLK (通用推挽输出)
    GPIO_InitStructure.GPIO_Pin = LCD_RST_PIN | LCD_DC_PIN | LCD_CS_PIN | LCD_BLK_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    // CS/RST 默认拉高，背光默认亮
    LCD_CS_SET;
    LCD_RST_SET;
    LCD_BLK_ON;

    // SPI2 配置
    SPI_InitStructure.SPI_Direction = SPI_Direction_1Line_Tx;
    SPI_InitStructure.SPI_Mode = SPI_Mode_Master;
    SPI_InitStructure.SPI_DataSize = SPI_DataSize_8b;
    SPI_InitStructure.SPI_CPOL = SPI_CPOL_High;
    SPI_InitStructure.SPI_CPHA = SPI_CPHA_2Edge;
    SPI_InitStructure.SPI_NSS = SPI_NSS_Soft;
    SPI_InitStructure.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_32;
    SPI_InitStructure.SPI_FirstBit = SPI_FirstBit_MSB;
    SPI_Init(LCD_SPI, &SPI_InitStructure);

    SPI_Cmd(LCD_SPI, ENABLE);
}

void SPI_WriteData(uint8_t Data)
{
    while(SPI_I2S_GetFlagStatus(LCD_SPI, SPI_I2S_FLAG_TXE) == RESET);
    SPI_I2S_SendData(LCD_SPI, Data);
    while(SPI_I2S_GetFlagStatus(LCD_SPI, SPI_I2S_FLAG_BSY) == SET);
}

void Lcd_WriteIndex(uint8_t Index)
{
   LCD_CS_CLR;
   LCD_RS_CLR;
   SPI_WriteData(Index);
   LCD_CS_SET;
}

void Lcd_WriteData(uint8_t Data)
{
   LCD_CS_CLR;
   LCD_RS_SET;
   SPI_WriteData(Data);
   LCD_CS_SET;
}

void LCD_WriteData_16Bit(uint16_t Data)
{
   LCD_CS_CLR;
   LCD_RS_SET;
   SPI_WriteData(Data>>8);
   SPI_WriteData(Data);
   LCD_CS_SET;
}

void Lcd_SetRegion(uint16_t x_start,uint16_t y_start,uint16_t x_end,uint16_t y_end)
{
    // === 屏幕偏移参数 ===
        // 128x128 屏幕常见偏移: (0,0) 或 (2,3) 或 (0,32)
        // 如有雪花/偏移，逐个尝试上面三组值
        uint16_t x_offset = 2;
        uint16_t y_offset = 3;

        // 对起始和结束坐标都加上偏移量
        x_start += x_offset;
        x_end   += x_offset;
        y_start += y_offset;
        y_end   += y_offset;
    Lcd_WriteIndex(0x2a);
    LCD_WriteData_16Bit(x_start);
    LCD_WriteData_16Bit(x_end);
    Lcd_WriteIndex(0x2b);
    LCD_WriteData_16Bit(y_start);
    LCD_WriteData_16Bit(y_end);
    Lcd_WriteIndex(0x2c);
}

void Lcd_Clear(uint16_t Color)
{
   unsigned int i,m;
   Lcd_SetRegion(0,0,X_MAX_PIXEL-1,Y_MAX_PIXEL-1);
   for(i=0;i<X_MAX_PIXEL;i++)
    for(m=0;m<Y_MAX_PIXEL;m++)
    {
        LCD_WriteData_16Bit(Color);
    }
}

void Lcd_Init(void)
{
    LCD_GPIO_Init();
    LCD_RST_CLR;
    Delay_Ms(100);
    LCD_RST_SET;
    Delay_Ms(50);

    Lcd_WriteIndex(0x11); // Sleep out
    Delay_Ms(120);

    // Frame rate control
    Lcd_WriteIndex(0xB1);
    Lcd_WriteData(0x01); Lcd_WriteData(0x2C); Lcd_WriteData(0x2D);
    Lcd_WriteIndex(0xB2);
    Lcd_WriteData(0x01); Lcd_WriteData(0x2C); Lcd_WriteData(0x2D);
    Lcd_WriteIndex(0xB3);
    Lcd_WriteData(0x01); Lcd_WriteData(0x2C); Lcd_WriteData(0x2D);
    Lcd_WriteData(0x01); Lcd_WriteData(0x2C); Lcd_WriteData(0x2D);
    // Column inversion
    Lcd_WriteIndex(0xB4);
    Lcd_WriteData(0x07);
    // Power control
    Lcd_WriteIndex(0xC0);
    Lcd_WriteData(0xA2); Lcd_WriteData(0x02); Lcd_WriteData(0x84);
    Lcd_WriteIndex(0xC1);
    Lcd_WriteData(0xC5);
    Lcd_WriteIndex(0xC2);
    Lcd_WriteData(0x0A); Lcd_WriteData(0x00);
    Lcd_WriteIndex(0xC3);
    Lcd_WriteData(0x8A); Lcd_WriteData(0x2A);
    Lcd_WriteIndex(0xC4);
    Lcd_WriteData(0x8A); Lcd_WriteData(0xEE);
    Lcd_WriteIndex(0xC5);
    Lcd_WriteData(0x0E);

    // MADCTL: MY=1, MX=1 -> 128x160 portrait
    Lcd_WriteIndex(0x36);
    Lcd_WriteData(0xC8);

    // Pixel format: 16-bit/pixel
    Lcd_WriteIndex(0x3A);
    Lcd_WriteData(0x05);

    // Gamma positive
    Lcd_WriteIndex(0xE0);
    Lcd_WriteData(0x02); Lcd_WriteData(0x1C); Lcd_WriteData(0x07); Lcd_WriteData(0x12);
    Lcd_WriteData(0x37); Lcd_WriteData(0x32); Lcd_WriteData(0x29); Lcd_WriteData(0x2D);
    Lcd_WriteData(0x29); Lcd_WriteData(0x25); Lcd_WriteData(0x2B); Lcd_WriteData(0x39);
    Lcd_WriteData(0x00); Lcd_WriteData(0x01); Lcd_WriteData(0x03); Lcd_WriteData(0x10);

    // Gamma negative
    Lcd_WriteIndex(0xE1);
    Lcd_WriteData(0x03); Lcd_WriteData(0x1D); Lcd_WriteData(0x07); Lcd_WriteData(0x06);
    Lcd_WriteData(0x2E); Lcd_WriteData(0x2C); Lcd_WriteData(0x29); Lcd_WriteData(0x2D);
    Lcd_WriteData(0x2E); Lcd_WriteData(0x2E); Lcd_WriteData(0x37); Lcd_WriteData(0x3F);
    Lcd_WriteData(0x00); Lcd_WriteData(0x00); Lcd_WriteData(0x02); Lcd_WriteData(0x10);

    Lcd_WriteIndex(0x29); // Display on

    Lcd_Clear(BLACK);
}


/**
 * @brief  打开 LCD 显示面板 (ST7735 DISPON 命令)
 * @note   从 DISPOFF 恢复时，GRAM 内容保留，无需重绘
 */
void LCD_DisplayOn(void)
{
    Lcd_WriteIndex(0x29); // Display ON
}

/**
 * @brief  关闭 LCD 显示面板 (ST7735 DISPOFF 命令)
 * @note   仅关闭面板刷新，GRAM 和寄存器保持。背光 (VCC) 不受影响
 *         如需完全灭屏，建议硬件上增加背光 GPIO 控制
 */
void LCD_DisplayOff(void)
{
    Lcd_WriteIndex(0x28); // Display OFF
}

void LCD_Backlight_On(void)
{
    LCD_BLK_ON;
}

void LCD_Backlight_Off(void)
{
    LCD_BLK_OFF;
}

void LCD_ShowArrow(uint16_t x, uint16_t y, uint8_t dir, uint16_t Color, uint16_t BackColor)
{
    uint8_t i, j, temp;
    const unsigned char *p = (dir == ARROW_DOWN) ? arrow_down : arrow_up;

    Lcd_SetRegion(x, y, x + 16 - 1, y + 16 - 1);

    for (i = 0; i < 32; i++) {
        temp = p[i];
        for (j = 0; j < 8; j++) {
            if (temp & 0x80) LCD_WriteData_16Bit(Color);
            else             LCD_WriteData_16Bit(BackColor);
            temp <<= 1;
        }
    }
}

void LCD_ShowChinese16(uint16_t x, uint16_t y, uint8_t *cn, uint16_t Color, uint16_t BackColor) {
    uint16_t i, j, k;
    uint8_t temp, found = 0;

    for (i = 0; i < HZ16_NUM; i++) {
        // 匹配 3 字节 UTF-8 编码
        if (cn[0] == hz16[i].Index[0] && cn[1] == hz16[i].Index[1] && cn[2] == hz16[i].Index[2]) {
            Lcd_SetRegion(x, y, x + 16 - 1, y + 16 - 1);
            for (j = 0; j < 32; j++) {
                temp = hz16[i].Msk[j];
                for (k = 0; k < 8; k++) {
                    if (temp & 0x80) LCD_WriteData_16Bit(Color);
                    else             LCD_WriteData_16Bit(BackColor);
                    temp <<= 1;
                }
            }
            found = 1;
            break;
        }
    }

    if (!found) {
        Lcd_SetRegion(x, y, x + 16 - 1, y + 16 - 1);
        for(i = 0; i < 256; i++) {
            LCD_WriteData_16Bit(0xF800);
        }
    }
}

// Display UTF-8 Chinese string (16x16 font), auto handles both Chinese and ASCII
void LCD_ShowChineseString(uint16_t x, uint16_t y, const char *str, uint16_t Color, uint16_t BackColor)
{
    const uint8_t *p = (const uint8_t *)str;
    while (*p) {
        if ((*p & 0xE0) == 0xC0) {
            // 2-byte UTF-8 (skip)
            p += 2;
        } else if ((*p & 0xF0) == 0xE0) {
            // 3-byte UTF-8 = Chinese character, 直接传 UTF-8 字节查字库
            LCD_ShowChinese16(x, y, (uint8_t *)p, Color, BackColor);
            x += 16;
            p += 3;
        } else if ((*p & 0xF8) == 0xF0) {
            // 4-byte UTF-8 (skip)
            p += 4;
        } else {
            // ASCII byte -> show as 8x16 char
            if (*p != ' ') {
                LCD_ShowChar(x, y, (char)*p, Color, BackColor);
            }
            x += 8;
            p += 1;
        }
    }
}

// 2. 显示 16x32 大字体 (依赖 sz32 数组)
// index: 0-9 对应数字，10 对应 '.'，11 对应 ':' 等，具体看字库顺序
void LCD_ShowNum32(uint16_t x, uint16_t y, uint8_t index, uint16_t Color, uint16_t BackColor)
{
    uint16_t i;
    uint8_t j, temp;
    Lcd_SetRegion(x, y, x + 16 - 1, y + 32 - 1); // 16x32 区域

    for (i = 0; i < 64; i++) { // 16*32/8 = 64 字节
        temp = sz32[index * 64 + i];
        for (j = 0; j < 8; j++) {
            if (temp & 0x80) LCD_WriteData_16Bit(Color);
            else             LCD_WriteData_16Bit(BackColor);
            temp <<= 1;
        }
    }
}

void LCD_ShowNum16(uint16_t x, uint16_t y, uint8_t index, uint16_t Color, uint16_t BackColor)
{
    uint8_t i, j, temp;
    Lcd_SetRegion(x, y, x + 8 - 1, y + 16 - 1); // 字体 8x16 区域

    for (i = 0; i < 16; i++) { // 8*16/8 = 16 字节
        temp = sz16[index * 16 + i];
        for (j = 0; j < 8; j++) {
            if (temp & 0x80) LCD_WriteData_16Bit(Color);
            else             LCD_WriteData_16Bit(BackColor);
            temp <<= 1;
        }
    }
}
// 1. 显示标准 8x16 ASCII 字符
// lcd.c 中
void LCD_ShowChar(uint16_t x, uint16_t y, char ch, uint16_t Color, uint16_t BackColor)
{
    uint8_t i, j, temp;
    // 关键点：字库是从空格(32)开始的，所以需要减去 32
    uint16_t offset = (uint16_t)(ch - ' ') * 16;

    Lcd_SetRegion(x, y, x + 8 - 1, y + 16 - 1);

    for (i = 0; i < 16; i++) {
        temp = ascii_1608[offset + i]; // 从不全的库中取数据
        for (j = 0; j < 8; j++) {
            if (temp & 0x80) LCD_WriteData_16Bit(Color);
            else             LCD_WriteData_16Bit(BackColor);
            temp <<= 1;
        }
    }
}
void LCD_ShowString(uint16_t x, uint16_t y, char *str, uint16_t Color, uint16_t BackColor)
{
    while (*str) {
        LCD_ShowChar(x, y, *str, Color, BackColor);
        x += 8; // 英文宽度为 8 像素
        str++;
    }
}
