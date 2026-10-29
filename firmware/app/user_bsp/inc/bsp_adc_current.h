/**
 * @file bsp_adc_current.h
 * @brief Current detection BSP (Board Support Package) layer
 * @note ADC1_IN14 (PC4): 5V = 200A
 */

#ifndef __BSP_ADC_CURRENT_H
#define __BSP_ADC_CURRENT_H

#include "main.h"
#include <stdint.h>

/**
 * @brief Current detection result structure
 */
typedef struct {
    uint16_t adc_value;      /* Raw ADC value (0-4095) */
    float voltage;            /* Voltage (V) */
    float current;            /* Current (A) */
} bsp_current_data_t;

/**
 * @brief Initialize current detection
 */
void bsp_current_init(void);

/**
 * @brief Read current value
 * @return Current value in Amps (A)
 */
float bsp_current_read(void);

/**
 * @brief Read current with all data
 * @param data: Pointer to store current data
 */
void bsp_current_read_all(bsp_current_data_t *data);

/**
 * @brief Get ADC handle
 * @return Pointer to ADC handle
 */
ADC_HandleTypeDef* bsp_current_get_adc_handle(void);

#endif /* __BSP_ADC_CURRENT_H */
