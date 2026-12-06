/**
 * @file bsp_max31855.h
 * @brief MAX31855 thermocouple amplifier driver
 * @note  Hardware: PA5=SCLK, PA6=MISO, PA4=CS
 */

#ifndef BSP_MAX31855_H
#define BSP_MAX31855_H

#include "main.h"
#include <stdint.h>

/* ==================== Type Definitions ==================== */

/* MAX31855 temperature data structure */
typedef struct
{
    float temperature_celsius;       /* Thermocouple temperature (°C) */
    float internal_temp_celsius;     /* Cold junction / internal temperature (°C) */
    uint8_t fault;                   /* Fault bits */
    uint8_t status;                  /* Status (OK/No Thermocouple/Fault) */
} max31855_temperature_t;

/* MAX31855 status */
typedef enum
{
    MAX31855_STATUS_OK = 0,
    MAX31855_STATUS_NO_THERMOCOUPLE,
    MAX31855_STATUS_FAULT
} max31855_status_t;

/* MAX31855 result codes */
typedef enum
{
    MAX31855_OK = 0,
    MAX31855_ERR_INVALID_PARAM = -1,
    MAX31855_ERR_NOT_INITIALIZED = -2,
    MAX31855_ERROR_NO_THERMOCOUPLE = -3,
    MAX31855_ERROR_FAULT = -4,
    MAX31855_ERROR_TIMEOUT = -5,
    MAX31855_ERROR_UNKNOWN = -100
} max31855_result_t;

/* Fault bits detection (according to MAX31855 datasheet) */
/* Bit 0-2: Fault flags, Bit 16: Thermocouple disconnect */
#define MAX31855_FAULT_MASK    (0x07)       /* Bits 0-2: Fault flags */
#define MAX31855_BIT_NO_THERMOCOUPLE (1 << 16)  /* Bit 16: No thermocouple connected */

/* Fault bits (user-friendly mask) */
#define MAX31855_FAULT_OPEN      (1 << 0)   /* Thermocouple open */
#define MAX31855_FAULT_SHORT_GND (1 << 1)   /* Thermocouple short to GND */
#define MAX31855_FAULT_SHORT_VCC (1 << 2)   /* Thermocouple short to VCC */

/* ==================== Function Prototypes ==================== */

/**
 * @brief Initialize MAX31855 CS pin
 */
void bsp_max31855_init(void);

/**
 * @brief Read raw 32-bit data from MAX31855
 * @param raw_data: Pointer to store raw data
 * @return max31855_result_t: Operation result
 */
max31855_result_t bsp_max31855_read_raw(uint32_t *raw_data);

/**
 * @brief Read temperature from MAX31855
 * @param temperature: Pointer to store temperature data
 * @return max31855_result_t: Operation result
 */
max31855_result_t bsp_max31855_read_temperature(max31855_temperature_t *temperature);

/**
 * @brief Get fault description string
 * @param fault: Fault bits
 * @return const char*: Fault description string
 */
const char *bsp_max31855_get_fault_string(uint8_t fault);

#endif /* BSP_MAX31855_H */
