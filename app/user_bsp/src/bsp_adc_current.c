/**
 * @file bsp_adc_current.c
 * @brief Current detection BSP (Board Support Package) layer implementation
 * @note ADC1_IN14 (PC4): 5V = 200A
 */

#include "bsp_adc_current.h"

/* External ADC handle (defined in main.c) */
extern ADC_HandleTypeDef hadc1;

/* Conversion constants */
#define ADC_MAX_VALUE         4095    /* 12-bit ADC */
#define ADC_VOLTAGE_REF       3.3f    /* ADC reference voltage (V) */
#define CURRENT_MAX_VOLTAGE   5.0f    /* Voltage corresponding to max current (V) */
#define CURRENT_MAX_VALUE     200.0f  /* Current at max voltage (A) */
#define VOLTAGE_MIN_THRESHOLD 0.1f     /* Minimum voltage threshold: 0.1V */
#define VOLTAGE_COMPENSATION  0.050f  /* Voltage compensation: 50mV */

/**
 * @brief Initialize current detection
 */
void bsp_current_init(void)
{
    /* ADC is already initialized in MX_ADC1_Init() */
}

/**
 * @brief Read raw ADC value
 * @return Raw ADC value (0-4095)
 */
static uint16_t bsp_current_read_adc(void)
{
    ADC_ChannelConfTypeDef sConfig = {0};

    /* Configure ADC channel */
    sConfig.Channel = ADC_CHANNEL_14;
    sConfig.Rank = ADC_REGULAR_RANK_1;
    sConfig.SamplingTime = ADC_SAMPLETIME_239CYCLES_5;
    if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
    {
        return 0;
    }

    /* Start conversion */
    HAL_ADC_Start(&hadc1);

    /* Wait for conversion complete */
    if (HAL_ADC_PollForConversion(&hadc1, 100) == HAL_OK)
    {
        return (uint16_t)HAL_ADC_GetValue(&hadc1);
    }

    HAL_ADC_Stop(&hadc1);
    return 0;
}

/**
 * @brief Read current value
 * @return Current value in Amps (A)
 */
float bsp_current_read(void)
{
    uint16_t adc_value = bsp_current_read_adc();

    /* Convert ADC value to voltage and apply compensation */
    float voltage = ((float)adc_value / ADC_MAX_VALUE) * ADC_VOLTAGE_REF + VOLTAGE_COMPENSATION;

    /* If voltage is below threshold, return 0 */
    if (voltage < VOLTAGE_MIN_THRESHOLD)
    {
        HAL_ADC_Stop(&hadc1);
        return 0.0f;
    }

    /* Clamp voltage to max range */
    if (voltage > CURRENT_MAX_VOLTAGE)
    {
        voltage = CURRENT_MAX_VOLTAGE;
    }

    /* Convert voltage to current (5V = 200A) */
    float current = (voltage / CURRENT_MAX_VOLTAGE) * CURRENT_MAX_VALUE;

    HAL_ADC_Stop(&hadc1);

    return current;
}

/**
 * @brief Read current with all data
 * @param data: Pointer to store current data
 */
void bsp_current_read_all(bsp_current_data_t *data)
{
    if (data == NULL)
    {
        return;
    }

    /* Read ADC value */
    data->adc_value = bsp_current_read_adc();

    /* Convert ADC value to voltage and apply compensation */
    data->voltage = ((float)data->adc_value / ADC_MAX_VALUE) * ADC_VOLTAGE_REF + VOLTAGE_COMPENSATION;

    /* Clamp voltage to max range */
    if (data->voltage > CURRENT_MAX_VOLTAGE)
    {
        data->voltage = CURRENT_MAX_VOLTAGE;
    }

    /* Convert voltage to current (5V = 200A) */
    data->current = (data->voltage / CURRENT_MAX_VOLTAGE) * CURRENT_MAX_VALUE;

    HAL_ADC_Stop(&hadc1);
}

/**
 * @brief Get ADC handle
 * @return Pointer to ADC handle
 */
ADC_HandleTypeDef* bsp_current_get_adc_handle(void)
{
    return &hadc1;
}
