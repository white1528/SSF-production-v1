/**
 * @file bsp_heater.c
 * @brief Heater (PWM output) BSP (Board Support Package) layer implementation
 */

#include "bsp_heater.h"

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
                                const heater_pwm_config_t *pwm_config)
{
    if (handle == NULL || htim == NULL || pwm_config == NULL)
    {
        return HEATER_ERR_INVALID_PARAM;
    }

    if (pwm_config->frequency == 0 || pwm_config->max_duty == 0)
    {
        return HEATER_ERR_INVALID_PARAM;
    }

    /* Initialize handle */
    handle->htim = htim;
    handle->channel = channel;
    handle->pwm_config = *pwm_config;
    handle->initialized = true;
    handle->enabled = false;

    /* Set initial state - heater disabled (0% duty cycle) */
    __HAL_TIM_SET_COMPARE(htim, channel, 0);

    return HEATER_OK;
}

/**
 * @brief Set heater power (duty cycle)
 * @param handle: Pointer to BSP handle
 * @param power_percent: Power percentage (0-100)
 * @return heater_result_t: Operation result
 */
heater_result_t bsp_heater_set_power(bsp_heater_handle_t *handle, uint8_t power_percent)
{
    if (handle == NULL || !handle->initialized)
    {
        return HEATER_ERR_NOT_INITIALIZED;
    }

    if (power_percent > 100)
    {
        return HEATER_ERR_INVALID_DUTY;
    }

    /* Calculate duty cycle value */
    uint32_t duty_cycle = (uint32_t)((uint64_t)power_percent * handle->pwm_config.max_duty / 100);

    /* Set PWM compare value */
    __HAL_TIM_SET_COMPARE(handle->htim, handle->channel, duty_cycle);

    return HEATER_OK;
}

/**
 * @brief Enable heater PWM output
 * @param handle: Pointer to BSP handle
 * @return heater_result_t: Operation result
 */
heater_result_t bsp_heater_enable(bsp_heater_handle_t *handle)
{
    if (handle == NULL || !handle->initialized)
    {
        return HEATER_ERR_NOT_INITIALIZED;
    }

    HAL_TIM_PWM_Start(handle->htim, handle->channel);
    handle->enabled = true;

    return HEATER_OK;
}

/**
 * @brief Disable heater PWM output
 * @param handle: Pointer to BSP handle
 * @return heater_result_t: Operation result
 */
heater_result_t bsp_heater_disable(bsp_heater_handle_t *handle)
{
    if (handle == NULL || !handle->initialized)
    {
        return HEATER_ERR_NOT_INITIALIZED;
    }

    HAL_TIM_PWM_Stop(handle->htim, handle->channel);
    handle->enabled = false;

    /* Set duty cycle to 0 when disabled */
    __HAL_TIM_SET_COMPARE(handle->htim, handle->channel, 0);

    return HEATER_OK;
}

/**
 * @brief Get heater status
 * @param handle: Pointer to BSP handle
 * @param status: Pointer to status structure
 * @return heater_result_t: Operation result
 */
heater_result_t bsp_heater_get_status(bsp_heater_handle_t *handle, heater_status_t *status)
{
    if (handle == NULL || status == NULL || !handle->initialized)
    {
        return HEATER_ERR_INVALID_PARAM;
    }

    /* Get current compare value */
    uint32_t current_compare = __HAL_TIM_GET_COMPARE(handle->htim, handle->channel);

    /* Calculate power percentage */
    if (handle->pwm_config.max_duty > 0)
    {
        status->power_percent = (uint8_t)((uint64_t)current_compare * 100 / handle->pwm_config.max_duty);
    }
    else
    {
        status->power_percent = 0;
    }

    /* Check if heater is enabled */
    status->is_enabled = handle->enabled;

    return HEATER_OK;
}
