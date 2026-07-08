
#include "ceshi_app.h"

#define DOOR_STEPS_PER_REV     6144  //1圈需要4096步
#define DOOR_STEP_INTERVAL_MS  1.5      /* 每步间隔 (ms)*/
#define DOOR_HOLD_MS           3000   /* 开门保持时间 */

typedef enum
{
    DOOR_CLOSED = 0,
    DOOR_OPENING,
    DOOR_OPENED,
    DOOR_CLOSING,
} door_state_t;

static door_state_t door_state      = DOOR_CLOSED;
static uint32_t     current_steps   = 0;
static uint32_t     last_step_ms    = 0;
static uint32_t     auto_close_timer = 0;



void Door_Open(void)
{
    if (door_state == DOOR_CLOSED || door_state == DOOR_CLOSING) {
        door_state = DOOR_OPENING;
    }
}

void Door_Close(void)
{
    if (door_state == DOOR_OPENED || door_state == DOOR_OPENING) {
        door_state = DOOR_CLOSING;
    }
}

uint8_t Door_IsClosed(void)
{
    return (door_state == DOOR_CLOSED);
}


void Door_Task(void)
{

    if (System_Tick_Ms - last_step_ms < DOOR_STEP_INTERVAL_MS) 
    {
        return;
    }
    last_step_ms = System_Tick_Ms;


    switch (door_state) {

        case DOOR_OPENING://现在设定的是开门是顺时针，规则是 0->1->2->3等等，是递增的，所以要先
            Door_Motor_SetPhase((uint8_t)(current_steps & 0x07));
            current_steps++;
            if (current_steps >= DOOR_STEPS_PER_REV)
            {
                current_steps = DOOR_STEPS_PER_REV;
                door_state = DOOR_OPENED;
                auto_close_timer = System_Tick_Ms;
                Door_Motor_Off();
            }
            break;

        case DOOR_CLOSING:
            // 红外对管检测到遮挡 → 停止关门，重新开门 (防夹)
            if (BSP_Sensor_IsTriggered()) {
                door_state = DOOR_OPENING;
                break;
            }
            current_steps--;
            Door_Motor_SetPhase((uint8_t)(current_steps & 0x07));
            if (current_steps == 0) {
                door_state = DOOR_CLOSED;
                Door_Motor_Off();
            }
            break;

        case DOOR_OPENED:
            if (System_Tick_Ms - auto_close_timer >= DOOR_HOLD_MS) {
                door_state = DOOR_CLOSING;
            }
            break;

        case DOOR_CLOSED:
            break;
    }
}
