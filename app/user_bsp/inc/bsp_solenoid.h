/**
 * @file bsp_solenoid.h
 * @brief Solenoid valve driver BSP layer
 * @note PD12 -> Solenoid Valve 1
 *       PD14 -> Solenoid Valve 2
 */

#ifndef BSP_SOLENOID_H
#define BSP_SOLENOID_H

#include "main.h"
#include <stdbool.h>

/* Solenoid valve indices */
typedef enum
{
    SOLENOID_VALVE_1 = 0,
    SOLENOID_VALVE_2 = 1,
    SOLENOID_MAX
} solenoid_valve_t;

/**
 * @brief Initialize solenoid valve GPIO
 */
void bsp_solenoid_init(void);

/**
 * @brief Turn solenoid valve on
 * @param valve: Valve index
 */
void bsp_solenoid_on(solenoid_valve_t valve);

/**
 * @brief Turn solenoid valve off
 * @param valve: Valve index
 */
void bsp_solenoid_off(solenoid_valve_t valve);

/**
 * @brief Get solenoid valve state
 * @param valve: Valve index
 * @return true if on, false if off
 */
bool bsp_solenoid_get_state(solenoid_valve_t valve);

#endif /* BSP_SOLENOID_H */
