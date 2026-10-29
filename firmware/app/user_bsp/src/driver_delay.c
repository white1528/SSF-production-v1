#include "driver_delay.h"
#include "main.h"
/**
  * @file    delay_timer.c
  * @brief   基于硬件定时器的延时函数实现
  * @author  嵌入式开发社区
  * @version V1.0
  */

// 定时器句柄
TIM_HandleTypeDef hdelay_timer;

// 延时函数初始化
void delay_timer_init(void)
{
    // 使能定时器时钟
    __HAL_RCC_TIM3_CLK_ENABLE(); // 替换x为实际使用的定时器编号
    
    // 定时器基础配置
    hdelay_timer.Instance = TIM3; // 替换x为实际使用的定时器编号
    hdelay_timer.Init.Prescaler = SystemCoreClock / 1000000 - 1; // 1MHz计数频率(1us)
    hdelay_timer.Init.CounterMode = TIM_COUNTERMODE_UP;
    hdelay_timer.Init.Period = 0xFFFF; // 最大周期
    hdelay_timer.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    hdelay_timer.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    
    HAL_TIM_Base_Init(&hdelay_timer);
    HAL_TIM_Base_Start(&hdelay_timer);
}

// 微秒级延时
void delay_us(uint32_t us)
{
    uint32_t start = hdelay_timer.Instance->CNT;
    uint32_t ticks = us;
    
    // 处理计数器溢出
    if (ticks > 0xFFFF) {
        ticks = 0xFFFF;
    }
    
    // 等待定时器计数达到目标值
    while ((hdelay_timer.Instance->CNT - start) < ticks);
}

// 毫秒级延时
void delay_ms(uint32_t ms)
{
    while (ms--) {
        delay_us(1000);
    }
}

