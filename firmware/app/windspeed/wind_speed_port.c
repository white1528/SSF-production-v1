#include "wind_speed_port.h"

uint32_t wind_speed_port_get_tick(void)
{
    return xTaskGetTickCount();
}

void wind_speed_port_delay_ms(uint32_t ms)
{
    vTaskDelay(ms);
}

void wind_speed_port_delay_task_ms(uint32_t ms)
{
    vTaskDelay(ms);
}

void wind_speed_port_enter_critical(void)
{
    taskENTER_CRITICAL();
}

void wind_speed_port_exit_critical(void)
{
    taskEXIT_CRITICAL();
}
