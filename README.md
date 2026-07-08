# CH32_MOTOR 引脚分配总表

> 芯片: CH32V30x | 更新: 2026-06-19

---

## GPIOA

| 引脚 | 功能 | 方向 | 所属模块 | 备注 |
|------|------|------|----------|------|
| PA0 | 按键输入 | 输入 | ebtn | |
| PA1 | 开门按键 | 输入 | 开门按键 | |
| PA2 | 调试输出 | 输出 | debug | |
| PA3 | USART2_RX | 输入 | 雷达 LD2410S | 115200 bps |
| PA4 | 步进电机 | 输出 | 门控电机 (28BYJ-48) | DOOR_MOTOR |
| PA5 | 步进电机 | 输出 | 门控电机 (28BYJ-48) | DOOR_MOTOR |
| PA6 | 步进电机 | 输出 | 门控电机 (28BYJ-48) | DOOR_MOTOR |
| PA7 | 步进电机 | 输出 | 门控电机 (28BYJ-48) | DOOR_MOTOR |
| PA8 | 灯光控制 | 输出 | 灯光模块 | |
| PA9 | USART1_TX | 输出 | RS485 / printf 调试 | 115200 bps，计划切换 RS485 |
| PA10 | USART1_RX | 输入 | RS485 / 调试 | 115200 bps |

> PA13/PA14/PA15 保留 SWD 调试，勿占用。

---

## GPIOB

| 引脚 | 功能 | 方向 | 所属模块 | 备注 |
|------|------|------|----------|------|
| PB0 | LCD RST | 输出 | LCD ST7735 | 复位 |
| PB1 | LCD DC | 输出 | LCD ST7735 | 数据/命令 |
| PB4 | 按键输入 | 输入 | ebtn | |
| PB5 | 按键输入 | 输入 | ebtn | |
| PB6 | EXTI 唤醒 | 输入 | 雷达 HLK | 双沿触发 |
| PB7 | 继电器 | 输出 | 继电器模块 | |
| PB8 | MPU_SCL | 开漏 | MPU6050 | 模拟 I2C |
| PB9 | MPU_SDA | 开漏 | MPU6050 | 模拟 I2C |
| PB10 | 调试输出 | 输出 | debug | |
| PB11 | RS485 DE/RE | 输出 | RS485 | 方向控制 |
| PB12 | LCD CS | 输出 | LCD ST7735 | 片选 |
| PB13 | SPI2_SCK | AF_PP | LCD ST7735 | SPI 时钟 |
| PB14 | LCD BLK | 输出 | LCD ST7735 | 背光控制 |
| PB15 | SPI2_MOSI | AF_PP | LCD ST7735 | SPI 数据 |

> PB2/PB3 空闲可用。

---

## GPIOC

| 引脚 | 功能 | 方向 | 所属模块 | 备注 |
|------|------|------|----------|------|
| PC10 | UART4_TX | AF_PP | 电梯串口 | 115200 bps，与另一单片机通信 |
| PC11 | UART4_RX | 输入 | 电梯串口 | 115200 bps |

> PC0~PC9, PC12~PC15 空闲可用。

---

## GPIOD

| 引脚 | 功能 | 方向 | 所属模块 | 备注 |
|------|------|------|----------|------|
| PD1 | 按键输入 | 输入 | ebtn | |
| PD2 | 按键输入 | 输入 | ebtn | |
| PD5 | 红外对管 (左) | 输入 | 红外传感器 | |
| PD6 | 红外对管 (右) | 输入 | 红外传感器 | |
| PD8 | HX711_DATA | 输入 | HX711 称重 | |
| PD9 | HX711_SCK | 输出 | HX711 称重 | |

> PD0, PD3~PD4, PD7, PD10~PD15 空闲可用。

---

## 串口分配

| 串口 | TX | RX | 波特率 | 用途 |
|------|----|----|--------|------|
| USART1 | PA9 | PA10 | 115200 | printf 调试 / 将来 RS485 |
| USART2 | — | PA3 | 115200 | 雷达 LD2410S (仅接收) |
| UART4 | PC10 | PC11 | 115200 | 电梯串口 (与另一 MCU 通信) |

---

## 模块概述

| 模块 | 占用引脚 | 说明 |
|------|----------|------|
| LCD ST7735 | PB0, PB1, PB12~PB15 | 128x128, SPI2, 背光可关断 |
| 步进电机 (42) | — (内部驱动) | A4988, 3200 步/圈 |
| 门控电机 (28BYJ-48) | PA4~PA7 | 4 相 5 线 |
| MPU6050 | PB8, PB9 | 模拟 I2C |
| HX711 称重 | PD8, PD9 | |
| 红外对管 | PD5, PD6 | 左右传感器 |
| 雷达 LD2410S | PA3, PB6 | UART + EXTI 唤醒 |
| ebtn 按键 | PA0, PB4, PB5, PD1, PD2 | 5 路按键 |
| 开门按键 | PA1 | |
| 灯光 | PA8 | |
| 继电器 | PB7 | |
| RS485 | PA9, PA10, PB11 | DE/RE 方向控制 |

---

## 与 CH32_STEP 通信协议

### 接线

```
MOTOR PC10 (UART4 TX) → STEP PA10 (USART1 RX)   电梯状态上报
MOTOR PC11 (UART4 RX)  → STEP PA9  (USART1 TX)   接收开门指令
MOTOR GND              → STEP GND
```

### MOTOR → STEP: 电梯状态上报 (12 字节帧, 500ms 周期)

```
0xAA 0x09 [LIGHT] [FAN] [CUR_FLOOR] [RUNNING] [TARGET] [WEIGHT_H] [WEIGHT_L] [VIBE_H] [VIBE_L] 0x55
```

### STEP → MOTOR: 开门指令 (4 字节帧)

```
0xAA 0x06 [METHOD] 0x55
```
| METHOD | 含义 |
|--------|------|
| 0x01 | 指纹开门 |
| 0x02 | 刷卡开门 |
| 0x03 | 访客拍照开门 |

收到开门指令后, `Step_UART_App_Task` → `Door_Open()` → 28BYJ-48 步进电机 (PA4~PA7) 开门 → 保持 3s → 红外防夹 → 自动关门。

## 空闲引脚

```
PA11, PA12, PA13, PA14, PA15  (PA13~15 保留 SWD)
PB2, PB3
PC0~PC9, PC12~PC15
PD0, PD3, PD4, PD7, PD10~PD15
```
