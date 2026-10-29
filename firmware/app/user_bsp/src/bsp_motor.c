/**
 * @file bsp_motor.c
 * @brief Motor driver BSP (Board Support Package) layer implementation
 * @note DC Motor: PD3=Forward, PD4=Backward
 *       Brushless Motor: PB11=Power, PB10=Direction
 */

#include "bsp_motor.h"

/* ==================== Private Definitions ==================== */

/* DC Motor GPIO pins */
#define DC_MOTOR_FORWARD_PIN   GPIO_PIN_3   /* PD3 */
#define DC_MOTOR_BACKWARD_PIN  GPIO_PIN_4   /* PD4 */
#define DC_MOTOR_GPIO_PORT     GPIOD

/* Brushless Motor GPIO pins */
#define BRUSHLESS_POWER_PIN    GPIO_PIN_11  /* PB11 */
#define BRUSHLESS_DIR_PIN      GPIO_PIN_10  /* PB10 */
#define BRUSHLESS_GPIO_PORT    GPIOB

/* ==================== DC Motor Functions ==================== */

/**
 * @brief Initialize DC motor
 * @param handle: Pointer to DC motor handle
 * @return motor_result_t: Operation result
 */
motor_result_t bsp_dc_motor_init(bsp_dc_motor_handle_t *handle)
{
    if (handle == NULL)
    {
        return MOTOR_ERR_INVALID_PARAM;
    }

    /* Initialize handle */
    handle->state = MOTOR_STATE_STOP;
    handle->command = DC_MOTOR_STOP;
    handle->speed_percent = 0;
    handle->initialized = true;

    /* Set initial GPIO state: both pins low (motor stopped) */
    HAL_GPIO_WritePin(DC_MOTOR_GPIO_PORT, DC_MOTOR_FORWARD_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(DC_MOTOR_GPIO_PORT, DC_MOTOR_BACKWARD_PIN, GPIO_PIN_RESET);

    return MOTOR_OK;
}

/**
 * @brief Control DC motor direction and speed
 * @param handle: Pointer to DC motor handle
 * @param command: Motor command (ON/OFF/STOP)
 * @param speed: Speed percentage (0-100)
 * @return motor_result_t: Operation result
 */
motor_result_t bsp_dc_motor_control(bsp_dc_motor_handle_t *handle, dc_motor_cmd_t command, uint8_t speed)
{
    if (handle == NULL || !handle->initialized)
    {
        return MOTOR_ERR_NOT_INITIALIZED;
    }

    if (speed > 100)
    {
        return MOTOR_ERR_INVALID_PARAM;
    }

    /* Update handle */
    handle->command = command;
    handle->speed_percent = speed;

    /* Control GPIO based on command */
    switch (command)
    {
        case DC_MOTOR_OFF:
            /* OFF: PD3=LOW, PD4=HIGH */
            HAL_GPIO_WritePin(DC_MOTOR_GPIO_PORT, DC_MOTOR_FORWARD_PIN, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(DC_MOTOR_GPIO_PORT, DC_MOTOR_BACKWARD_PIN, GPIO_PIN_SET);
            handle->state = (speed > 0) ? MOTOR_STATE_RUNNING : MOTOR_STATE_STOP;
            break;

        case DC_MOTOR_ON:
            /* ON: PD3=HIGH, PD4=LOW */
            HAL_GPIO_WritePin(DC_MOTOR_GPIO_PORT, DC_MOTOR_FORWARD_PIN, GPIO_PIN_SET);
            HAL_GPIO_WritePin(DC_MOTOR_GPIO_PORT, DC_MOTOR_BACKWARD_PIN, GPIO_PIN_RESET);
            handle->state = (speed > 0) ? MOTOR_STATE_RUNNING : MOTOR_STATE_STOP;
            break;

        case DC_MOTOR_STOP:
        default:
            /* Stop: both pins low */
            HAL_GPIO_WritePin(DC_MOTOR_GPIO_PORT, DC_MOTOR_FORWARD_PIN, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(DC_MOTOR_GPIO_PORT, DC_MOTOR_BACKWARD_PIN, GPIO_PIN_RESET);
            handle->state = MOTOR_STATE_STOP;
            break;
    }

    return MOTOR_OK;
}

/**
 * @brief Stop DC motor
 * @param handle: Pointer to DC motor handle
 * @return motor_result_t: Operation result
 */
motor_result_t bsp_dc_motor_stop(bsp_dc_motor_handle_t *handle)
{
    return bsp_dc_motor_control(handle, DC_MOTOR_STOP, 0);
}

/**
 * @brief Get DC motor status
 * @param handle: Pointer to DC motor handle
 * @param state: Pointer to store motor state
 * @param command: Pointer to store motor command
 * @param speed: Pointer to store speed percentage
 * @return motor_result_t: Operation result
 */
motor_result_t bsp_dc_motor_get_status(bsp_dc_motor_handle_t *handle,
                                       motor_state_t *state,
                                       dc_motor_cmd_t *command,
                                       uint8_t *speed)
{
    if (handle == NULL || !handle->initialized)
    {
        return MOTOR_ERR_NOT_INITIALIZED;
    }

    if (state != NULL)
    {
        *state = handle->state;
    }

    if (command != NULL)
    {
        *command = handle->command;
    }

    if (speed != NULL)
    {
        *speed = handle->speed_percent;
    }

    return MOTOR_OK;
}

/* ==================== Brushless Motor Functions ==================== */

/**
 * @brief Initialize brushless motor
 * @param handle: Pointer to brushless motor handle
 * @return motor_result_t: Operation result
 */
motor_result_t bsp_brushless_motor_init(bsp_brushless_motor_handle_t *handle)
{
    if (handle == NULL)
    {
        return MOTOR_ERR_INVALID_PARAM;
    }

    /* Initialize handle */
    handle->state = MOTOR_STATE_STOP;
    handle->direction = MOTOR_DIR_UP;
    handle->power_on = false;
    handle->initialized = true;

    /* Set initial GPIO state: power off, UP direction */
    HAL_GPIO_WritePin(BRUSHLESS_GPIO_PORT, BRUSHLESS_POWER_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(BRUSHLESS_GPIO_PORT, BRUSHLESS_DIR_PIN, GPIO_PIN_RESET);  /* UP */

    return MOTOR_OK;
}

/**
 * @brief Control brushless motor
 * @param handle: Pointer to brushless motor handle
 * @param power: Power on/off
 * @param direction: Motor direction (UP/DOWN)
 * @return motor_result_t: Operation result
 */
motor_result_t bsp_brushless_motor_control(bsp_brushless_motor_handle_t *handle, 
                                          bool power, 
                                          motor_dir_t direction)
{
    if (handle == NULL || !handle->initialized)
    {
        return MOTOR_ERR_NOT_INITIALIZED;
    }

    /* Update handle */
    handle->power_on = power;
    handle->direction = direction;

    if (power)
    {
        /* Set direction pin first */
        if (direction == MOTOR_DIR_UP)
        {
            HAL_GPIO_WritePin(BRUSHLESS_GPIO_PORT, BRUSHLESS_DIR_PIN, GPIO_PIN_SET);  /* UP */
        }
        else
        {
            HAL_GPIO_WritePin(BRUSHLESS_GPIO_PORT, BRUSHLESS_DIR_PIN, GPIO_PIN_RESET);  /* DOWN */
        }

        /* Then enable power */
        HAL_GPIO_WritePin(BRUSHLESS_GPIO_PORT, BRUSHLESS_POWER_PIN, GPIO_PIN_SET);
        handle->state = MOTOR_STATE_RUNNING;
    }
    else
    {
        /* Power off first, then direction pin can be set */
        HAL_GPIO_WritePin(BRUSHLESS_GPIO_PORT, BRUSHLESS_POWER_PIN, GPIO_PIN_RESET);
        handle->state = MOTOR_STATE_STOP;
    }

    return MOTOR_OK;
}

/**
 * @brief Start brushless motor (power on)
 * @param handle: Pointer to brushless motor handle
 * @param direction: Motor direction
 * @return motor_result_t: Operation result
 */
motor_result_t bsp_brushless_motor_start(bsp_brushless_motor_handle_t *handle, motor_dir_t direction)
{
    return bsp_brushless_motor_control(handle, true, direction);
}

/**
 * @brief Stop brushless motor (power off)
 * @param handle: Pointer to brushless motor handle
 * @return motor_result_t: Operation result
 */
motor_result_t bsp_brushless_motor_stop(bsp_brushless_motor_handle_t *handle)
{
    return bsp_brushless_motor_control(handle, false, MOTOR_DIR_UP);
}

/**
 * @brief Get brushless motor status
 * @param handle: Pointer to brushless motor handle
 * @param state: Pointer to store motor state
 * @param direction: Pointer to store motor direction
 * @param power: Pointer to store power state
 * @return motor_result_t: Operation result
 */
motor_result_t bsp_brushless_motor_get_status(bsp_brushless_motor_handle_t *handle, 
                                              motor_state_t *state, 
                                              motor_dir_t *direction,
                                              bool *power)
{
    if (handle == NULL || !handle->initialized)
    {
        return MOTOR_ERR_NOT_INITIALIZED;
    }

    if (state != NULL)
    {
        *state = handle->state;
    }

    if (direction != NULL)
    {
        *direction = handle->direction;
    }

    if (power != NULL)
    {
        *power = handle->power_on;
    }

    return MOTOR_OK;
}
