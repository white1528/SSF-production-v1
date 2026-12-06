#ifndef WIND_SPEED_PORT_H
#define WIND_SPEED_PORT_H

#include <stdint.h>
#include "main.h"
#include "cmsis_os.h"

/* Tick and delay */
uint32_t wind_speed_port_get_tick(void);
void wind_speed_port_delay_ms(uint32_t ms);
void wind_speed_port_delay_task_ms(uint32_t ms);

/* Critical section */
void wind_speed_port_enter_critical(void);
void wind_speed_port_exit_critical(void);

#endif /* WIND_SPEED_PORT_H */
