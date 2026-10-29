/**
 * @file bsp_fan.h
 * @brief Fan driver BSP (Board Support Package) layer - hardware interface
 */

#ifndef BSP_FAN_H
#define BSP_FAN_H

#include "main.h"
#include <stdint.h>
#include <stdbool.h>

/* Fan PWM configuration */
typedef struct
{
    uint32_t frequency;       /* PWM frequency (Hz) */
    uint32_t max_duty;        /* Maximum duty cycle value (0 to Period-1) */
} fan_pwm_config_t;

/* Fan status */
typedef struct
{
    uint8_t speed_percent;    /* Current speed percentage (0-100) */
    bool is_running;          /* Is fan running */
} fan_status_t;

/* Fan result enumeration */
typedef enum
{
    FAN_OK = 0,
    FAN_ERR_INVALID_PARAM = -1,
    FAN_ERR_NOT_INITIALIZED = -2,
    FAN_ERR_INVALID_DUTY = -3,
    FAN_ERR_PWM_CONFIG = -4,
    FAN_ERR_UNKNOWN = -100
} fan_result_t;

/* BSP Fan Handle */
typedef struct
{
    TIM_HandleTypeDef *htim;      /* TIM handle */
    uint32_t channel;             /* TIM channel (e.g., TIM_CHANNEL_1) */
    fan_pwm_config_t pwm_config;  /* PWM configuration */
    uint8_t current_speed;        /* Current speed percentage (0-100) */
    bool initialized;             /* Initialization flag */
} bsp_fan_handle_t;

/* Function Prototypes */

/**
 * @brief Initialize fan BSP layer
 * @param handle: Pointer to BSP handle
 * @param htim: Pointer to TIM handle
 * @param channel: TIM channel (e.g., TIM_CHANNEL_1)
 * @param pwm_config: PWM configuration
 * @return fan_result_t: Operation result
 */
fan_result_t bsp_fan_init(bsp_fan_handle_t *handle,
                          TIM_HandleTypeDef *htim,
                          uint32_t channel,
                          const fan_pwm_config_t *pwm_config);

/**
 * @brief Set fan speed (duty cycle)
 * @param handle: Pointer to BSP handle
 * @param speed_percent: Speed percentage (0-100)
 * @return fan_result_t: Operation result
 */
fan_result_t bsp_fan_set_speed(bsp_fan_handle_t *handle, uint8_t speed_percent);

/**
 * @brief Start fan PWM output
 * @param handle: Pointer to BSP handle
 * @return fan_result_t: Operation result
 */
fan_result_t bsp_fan_start(bsp_fan_handle_t *handle);

/**
 * @brief Stop fan PWM output
 * @param handle: Pointer to BSP handle
 * @return fan_result_t: Operation result
 */
fan_result_t bsp_fan_stop(bsp_fan_handle_t *handle);

/**
 * @brief Get fan status
 * @param handle: Pointer to BSP handle
 * @param status: Pointer to status structure
 * @return fan_result_t: Operation result
 */
fan_result_t bsp_fan_get_status(bsp_fan_handle_t *handle, fan_status_t *status);

#endif /* BSP_FAN_H */
