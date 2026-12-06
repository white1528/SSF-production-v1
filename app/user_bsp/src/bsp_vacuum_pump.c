extern volatile unsigned int ssf_upgrade_busy;
/**
 * @file bsp_vacuum_pump.c
 * @brief Vacuum pump driver BSP layer implementation
 */

#include "bsp_vacuum_pump.h"
#include "main.h"

#define VACUUM_PUMP_PORT GPIOD
#define VACUUM_PUMP_PIN  GPIO_PIN_15

static bool vacuum_pump_state = false;

void bsp_vacuum_pump_init(void)
{
    vacuum_pump_state = false;
    HAL_GPIO_WritePin(VACUUM_PUMP_PORT, VACUUM_PUMP_PIN, GPIO_PIN_RESET);
}

void bsp_vacuum_pump_on(void)
{
    if (ssf_upgrade_busy) return;
    HAL_GPIO_WritePin(VACUUM_PUMP_PORT, VACUUM_PUMP_PIN, GPIO_PIN_SET);
    vacuum_pump_state = true;
}

void bsp_vacuum_pump_off(void)
{
    HAL_GPIO_WritePin(VACUUM_PUMP_PORT, VACUUM_PUMP_PIN, GPIO_PIN_RESET);
    vacuum_pump_state = false;
}

bool bsp_vacuum_pump_get_state(void)
{
    return vacuum_pump_state;
}
