extern volatile unsigned int ssf_upgrade_busy;
/**
 * @file bsp_solenoid.c
 * @brief Solenoid valve driver BSP layer implementation
 */

#include "bsp_solenoid.h"
#include "main.h"

/* GPIO pins for solenoid valves */
static const uint16_t solenoid_pins[SOLENOID_MAX] = {
    GPIO_PIN_12,  /* SOLENOID_VALVE_1 -> PD12 */
    GPIO_PIN_14   /* SOLENOID_VALVE_2 -> PD14 */
};

/* GPIO ports for solenoid valves */
static GPIO_TypeDef* solenoid_ports[SOLENOID_MAX] = {
    GPIOD,        /* SOLENOID_VALVE_1 */
    GPIOD         /* SOLENOID_VALVE_2 */
};

/* Current states */
static bool solenoid_states[SOLENOID_MAX] = { false, false };

void bsp_solenoid_init(void)
{
    for (int i = 0; i < SOLENOID_MAX; i++)
    {
        solenoid_states[i] = false;
        HAL_GPIO_WritePin(solenoid_ports[i], solenoid_pins[i], GPIO_PIN_RESET);
    }
}

void bsp_solenoid_on(solenoid_valve_t valve)
{
    if (ssf_upgrade_busy) return;
    if (valve < SOLENOID_MAX)
    {
        HAL_GPIO_WritePin(solenoid_ports[valve], solenoid_pins[valve], GPIO_PIN_SET);
        solenoid_states[valve] = true;
    }
}

void bsp_solenoid_off(solenoid_valve_t valve)
{
    if (valve < SOLENOID_MAX)
    {
        HAL_GPIO_WritePin(solenoid_ports[valve], solenoid_pins[valve], GPIO_PIN_RESET);
        solenoid_states[valve] = false;
    }
}

bool bsp_solenoid_get_state(solenoid_valve_t valve)
{
    if (valve < SOLENOID_MAX)
    {
        return solenoid_states[valve];
    }
    return false;
}
