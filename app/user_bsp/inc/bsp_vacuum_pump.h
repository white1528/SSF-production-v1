/**
 * @file bsp_vacuum_pump.h
 * @brief Vacuum pump driver BSP layer
 * @note PD15 -> Vacuum Pump
 */

#ifndef BSP_VACUUM_PUMP_H
#define BSP_VACUUM_PUMP_H

#include "main.h"
#include <stdbool.h>

/**
 * @brief Initialize vacuum pump GPIO
 */
void bsp_vacuum_pump_init(void);

/**
 * @brief Turn vacuum pump on
 */
void bsp_vacuum_pump_on(void);

/**
 * @brief Turn vacuum pump off
 */
void bsp_vacuum_pump_off(void);

/**
 * @brief Get vacuum pump state
 * @return true if on, false if off
 */
bool bsp_vacuum_pump_get_state(void);

#endif /* BSP_VACUUM_PUMP_H */
