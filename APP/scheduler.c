/*
 * scheduler.c
 *
 *  Created on: 2026��4��24��
 *      Author: �ż���
 */

#include "scheduler.h"
#include "lcd_app.h"
#include "step_uart_app.h"
#include "rs485_app.h"
// ȫ�ֱ��������ڴ洢��������
uint8_t task_num;
// ����һ�������������
volatile  uint32_t System_Tick_Ms = 0;

// ��дһ�� GetTick �������ѱ����� HAL_GetTick �滻��
uint32_t HAL_GetTick(void) {
    return System_Tick_Ms;
}
typedef struct
{
    void (*task_func)(void);
    uint32_t rate_ms;
    uint32_t last_run;
} task_t;
static task_t scheduler_task[] =
{
    {Key_Task,  1, 0},
    {Motor_Task,1, 0},//42步进电机
    {Door_Task, 1, 0},//5v4相步进电机
    {App_SensorTest_Task, 50, 0},//红外对管
    {HX711_Task_Handler, 200, 0},
    {lcd_task, 200, 0},
    {MPU6050_Task, 50, 0},
    {Radar_HLK_Task, 50, 0},   // PB6 EXTI 唤醒 (仅跟踪电平)
    {Radar_UART_Task, 10, 0},  // LD2410S 距离判定 + LCD 控制
    {Step_UART_App_Task, 10, 0},     // UART4 电梯串口指令接收
    {Step_UART_Report_Task, 500, 0}, // UART4 全量状态上报 → CH32_STEP
    {RS485_App_Process, 10, 0},      // RS485 上位机指令处理
};
void scheduler_init(void)
{
    task_num = sizeof(scheduler_task) / sizeof(task_t);
}
void scheduler_run(void)
{
    // �������������е���������
    for (uint8_t i = 0; i < task_num; i++)
    {
        // ��ȡ��ǰ��ϵͳʱ�䣨���룩
        uint32_t now_time = HAL_GetTick();

        // ��鵱ǰʱ���Ƿ�ﵽ�����ִ��ʱ��
        if (now_time >= scheduler_task[i].rate_ms + scheduler_task[i].last_run)
        {
            // ����������ϴ�����ʱ��Ϊ��ǰʱ��
            scheduler_task[i].last_run = now_time;

            // ִ��������
            scheduler_task[i].task_func();
        }
    }
}
// ��ʱ����ʼ��������Ϊ 1ms ����һ���ж�
void Tick_Timer_Init(void) {
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    NVIC_InitTypeDef NVIC_InitStructure;
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE); // ���� TIM2 ʱ��
    TIM_TimeBaseStructure.TIM_Period = 1000 - 1;
    TIM_TimeBaseStructure.TIM_Prescaler = 96 - 1;
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseStructure);
    TIM_ITConfig(TIM2, TIM_IT_Update, ENABLE); // ���������ж�
    NVIC_InitStructure.NVIC_IRQChannel = TIM2_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0; // ������ȼ�
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
    TIM_Cmd(TIM2, ENABLE); // ������ʱ��
}


void TIM2_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));

// TIM2 �жϷ�����
void TIM2_IRQHandler(void)
{
    // ����Ƿ��� TIM2 �ĸ��£�������ж�
    if (TIM_GetITStatus(TIM2, TIM_IT_Update) != RESET)
    {
        System_Tick_Ms++; // ���ģ��õ�������ʱ�䶯����

        // �������жϱ�־λ�������������޿�������ж������ȥ
        TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
    }
}
