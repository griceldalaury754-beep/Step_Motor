
#include "bsp_system.h"

int main(void)
{
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    SystemCoreClockUpdate();
    Delay_Init();
    Relay_Init();             // PB7 继电器 — 最先初始化，避免悬空误触发
    Step_UART_App_Init();     // UART4 调试串口: PC10(TX)/PC11(RX) @ 115200 (必须在 printf 之前)
    RS485_App_Init();       // USART1 RS485 模式: PA9(TX)/PA10(RX)/PB11(DE/RE) @ 115200
    Door_Motor_Init();  // 28BYJ-48 门控步进电机初始化
    Motor_Init();//步进电机初始化
    //Motor_StartupSpin5Revs();//上电启动自转5圈（测试用，已注释）
    Tick_Timer_Init();
    Key_Init();
    lcd_app_init();
    App_SensorTest_Init();//两个红外对管初始化
    HX711_App_Init();
    MPU6050_Init();
    Radar_HLK_App_Init();     // 雷达人体感应: PB6(EXTI), PA3(USART2_RX)
    Radar_UART_App_Init();    // 雷达串口: PA3(USART2_RX) @ 115200
    LED_Init();               // 灯光控制: PA8 推挽输出
    scheduler_init();

    while (1)
    {
        scheduler_run();
        __WFI();
    }
}
