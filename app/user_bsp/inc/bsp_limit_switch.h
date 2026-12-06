/**
 * @file bsp_limit_switch.h
 * @brief Limit switch BSP (Board Support Package) layer
 * @note DC Motor Limit: PB8 (Up), PB9 (Down)
 *       Brushless Motor Limit: PE15 (Up), PE14 (Down)
 */

#ifndef BSP_LIMIT_SWITCH_H
#define BSP_LIMIT_SWITCH_H

#include "main.h"
#include "bsp_motor.h"
#include <stdint.h>
#include <stdbool.h>

/* ==================== Limit Switch Pin Definitions ==================== */

/* DC Motor Limit Switch Pins */
#define DC_MOTOR_LIMIT_OFF_PORT      GPIOB
#define DC_MOTOR_LIMIT_OFF_PIN       GPIO_PIN_8   /* PB8 */
#define DC_MOTOR_LIMIT_ON_PORT    GPIOB
#define DC_MOTOR_LIMIT_ON_PIN     GPIO_PIN_9   /* PB9 */

/* Brushless Motor Limit Switch Pins */
#define BRUSHLESS_MOTOR_LIMIT_UP_PORT     GPIOE
#define BRUSHLESS_MOTOR_LIMIT_UP_PIN      GPIO_PIN_15  /* PE15 */
#define BRUSHLESS_MOTOR_LIMIT_DOWN_PORT   GPIOE
#define BRUSHLESS_MOTOR_LIMIT_DOWN_PIN    GPIO_PIN_14  /* PE14 */

/* Limit switch state */
typedef enum
{
    LIMIT_SWITCH_NOT_TRIGGERED = 0,
    LIMIT_SWITCH_TRIGGERED
} limit_switch_state_t;

/* Limit switch ID */
typedef enum
{
    DC_MOTOR_LIMIT_OFF = 0,
    DC_MOTOR_LIMIT_ON,
    BRUSHLESS_MOTOR_LIMIT_UP,
    BRUSHLESS_MOTOR_LIMIT_DOWN,
    LIMIT_SWITCH_MAX
} limit_switch_id_t;

/* ==================== Function Prototypes ==================== */

/**
 * @brief Read a specific limit switch state
 * @param id: Limit switch ID
 * @return limit_switch_state_t: Switch state (TRIGGERED / NOT_TRIGGERED)
 */
limit_switch_state_t bsp_limit_switch_read(limit_switch_id_t id);

/**
 * @brief Read all limit switches and store to array
 * @param states: Array to store switch states (must have at least 4 elements)
 */
void bsp_limit_switch_read_all(limit_switch_state_t states[]);

/**
 * @brief Get limit switch pin name as string
 * @param id: Limit switch ID
 * @return const char*: Pin name string
 */
const char* bsp_limit_switch_get_pin_name(limit_switch_id_t id);

/**
 * @brief Check if DC motor can be controlled (check limit switches)
 * @param command: Motor command (ON/OFF)
 * @return true: can operate, false: limit triggered, cannot operate
 */
bool bsp_dc_motor_check_limit(dc_motor_cmd_t command);

/**
 * @brief Check if brushless motor can move in specified direction (check limit switches)
 * @param direction: Requested direction (UP/DOWN)
 * @return true: can move, false: limit triggered, cannot move
 */
bool bsp_brushless_motor_check_limit(motor_dir_t direction);

/**
 * @brief Emergency stop DC motor when limit triggered
 */
void bsp_dc_motor_emergency_stop(void);

/**
 * @brief Emergency stop brushless motor when limit triggered
 */
void bsp_brushless_motor_emergency_stop(void);

/**
 * @brief Emergency stop both motors when any limit triggered
 */
void bsp_motor_emergency_stop_all(void);

#endif /* BSP_LIMIT_SWITCH_H */
