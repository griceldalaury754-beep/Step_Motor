/*
 * ebtn_app.c
 *
 * Created on: 2026年5月22日
 * Author: 张佳奇
 */

#include "ebtn_app.h"
#include "radar_uart_app.h"  // 获取 g_radar_app.is_someone_present
#include "ceshi_app.h"       // Door_Open()
#include "step_uart.h"       // Step_UART_SendFrame, CMD_BTN_REQ
#include "rs485_app.h"       // RS485_SendAlarm

/* ==================== 1. ebtn 按键参数 ==================== */

const ebtn_btn_param_t key_param_normal = EBTN_PARAMS_INIT(
    20, 20, 50, 500, 300, 500, 5
);

ebtn_btn_t static_buttons[] = {
    EBTN_BUTTON_INIT(1, &key_param_normal), // KEY1 = 1楼 (PD1)
    EBTN_BUTTON_INIT(2, &key_param_normal), // KEY2 = 2楼 (PD2)
    EBTN_BUTTON_INIT(3, &key_param_normal), // KEY3 = 3楼 (PB4)
    EBTN_BUTTON_INIT(5, &key_param_normal), // KEY5 = 紧急报警 (PA1)
};

/* ==================== 2. 硬件接口函数 ==================== */

/**
 * @brief 获取各按键物理状态的回调函数 (TTP223B 高电平有效)
 */
uint8_t my_get_key_state(struct ebtn_btn *btn) {
    switch (btn->key_id) {
        case 1: return (GPIO_ReadInputDataBit(GPIOD, GPIO_Pin_1) != 0);
        case 2: return (GPIO_ReadInputDataBit(GPIOD, GPIO_Pin_2) != 0);
        case 3: return (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_4) != 0);
        case 4: return (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_5) != 0);
        case 5: return (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_1) != 0); // PA1 紧急报警键
        default: return 0;
    }
}

/**
 * @brief 按键事件回调 — 点击即前往对应楼层
 */
void my_handle_key_event(struct ebtn_btn *btn, ebtn_evt_t evt)
{
    // 无人时忽略所有按键操作，系统进入「假休眠」状态
    // TODO: 临时注释，测试按键和电机是否正常
    // if (!g_radar_app.is_someone_present) return;

    uint16_t key_id = btn->key_id;
    switch (evt) {
        case EBTN_EVT_ONCLICK:
            if (key_id >= 1 && key_id <= 3)
            {
                Motor_GoToFloor((uint8_t)key_id);                    // 直接开车
                Step_UART_SendFrame(CMD_BTN_REQ, (uint8_t)key_id);   // 通知 STEP 光电监控
            }
            else if (key_id == 5)
            {
                Step_UART_SendFrame(CMD_ALARM, 0x01);                // 紧急报警 → STEP
                RS485_SendAlarm(0x03);                               // 紧急报警 → RS485上位机
            }
            break;

        default:
            break;
    }
}

/* ==================== 3. 初始化函数 ==================== */

void Key_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOD | RCC_APB2Periph_GPIOB, ENABLE);

    /* R1 (PA0) 输出低电平，模拟按键对地导通 */
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    GPIO_ResetBits(GPIOA, GPIO_Pin_0);

    /* D1~D2 (PD1~PD2) 上拉输入 */
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1 | GPIO_Pin_2;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(GPIOD, &GPIO_InitStructure);

    /* B4~B5 (PB4~PB5) 上拉输入 */
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4 | GPIO_Pin_5;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    /* PA1 — 开门按键，按下高电平，下拉输入 */
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPD;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    /* 初始化 ebtn，不需要组合键 */
    ebtn_init(
        static_buttons, EBTN_ARRAY_SIZE(static_buttons),
        NULL, 0,
        my_get_key_state, my_handle_key_event
    );
}

/**
 * @brief 按键扫描任务 (由调度器每10ms调用)
 */
void Key_Task(void) {
    ebtn_process(System_Tick_Ms);
}
