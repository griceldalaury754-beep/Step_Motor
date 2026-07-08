/*
 * lcd_app.c — 电梯 OLED 显示任务
 *
 *  Created on: 2026年6月11日
 *      Author: 张佳奇
 *
 *  布局 (128×128):
 *    y=0~15   方向箭头 (▲上行 / ▼下行)
 *    y=20~51  大字体楼层号 (sz32)
 *    y=56~71  中文楼层名 (X楼)
 *    y=76~91  运行状态 (正在上行/正在下行/已到达)
 *    y=100~115 重量 (ASCII)
 */

#include "lcd_app.h"
#include "lcd.h"
#include "font.h"
#include "step_motor_app.h"
#include "hx711_app.h"
#include <stdio.h>

/* ========== UTF-8 字符串 ========== */

static const char FLOOR_NAMES[4][7] =
{
    {0xE4,0xB8,0x80, 0xE6,0xA5,0xBC, 0x00},  /* 一楼 */
    {0xE4,0xBA,0x8C, 0xE6,0xA5,0xBC, 0x00},  /* 二楼 */
    {0xE4,0xB8,0x89, 0xE6,0xA5,0xBC, 0x00},  /* 三楼 */
    {0xE5,0x9B,0x9B, 0xE6,0xA5,0xBC, 0x00},  /* 四楼 */
};

static const char STAT_UP[] =
    {0xE6,0xAD,0xA3, 0xE5,0x9C,0xA8, 0xE4,0xB8,0x8A, 0xE8,0xA1,0x8C, 0x00};  /* 正在上行 */

static const char STAT_DOWN[] =
    {0xE6,0xAD,0xA3, 0xE5,0x9C,0xA8, 0xE4,0xB8,0x8B, 0xE8,0xA1,0x8C, 0x00};  /* 正在下行 */

static const char STAT_ARRIVE[] =
    {0xE5,0xB7,0xB2, 0xE5,0x88,0xB0, 0xE8,0xBE,0xBE, 0x00};                    /* 已到达 */

/* ========== 区域清空辅助 ========== */

static void lcd_fill_region(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    uint32_t n = (uint32_t)w * h;
    Lcd_SetRegion(x, y, x + w - 1, y + h - 1);
    while (n--) LCD_WriteData_16Bit(color);
}

/* ========== 初始化 ========== */

void lcd_app_init(void)
{ //printf("HELLO");
    Lcd_Init();
}

/* ========== 调度任务 — 每 200ms 由调度器调用 ========== */

void lcd_task(void)
{
    static uint8_t  last_floor  = 0;
    static uint8_t  last_dir    = 0xFF;
    static int32_t  last_weight = -99999;

    uint8_t floor  = Motor_GetCurrentFloor();   /* 1~4 */
    uint8_t moving = Motor_IsMoving();           /* 0/1   */
    uint8_t target = Motor_GetTargetFloor();     /* 1~4   */
    int32_t weight = g_HX711.CurrentWeight;      /* 克    */

    /* 方向: 0=上行, 1=下行, 2=静止 */
    uint8_t dir;
    if (moving) {
        dir = (target > floor) ? 0 : 1;
    } else {
        dir = 2;
    }

    /* ---- ① 箭头 y=0~15 (仅在方向变化时刷新) ---- */
    if (dir != last_dir) {
        if (dir == 0) {
            LCD_ShowArrow(56, 0, ARROW_UP, GREEN, BLACK);
        } else if (dir == 1) {
            LCD_ShowArrow(56, 0, ARROW_DOWN, GREEN, BLACK);
        } else {
            lcd_fill_region(56, 0, 16, 16, BLACK);
        }
    }

    /* ---- ② 大数字楼层 + ③ 中文楼层名 (仅在楼层变化时刷新) ---- */
    if (floor != last_floor) {
        /* 大数字 sz32: 单数字 16×32 居中 x=56 */
        LCD_ShowNum32(56, 20, floor, WHITE, BLACK);
        /* 中文: 2 汉字 32×16 居中 x=48 */
        LCD_ShowChineseString(48, 56, FLOOR_NAMES[floor - 1], WHITE, BLACK);
    }

    /* ---- ④ 运行状态 y=76~91 (仅在方向变化时刷新) ---- */
    if (dir != last_dir) {
        /* 先清空 4 汉字宽度 = 64×16 */
        lcd_fill_region(32, 76, 64, 16, BLACK);

        if (dir == 0) {
            LCD_ShowChineseString(32, 76, STAT_UP, WHITE, BLACK);
        } else if (dir == 1) {
            LCD_ShowChineseString(32, 76, STAT_DOWN, WHITE, BLACK);
        } else {
            LCD_ShowChineseString(32, 76, STAT_ARRIVE, GREEN, BLACK);
        }
    }

    /* ---- ⑤ 重量 y=100~115 ---- */
    if (weight != last_weight) {
        char buf[16];
        sprintf(buf, "Wt:%ldkg", weight);
        lcd_fill_region(0, 100, 128, 16, BLACK);
        LCD_ShowString(36, 100, buf, YELLOW, BLACK);
    }

    /* 保存本次状态 */
    last_floor  = floor;
    last_dir    = dir;
    last_weight = weight;
}
