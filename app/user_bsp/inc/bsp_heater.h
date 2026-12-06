/**
 * @file bsp_heater.h
 * @brief Heater (PWM output) BSP (Board Support Package) layer - hardware interface
 */

#ifndef BSP_HEATER_H
#define BSP_HEATER_H

#include "main.h"
#include <stdint.h>
#include <stdbool.h>

/* Heater PWM configuration */
typedef struct
{
    uint32_t frequency;       /* PWM frequency (Hz) */
    uint32_t max_duty;        /* Maximum duty cycle value (0 to Period-1) */
} heater_pwm_config_t;

/* Heater status */
typedef struct
{
    uint8_t power_percent;    /* Current power percentage (0-100) */
    bool is_enabled;          /* Is heater enabled */
} heater_status_t;

/* Heater result enumeration */
typedef enum
{
    HEATER_OK = 0,
    HEATER_ERR_INVALID_PARAM = -1,
    HEATER_ERR_NOT_INITIALIZED = -2,
    HEATER_ERR_INVALID_DUTY = -3,
    HEATER_ERR_PWM_CONFIG = -4,
    HEATER_ERR_UNKNOWN = -100
} heater_result_t;

/* BSP Heater Handle */
typedef struct
{
    TIM_HandleTypeDef *htim;      /* TIM handle */
    uint32_t channel;             /* TIM channel (e.g., TIM_CHANNEL_3) */
    heater_pwm_config_t pwm_config;  /* PWM configuration */
    bool initialized;             /* Initialization flag */
    bool enabled;                 /* Heater enabled flag */
} bsp_heater_handle_t;

/* Function Prototypes */

/**
 * @brief Initialize heater BSP layer
 * @param handle: Pointer to BSP handle
 * @param htim: Pointer to TIM handle
 * @param channel: TIM channel (e.g., TIM_CHANNEL_3)
 * @param pwm_config: PWM configuration
 * @return heater_result_t: Operation result
 */
heater_result_t bsp_heater_init(bsp_heater_handle_t *handle,
                                TIM_HandleTypeDef *htim,
                                uint32_t channel,
                                const heater_pwm_config_t *pwm_config);

/**
 * @brief Set heater power (duty cycle)
 * @param handle: Pointer to BSP handle
 * @param power_percent: Power percentage (0-100)
 * @return heater_result_t: Operation result
 */
heater_result_t bsp_heater_set_power(bsp_heater_handle_t *handle, uint8_t power_percent);

/**
 * @brief Enable heater PWM output
 * @param handle: Pointer to BSP handle
 * @return heater_result_t: Operation result
 */
heater_result_t bsp_heater_enable(bsp_heater_handle_t *handle);

/**
 * @brief Disable heater PWM output
 * @param handle: Pointer to BSP handle
 * @return heater_result_t: Operation result
 */
heater_result_t bsp_heater_disable(bsp_heater_handle_t *handle);

/**
 * @brief Get heater status
 * @param handle: Pointer to BSP handle
 * @param status: Pointer to status structure
 * @return heater_result_t: Operation result
 */
heater_result_t bsp_heater_get_status(bsp_heater_handle_t *handle, heater_status_t *status);

#endif /* BSP_HEATER_H */
