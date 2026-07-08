/*
 * step_motor_app.c
 *
 *  Created on: 2026年5月24日
 *      Author: 张佳奇
 */
//现在规定一圈是3200步，因为现在A4988是16分了，STEPS_PER_REV = 3200
#include "step_motor_app.h"
#include "step_motor.h"
#include "ceshi_app.h"
#include "radar_uart_app.h"  // 获取 g_radar_app.is_someone_present

#define STEPS_PER_TICK 4
//是下面的轮询task函数需要的，就是task函数1ms执行一次，但是1次让它走两步，知道到达目标楼层
//换完驱动之后是20圈相当于以前的5圈

typedef enum
{
    MOTOR_IDLE = 0,
    MOTOR_MOVING,
    MOTOR_ERROR      /* 安全兜底耗尽，需人工复位 */
} motor_state_t;

static motor_state_t motor_state = MOTOR_IDLE;
static uint8_t  current_floor = 1;      /* 当前所在楼层 (1~4) */
static uint8_t  target_floor  = 1;      /* 目标楼层 */
static uint32_t steps_remaining = 0;    /* 剩余步数 */
static uint8_t  is_startup_spin = 0;    /* 启动自转标志，完成后不开门 */

/**
 * @brief 上电启动自转5圈，非阻塞
 *        绕过雷达人体检测守卫，直接进入运动状态
 */
void Motor_StartupSpin5Revs(void)
{
    if (motor_state == MOTOR_MOVING) return;  /* 运动中，忽略 */

    is_startup_spin = 1;                      /* 标记为启动自转 */
    Motor_SetDir(1);                          /* 方向: 正转 */
    steps_remaining = 5 * STEPS_PER_REV;      /* 5圈 × 3200步 = 16000步 */
    target_floor = current_floor;             /* 不改变楼层 */
    motor_state = MOTOR_MOVING;
}

/**
 * @brief 移动到指定楼层 (1~4)，非阻塞
 */
//不按按键  Motor_Task 也是一直轮询的，不过一直是 空闲状态，只有当按键按下，状态变为moving，task才会进行
void Motor_GoToFloor(uint8_t floor)
{
    if (floor < 1 || floor > FLOOR_COUNT) return;
    if (motor_state == MOTOR_MOVING) return;  /* 运动中拒绝 */
    if (floor == current_floor) return;

    /* 从 ERROR 状态恢复 (安全兜底耗尽后允许重试) */
    if (motor_state == MOTOR_ERROR) {
        current_floor = 1;  /* 兜底恢复: 假设在 1 楼，上电重校准会覆盖 */
    }

    target_floor = floor;
    Motor_SetDir((floor > current_floor) ? 1 : 0);
    steps_remaining = SAFETY_STEPS_FOR((floor > current_floor) ? (floor - current_floor) : (current_floor - floor));
    motor_state = MOTOR_MOVING;
}
//Motor_GoToFloor  负责进入运动状态和计算步进值
void Motor_Task(void)
{
    if (motor_state != MOTOR_MOVING) return;
    uint8_t n = STEPS_PER_TICK;
    while (n-- && steps_remaining > 0)
    {
        Motor_StepPulse();
        steps_remaining--;
    }
    if (steps_remaining == 0) {
        /* 安全兜底耗尽 — 传感器通信可能中断，禁止开门 */
        current_floor = 0;          /* 标记位置未知 */
        motor_state = MOTOR_ERROR;
        is_startup_spin = 0;        /* 清除启动自转标志 */
        /* 不调用 Door_Open() — 安全第一 */
    }
}

//这个函数可以用于未来lcd调用以及别的 来显示楼层
uint8_t Motor_GetCurrentFloor(void)
{
    return current_floor;
}

/**
 * @brief 紧急停止 — 立即中止电机运动，不清除当前位置
 */
void Motor_EmergencyStop(void)
{
    if (motor_state == MOTOR_MOVING)
    {
        steps_remaining = 0;
        motor_state = MOTOR_IDLE;
        is_startup_spin = 0;
    }
}

/* 光电开关触发到站: 停电机 + 开门，floor 由传感器确认 */
void Motor_Arrive(uint8_t floor)
{
    if (motor_state == MOTOR_MOVING) {
        steps_remaining = 0;
        motor_state = MOTOR_IDLE;
        is_startup_spin = 0;
        current_floor = floor;        /* 以传感器实测为准，自动纠偏 */
        target_floor  = floor;
        Door_Open();
    }
}

/* 上电/经过传感器时更新当前楼层 */
void Motor_SetCurrentFloor(uint8_t floor)
{
    if (floor >= 1 && floor <= FLOOR_COUNT) {
        current_floor = floor;
        /* 静止时同步目标楼层（上电校准），运动中不动 target 避免方向误判 */
        if (motor_state == MOTOR_IDLE) {
            target_floor = floor;
        }
    }
}

uint8_t Motor_IsMoving(void)
{
    return (motor_state == MOTOR_MOVING);
}

uint8_t Motor_GetTargetFloor(void)
{
    return target_floor;
}
