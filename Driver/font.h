/*
 * font.h
 *
 *  Created on: 2026年6月11日
 *      Author: 张佳奇
 */

#ifndef DRIVER_FONT_H_
#define DRIVER_FONT_H_
#include "bsp_system.h"

// 16点阵汉字结构体 (Index 改为3字节 UTF-8 编码)
struct typFNT_GB162 {
    unsigned char Index[3]; // 3字节 UTF-8 编码
    unsigned char Msk[32];
};

// 24点阵汉字结构体
struct typFNT_GB242 {
    unsigned char Index[4];
    unsigned char Msk[72];
};

// 外部声明
extern const unsigned char ascii_1608[];
extern const unsigned char sz32[];
extern const unsigned char sz16[];
extern const struct typFNT_GB162 hz16[];
extern const struct typFNT_GB242 hz24[];

/* 箭头图标 16x16 (32 字节) */
#define ARROW_UP    0
#define ARROW_DOWN  1
extern const unsigned char arrow_up[32];
extern const unsigned char arrow_down[32];

#define HZ16_NUM 15 // 汉字个数（温度湿度空气质量摄氏度克％）
#define HZ24_NUM 0

#endif /* DRIVER_FONT_H_ */
