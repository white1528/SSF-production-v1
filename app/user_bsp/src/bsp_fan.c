/**
 * @file bsp_fan.c
 * @brief Fan driver BSP (Board Support Package) layer implementation
 */

#include "bsp_fan.h"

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
                          const fan_pwm_config_t *pwm_config)
{
    if (handle == NULL || htim == NULL || pwm_config == NULL)
    {
        return FAN_ERR_INVALID_PARAM;
    }

    if (pwm_config->frequency == 0 || pwm_config->max_duty == 0)
    {
        return FAN_ERR_INVALID_PARAM;
    }

    /* Initialize handle */
    handle->htim = htim;
    handle->channel = channel;
    handle->pwm_config = *pwm_config;
    handle->current_speed = 15; /* Default speed 15% */
    handle->initialized = true;

    /* Set default PWM duty cycle to 15% */
    uint32_t duty_cycle = (uint32_t)((uint64_t)15 * handle->pwm_config.max_duty / 100);
    __HAL_TIM_SET_COMPARE(htim, channel, duty_cycle);

    return FAN_OK;
}

/**
 * @brief Set fan speed (duty cycle)
 * @param handle: Pointer to BSP handle
 * @param speed_percent: Speed percentage (0-100)
 * @return fan_result_t: Operation result
 */
fan_result_t bsp_fan_set_speed(bsp_fan_handle_t *handle, uint8_t speed_percent)
{
    if (handle == NULL || !handle->initialized)
    {
        return FAN_ERR_NOT_INITIALIZED;
    }

    if (speed_percent > 100)
    {
        return FAN_ERR_INVALID_DUTY;
    }

    /* Calculate duty cycle value */
    uint32_t duty_cycle = (uint32_t)((uint64_t)speed_percent * handle->pwm_config.max_duty / 100);

    /* Set PWM compare value */
    __HAL_TIM_SET_COMPARE(handle->htim, handle->channel, duty_cycle);

    /* Store current speed */
    handle->current_speed = speed_percent;

    return FAN_OK;
}

/**
 * @brief Start fan PWM output
 * @param handle: Pointer to BSP handle
 * @return fan_result_t: Operation result
 */
fan_result_t bsp_fan_start(bsp_fan_handle_t *handle)
{
    if (handle == NULL || !handle->initialized)
    {
        return FAN_ERR_NOT_INITIALIZED;
    }

    /* PB1 is TIM1_CH3N on the production board. */
    if (HAL_TIMEx_PWMN_Start(handle->htim, handle->channel) != HAL_OK)
        return FAN_ERR_PWM_CONFIG;

    /* Restore previous speed setting after starting PWM */
    if (handle->current_speed > 0)
    {
        uint32_t duty_cycle = (uint32_t)((uint64_t)handle->current_speed * handle->pwm_config.max_duty / 100);
        __HAL_TIM_SET_COMPARE(handle->htim, handle->channel, duty_cycle);
    }

    return FAN_OK;
}

/**
 * @brief Stop fan PWM output
 * @param handle: Pointer to BSP handle
 * @return fan_result_t: Operation result
 */
fan_result_t bsp_fan_stop(bsp_fan_handle_t *handle)
{
    if (handle == NULL || !handle->initialized)
    {
        return FAN_ERR_NOT_INITIALIZED;
    }

    if (HAL_TIMEx_PWMN_Stop(handle->htim, handle->channel) != HAL_OK)
        return FAN_ERR_PWM_CONFIG;

    /* Set duty cycle to 0 when stopped */
    __HAL_TIM_SET_COMPARE(handle->htim, handle->channel, 0);

    return FAN_OK;
}

/**
 * @brief Get fan status
 * @param handle: Pointer to BSP handle
 * @param status: Pointer to status structure
 * @return fan_result_t: Operation result
 */
fan_result_t bsp_fan_get_status(bsp_fan_handle_t *handle, fan_status_t *status)
{
    if (handle == NULL || status == NULL || !handle->initialized)
    {
        return FAN_ERR_INVALID_PARAM;
    }

    /* Get current compare value */
    uint32_t current_compare = __HAL_TIM_GET_COMPARE(handle->htim, handle->channel);

    /* Calculate speed percentage */
    if (handle->pwm_config.max_duty > 0)
    {
        status->speed_percent = (uint8_t)((uint64_t)current_compare * 100 / handle->pwm_config.max_duty);
    }
    else
    {
        status->speed_percent = 0;
    }

    /* Check if PWM is running */
    status->is_running = (handle->htim->Instance->CR1 & TIM_CR1_CEN) &&
                        (handle->htim->Instance->CCER & (1 << (handle->channel >> 2)));

    return FAN_OK;
}
