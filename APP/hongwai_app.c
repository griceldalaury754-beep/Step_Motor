#include "hongwai_app.h"
#include "hongwai.h"
#include "step_uart.h"       /* Step_UART_SendFrame, CMD_IR_BLOCK */
#include "rs485_app.h"       /* RS485_SendAlarm */


void App_SensorTest_Init(void)
{
    BSP_Sensor_Init();
}

// 红外防夹检测任务 (50ms)
void App_SensorTest_Task(void)
{
    static uint8_t last_state = 0;
    uint8_t current_state = BSP_Sensor_IsTriggered();
    if (current_state != last_state)
    {
        last_state = current_state;

        if (current_state == 1)
        {
            Step_UART_SendFrame(CMD_IR_BLOCK, 0x01);  /* 红外触发 → STEP → 语音+云端 */
            RS485_SendAlarm(0x04);                     /* 红外防夹 → RS485上位机 */
            printf(">>> [Warning] Sensor Triggered! (PD5 or PD6 blocked) <<<\r\n");
        }
    }
}
