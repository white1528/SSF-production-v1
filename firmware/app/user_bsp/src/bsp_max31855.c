/**
 * @file bsp_max31855.c
 * @brief MAX31855 thermocouple amplifier driver
 * @note  Hardware: PA5=SCLK, PA6=MISO, PA4=CS
 */

#include "bsp_max31855.h"

/* Private variables ----------------------------------------------------------*/
static GPIO_TypeDef* CS_GPIO_PORT = GPIOA;
static uint16_t CS_GPIO_PIN = GPIO_PIN_4;

/**
 * @brief Initialize MAX31855 CS pin
 */
void bsp_max31855_init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    /* CS pin: PA4 */
    CS_GPIO_PORT = GPIOA;
    CS_GPIO_PIN = GPIO_PIN_4;

    GPIO_InitStruct.Pin = CS_GPIO_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(CS_GPIO_PORT, &GPIO_InitStruct);

    /* Set CS high (inactive) */
    HAL_GPIO_WritePin(CS_GPIO_PORT, CS_GPIO_PIN, GPIO_PIN_SET);
}

/**
 * @brief Read raw data from MAX31855
 * @param raw_data: Pointer to store 32-bit raw data
 * @return max31855_result_t: Operation result
 */
max31855_result_t bsp_max31855_read_raw(uint32_t *raw_data)
{
    if (raw_data == NULL)
    {
        return MAX31855_ERR_INVALID_PARAM;
    }

    uint8_t rx_buf[4] = {0};

    /* CS low to start transaction */
    HAL_GPIO_WritePin(CS_GPIO_PORT, CS_GPIO_PIN, GPIO_PIN_RESET);

    /* Wait at least 100ns */
    for (volatile int i = 0; i < 10; i++);

    /* Read 4 bytes via SPI */
    HAL_SPI_Receive(&hspi1, rx_buf, 4, HAL_MAX_DELAY);

    /* CS high to end transaction */
    HAL_GPIO_WritePin(CS_GPIO_PORT, CS_GPIO_PIN, GPIO_PIN_SET);

    /* Combine bytes (MSB first) */
    *raw_data = ((uint32_t)rx_buf[0] << 24) |
                ((uint32_t)rx_buf[1] << 16) |
                ((uint32_t)rx_buf[2] << 8)  |
                ((uint32_t)rx_buf[3]);

    return MAX31855_OK;
}

/**
 * @brief Read temperature from MAX31855
 * @param temperature: Pointer to store temperature value
 * @return max31855_result_t: Operation result
 */
max31855_result_t bsp_max31855_read_temperature(max31855_temperature_t *temperature)
{
    if (temperature == NULL)
    {
        return MAX31855_ERR_INVALID_PARAM;
    }

    uint32_t raw_data;
    max31855_result_t result = bsp_max31855_read_raw(&raw_data);
    if (result != MAX31855_OK)
    {
        return result;
    }

    /* Check if thermocouple is connected (Bit 16 = 1 means no connection) */
    if (raw_data & MAX31855_BIT_NO_THERMOCOUPLE)
    {
        temperature->status = MAX31855_STATUS_NO_THERMOCOUPLE;
        temperature->temperature_celsius = 0.0f;
        temperature->internal_temp_celsius = 0.0f;
        temperature->fault = MAX31855_FAULT_OPEN;
        return MAX31855_ERROR_NO_THERMOCOUPLE;
    }

    /* Check fault bits (Bits 0-2) */
    temperature->fault = 0;
    uint8_t fault_bits = raw_data & MAX31855_FAULT_MASK;
    if (fault_bits & 0x01) temperature->fault |= MAX31855_FAULT_OPEN;
    if (fault_bits & 0x02) temperature->fault |= MAX31855_FAULT_SHORT_GND;
    if (fault_bits & 0x04) temperature->fault |= MAX31855_FAULT_SHORT_VCC;

    /* Extract thermocouple temperature (D31-D18) */
    int16_t temp_raw = (int16_t)((raw_data >> 18) & 0x3FFF);
    /* Convert to signed value */
    if (temp_raw & 0x2000)
    {
        temp_raw |= 0xC000;  /* Sign extend */
    }
    temperature->temperature_celsius = temp_raw * 0.25f;

    /* Extract internal temperature (D15-D4) */
    int16_t internal_raw = (int16_t)((raw_data >> 4) & 0xFFF);
    /* Convert to signed value */
    if (internal_raw & 0x800)
    {
        internal_raw |= 0xF000;  /* Sign extend */
    }
    temperature->internal_temp_celsius = internal_raw * 0.0625f;

    /* Check if any fault */
    if (temperature->fault != 0)
    {
        temperature->status = MAX31855_STATUS_FAULT;
        return MAX31855_ERROR_FAULT;
    }

    temperature->status = MAX31855_STATUS_OK;
    return MAX31855_OK;
}

/**
 * @brief Get fault description string
 * @param fault: Fault bits
 * @return const char*: Fault description
 */
const char* bsp_max31855_get_fault_string(uint8_t fault)
{
    if (fault == 0)
    {
        return "No Fault";
    }

    if (fault & MAX31855_FAULT_OPEN)
    {
        return "Thermocouple Open";
    }
    if (fault & MAX31855_FAULT_SHORT_GND)
    {
        return "Thermocouple Short to GND";
    }
    if (fault & MAX31855_FAULT_SHORT_VCC)
    {
        return "Thermocouple Short to VCC";
    }

    return "Unknown Fault";
}
