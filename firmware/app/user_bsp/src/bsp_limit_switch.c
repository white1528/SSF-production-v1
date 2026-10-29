/**
 * @file bsp_limit_switch.c
 * @brief Limit switch BSP (Board Support Package) layer implementation
 * @note DC Motor Limit: PB8 (Off), PB9 (On)
 *       Brushless Motor Limit: PE15 (Up), PE14 (Down)
 */

#include "bsp_limit_switch.h"
#include "bsp_motor.h"
#include <stdbool.h>

/* External motor handles (defined in main.c) */
extern bsp_dc_motor_handle_t dc_motor_handle;
extern bsp_brushless_motor_handle_t brushless_motor_handle;

/**
 * @brief Read a specific limit switch state
 * @param id: Limit switch ID
 * @return limit_switch_state_t: Switch state (TRIGGERED / NOT_TRIGGERED)
 */
limit_switch_state_t bsp_limit_switch_read(limit_switch_id_t id)
{
    GPIO_PinState pin_state;

    switch (id)
    {
        case DC_MOTOR_LIMIT_OFF:
            pin_state = HAL_GPIO_ReadPin(DC_MOTOR_LIMIT_OFF_PORT, DC_MOTOR_LIMIT_OFF_PIN);
            break;

        case DC_MOTOR_LIMIT_ON:
            pin_state = HAL_GPIO_ReadPin(DC_MOTOR_LIMIT_ON_PORT, DC_MOTOR_LIMIT_ON_PIN);
            break;

        case BRUSHLESS_MOTOR_LIMIT_UP:
            pin_state = HAL_GPIO_ReadPin(BRUSHLESS_MOTOR_LIMIT_UP_PORT, BRUSHLESS_MOTOR_LIMIT_UP_PIN);
            break;

        case BRUSHLESS_MOTOR_LIMIT_DOWN:
            pin_state = HAL_GPIO_ReadPin(BRUSHLESS_MOTOR_LIMIT_DOWN_PORT, BRUSHLESS_MOTOR_LIMIT_DOWN_PIN);
            break;

        default:
            return LIMIT_SWITCH_NOT_TRIGGERED;
    }

    /* Assume GPIO_PIN_RESET means triggered (active high) */
    /* Adjust this logic based on your hardware configuration */
    return (pin_state == GPIO_PIN_SET) ? LIMIT_SWITCH_TRIGGERED : LIMIT_SWITCH_NOT_TRIGGERED;
}

/**
 * @brief Read all limit switches and store to array
 * @param states: Array to store switch states (must have at least 4 elements)
 */
void bsp_limit_switch_read_all(limit_switch_state_t states[])
{
    if (states == NULL)
    {
        return;
    }

    states[DC_MOTOR_LIMIT_OFF] = bsp_limit_switch_read(DC_MOTOR_LIMIT_OFF);
    states[DC_MOTOR_LIMIT_ON] = bsp_limit_switch_read(DC_MOTOR_LIMIT_ON);
    states[BRUSHLESS_MOTOR_LIMIT_UP] = bsp_limit_switch_read(BRUSHLESS_MOTOR_LIMIT_UP);
    states[BRUSHLESS_MOTOR_LIMIT_DOWN] = bsp_limit_switch_read(BRUSHLESS_MOTOR_LIMIT_DOWN);
}

/**
 * @brief Get limit switch pin name as string
 * @param id: Limit switch ID
 * @return const char*: Pin name string
 */
const char* bsp_limit_switch_get_pin_name(limit_switch_id_t id)
{
    switch (id)
    {
        case DC_MOTOR_LIMIT_OFF:
            return "PB8";
        case DC_MOTOR_LIMIT_ON:
            return "PB9";
        case BRUSHLESS_MOTOR_LIMIT_UP:
            return "PE15";
        case BRUSHLESS_MOTOR_LIMIT_DOWN:
            return "PE14";
        default:
            return "Unknown";
    }
}

/**
 * @brief Check if DC motor can be controlled (check limit switches)
 * @param command: Motor command (ON/OFF)
 * @return true: can operate, false: limit triggered, cannot operate
 */
bool bsp_dc_motor_check_limit(dc_motor_cmd_t command)
{
    if (command == DC_MOTOR_OFF)
    {
        return (bsp_limit_switch_read(DC_MOTOR_LIMIT_OFF) != LIMIT_SWITCH_TRIGGERED);
    }
    else if (command == DC_MOTOR_ON)
    {
        return (bsp_limit_switch_read(DC_MOTOR_LIMIT_ON) != LIMIT_SWITCH_TRIGGERED);
    }
    return true;
}

/**
 * @brief Check if brushless motor can move in specified direction (check limit switches)
 * @param direction: Requested direction (UP/DOWN)
 * @return true: can move, false: limit triggered, cannot move
 */
bool bsp_brushless_motor_check_limit(motor_dir_t direction)
{
    if (direction == MOTOR_DIR_UP)
    {
        return (bsp_limit_switch_read(BRUSHLESS_MOTOR_LIMIT_UP) != LIMIT_SWITCH_TRIGGERED);
    }
    else if (direction == MOTOR_DIR_DOWN)
    {
        return (bsp_limit_switch_read(BRUSHLESS_MOTOR_LIMIT_DOWN) != LIMIT_SWITCH_TRIGGERED);
    }
    return true;
}

/**
 * @brief Emergency stop DC motor when limit triggered
 */
void bsp_dc_motor_emergency_stop(void)
{
    bsp_dc_motor_stop(&dc_motor_handle);
}

/**
 * @brief Emergency stop brushless motor when limit triggered
 */
void bsp_brushless_motor_emergency_stop(void)
{
    bsp_brushless_motor_stop(&brushless_motor_handle);
}

/**
 * @brief Emergency stop both motors when any limit triggered
 */
void bsp_motor_emergency_stop_all(void)
{
    bsp_dc_motor_emergency_stop();
    bsp_brushless_motor_emergency_stop();
}
