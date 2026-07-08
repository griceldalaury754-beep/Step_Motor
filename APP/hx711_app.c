#include "hx711_app.h"
#include <stdio.h>
#include <stdlib.h>
HX711_Dev_t g_HX711;
#define DEFAULT_GAP_VALUE 279.7f
void HX711_App_Init(void) {
    HX711_Init();
    g_HX711.GapValue = 279.7f;
    Delay_Ms(1000);
    int32_t last_raw = 0;
    int32_t current_raw = 0;
    uint16_t timeout_cnt = 0;
    for(uint8_t i = 0; i < 20; i++)
    {
        current_raw = HX711_ReadRaw();
        if(abs(current_raw - last_raw) > 10000 && timeout_cnt < 50) {
            i = 0;
            timeout_cnt++; // 每重置一次，计数加1
            Delay_Ms(50);
    }
        last_raw = current_raw;
        if(timeout_cnt >= 50)
        {
            break;
        }
    }
    //int64_t sum = 0;
    //for(uint8_t i = 0; i < 30; i++)
    //{
        //sum += HX711_ReadRaw();
        //Delay_Ms(10);
    //}
    g_HX711.TareOffset = 8040450;//计算出了 皮重
    g_HX711.IsReady = 1;
}

void HX711_Task_Handler(void)
{
    if(!g_HX711.IsReady) return;//当初始化之后才进行读取
    static int32_t buffer[10] = {0};
    static uint8_t index = 0;
    static uint8_t discard_count = 0;
    int32_t current_raw = HX711_ReadRaw();//读取现在的数值
    buffer[index++] = current_raw;//数值加在buffer数组中
    if(index >= 10) index = 0;
    if (discard_count < 10)
    {
        discard_count++;
            return; // 不计算，不打印
        }
    int64_t sum = 0;
    for(uint8_t i = 0; i < 10; i++) sum += buffer[i];//这里是做一个平滑滤波，就是一直是10的数相加的结果
    int32_t avg_raw = (int32_t)(sum / 10);
    int32_t diff = avg_raw - g_HX711.TareOffset;//diff 就是你所测物品的真实读数
    float weight_f = (float)diff / g_HX711.GapValue;//weight_f 是真实克重
    if(weight_f < 2.0f && weight_f > -2.0f) weight_f = 0.0f;
    g_HX711.CurrentWeight = (int32_t)weight_f;
    //printf("Raw:%ld | Zero:%ld | Diff:%ld | Weight:%ld g\r\n",avg_raw, g_HX711.TareOffset, diff, g_HX711.CurrentWeight);
}
