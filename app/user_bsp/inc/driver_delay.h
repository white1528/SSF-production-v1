/**
  * @file    driver_delay.h
  * @brief   基于硬件定时器的延时函数头文件
  */

#ifndef _DRIVER_DELAY_H_
#define _DRIVER_DELAY_H_

#ifdef __cplusplus
 extern "C" {
#endif

#include <stdint.h>

void delay_timer_init(void);
void delay_us(uint32_t us);
void delay_ms(uint32_t ms);

#ifdef __cplusplus
}
#endif

#endif /* __DELAY_TIMER_H */
