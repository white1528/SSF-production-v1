/**
 * @file bsp_motor.c
 * @brief Motor driver BSP (Board Support Package) layer implementation
 * @note DC Motor: PD3=Forward, PD4=Backward
 *       Brushless Motor: PB11=Power, PB10=Direction
 */

#include "bsp_motor.h"
#include "bsp_limit_switch.h"
#include "lift_feedback.h"

static volatile uint32_t lift_position, lift_edges, lift_invalid;
static unsigned lift_ab;
static uint32_t lift_zero, lift_rate_ms, lift_rate_edges, lift_rate;
static uint32_t lift_sample_edges, lift_sample_ms, lift_rate_invalid;
static bool lift_sample_valid;
/* 39:1 reduction, one encoder cycle per motor revolution, four edges per cycle. */
static const uint32_t lift_cpr = 156;
static const uint32_t lift_min_edges = 0;
static const uint32_t lift_timeout = 60000;
static const int lift_sign = 1;
static volatile bool lift_homed;
static uint32_t lift_home_ms;
static bool lift_home_pending;
static lift_feedback_t lift_feedback;
static bsp_brushless_motor_handle_t *lift_motor;
static unsigned lift_read_ab(void)
{
    uint32_t pins = GPIOE->IDR;
    return ((pins & GPIO_PIN_13) ? 2u : 0u) | ((pins & GPIO_PIN_11) ? 1u : 0u);
}
void bsp_lift_encoder_irq(void)
{
    unsigned next = lift_read_ab();
    int step = lift_step(lift_ab, next);

    if((lift_ab ^ next) == 3u)
    {
        lift_invalid++;
        lift_homed = false;
    }

    if(step)
    {
        lift_position += (uint32_t)(step * lift_sign);
        lift_edges++;
    }

    lift_ab = next;
}
static void lift_reset_rate(void)
{
    lift_rate_ms = HAL_GetTick();
    lift_rate_edges = lift_edges;
    lift_rate_invalid = lift_invalid;
    lift_rate = 0;
    lift_sample_valid = false;
}
void bsp_lift_get_status(bsp_lift_status_t *s)
{
    uint32_t mask = __get_PRIMASK();
    __disable_irq();
    s->counts = (int32_t)(lift_position - lift_zero);
    s->edges = lift_edges;
    s->invalid_transitions = lift_invalid;
    s->edges_per_second = lift_rate;
    s->counts_per_rev = lift_cpr;
    s->min_edges = lift_min_edges;
    s->timeout_ms = lift_timeout;
    s->direction_sign = lift_sign;
    s->fault = lift_feedback.fault;
    s->homed = lift_homed;
    s->speed_valid = lift_cpr && lift_sample_valid && lift_invalid == lift_rate_invalid &&
                     (uint32_t)(HAL_GetTick() - lift_rate_ms) <= 2000;
    s->speed_mm_s = s->speed_valid ? (double)lift_sample_edges * 10000.0 / lift_sample_ms / lift_cpr : 0.0;
    __set_PRIMASK(mask);
}
bool bsp_lift_clear_fault(void)
{
    uint32_t mask = __get_PRIMASK();
    bool ok = false;
    __disable_irq();

    if(lift_motor && !lift_motor->power_on)
    {
        lift_feedback.fault = 0;
        lift_reset_rate();
        lift_homed = false;
        lift_home_pending = false;
        ok = true;
    }

    __set_PRIMASK(mask);
    return ok;
}
unsigned bsp_lift_monitor(bool down, bool up)
{
    uint32_t mask = __get_PRIMASK(), now = HAL_GetTick();
    unsigned event = 0;
    __disable_irq();

    if(now - lift_rate_ms >= 100)
    {
        lift_sample_edges = lift_edges - lift_rate_edges;
        lift_sample_ms = now - lift_rate_ms;
        lift_sample_valid = (lift_invalid == lift_rate_invalid);
        lift_rate_invalid = lift_invalid;
        lift_rate = (uint32_t)((uint64_t)lift_sample_edges * 1000 / lift_sample_ms);
        lift_rate_edges = lift_edges;
        lift_rate_ms = now;
    }

    if(lift_motor && lift_motor->power_on && !lift_feedback.fault)
    {
        event = lift_check(&lift_feedback, now, lift_edges, 0, 1500, 1000, lift_timeout, lift_min_edges);

        if(event)
        {
            bsp_brushless_motor_stop(lift_motor);
            lift_homed = false;
        }
    }

    /* Reference only when stopped at a stable, unambiguous lower limit. */
    if(lift_motor && !lift_motor->power_on && down && !up && !lift_feedback.fault)
    {
        if(!lift_home_pending)
        {
            lift_home_pending = true;
            lift_home_ms = now;
        }

        if(now - lift_home_ms >= 100)
        {
            lift_zero = lift_position;
            lift_homed = true;
        }
    }
    else
    {
        lift_home_pending = false;
    }

    if(down && up)
    {
        lift_homed = false;
    }

    __set_PRIMASK(mask);
    return event;
}


/* ==================== Private Definitions ==================== */

/* DC Motor GPIO pins */
#define DC_MOTOR_FORWARD_PIN   GPIO_PIN_3   /* PD3 */
#define DC_MOTOR_BACKWARD_PIN  GPIO_PIN_4   /* PD4 */
#define DC_MOTOR_GPIO_PORT     GPIOD

/* Brushless Motor GPIO pins */
#define BRUSHLESS_POWER_PIN    GPIO_PIN_11  /* PB11 */
#define BRUSHLESS_DIR_PIN      GPIO_PIN_10  /* PB10 */
#define BRUSHLESS_GPIO_PORT    GPIOB

/* ==================== DC Motor Functions ==================== */

/**
 * @brief Initialize DC motor
 * @param handle: Pointer to DC motor handle
 * @return motor_result_t: Operation result
 */
motor_result_t bsp_dc_motor_init(bsp_dc_motor_handle_t *handle)
{
    if (handle == NULL)
    {
        return MOTOR_ERR_INVALID_PARAM;
    }

    /* Initialize handle */
    handle->state = MOTOR_STATE_STOP;
    handle->command = DC_MOTOR_STOP;
    handle->speed_percent = 0;
    handle->initialized = true;

    /* Set initial GPIO state: both pins low (motor stopped) */
    HAL_GPIO_WritePin(DC_MOTOR_GPIO_PORT, DC_MOTOR_FORWARD_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(DC_MOTOR_GPIO_PORT, DC_MOTOR_BACKWARD_PIN, GPIO_PIN_RESET);

    return MOTOR_OK;
}

/**
 * @brief Control DC motor direction and speed
 * @param handle: Pointer to DC motor handle
 * @param command: Motor command (ON/OFF/STOP)
 * @param speed: Speed percentage (0-100)
 * @return motor_result_t: Operation result
 */
motor_result_t bsp_dc_motor_control(bsp_dc_motor_handle_t *handle, dc_motor_cmd_t command, uint8_t speed)
{
    if (handle == NULL || !handle->initialized)
    {
        return MOTOR_ERR_NOT_INITIALIZED;
    }

    if (speed > 100)
    {
        return MOTOR_ERR_INVALID_PARAM;
    }

    /* Update handle */
    handle->command = command;
    handle->speed_percent = speed;

    /* Control GPIO based on command */
    switch (command)
    {
        case DC_MOTOR_OFF:
            /* OFF: PD3=LOW, PD4=HIGH */
            HAL_GPIO_WritePin(DC_MOTOR_GPIO_PORT, DC_MOTOR_FORWARD_PIN, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(DC_MOTOR_GPIO_PORT, DC_MOTOR_BACKWARD_PIN, GPIO_PIN_SET);
            handle->state = (speed > 0) ? MOTOR_STATE_RUNNING : MOTOR_STATE_STOP;
            break;

        case DC_MOTOR_ON:
            /* ON: PD3=HIGH, PD4=LOW */
            HAL_GPIO_WritePin(DC_MOTOR_GPIO_PORT, DC_MOTOR_FORWARD_PIN, GPIO_PIN_SET);
            HAL_GPIO_WritePin(DC_MOTOR_GPIO_PORT, DC_MOTOR_BACKWARD_PIN, GPIO_PIN_RESET);
            handle->state = (speed > 0) ? MOTOR_STATE_RUNNING : MOTOR_STATE_STOP;
            break;

        case DC_MOTOR_STOP:
        default:
            /* Stop: both pins low */
            HAL_GPIO_WritePin(DC_MOTOR_GPIO_PORT, DC_MOTOR_FORWARD_PIN, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(DC_MOTOR_GPIO_PORT, DC_MOTOR_BACKWARD_PIN, GPIO_PIN_RESET);
            handle->state = MOTOR_STATE_STOP;
            break;
    }

    return MOTOR_OK;
}

/**
 * @brief Stop DC motor
 * @param handle: Pointer to DC motor handle
 * @return motor_result_t: Operation result
 */
motor_result_t bsp_dc_motor_stop(bsp_dc_motor_handle_t *handle)
{
    return bsp_dc_motor_control(handle, DC_MOTOR_STOP, 0);
}

/**
 * @brief Get DC motor status
 * @param handle: Pointer to DC motor handle
 * @param state: Pointer to store motor state
 * @param command: Pointer to store motor command
 * @param speed: Pointer to store speed percentage
 * @return motor_result_t: Operation result
 */
motor_result_t bsp_dc_motor_get_status(bsp_dc_motor_handle_t *handle,
                                       motor_state_t *state,
                                       dc_motor_cmd_t *command,
                                       uint8_t *speed)
{
    if (handle == NULL || !handle->initialized)
    {
        return MOTOR_ERR_NOT_INITIALIZED;
    }

    if (state != NULL)
    {
        *state = handle->state;
    }

    if (command != NULL)
    {
        *command = handle->command;
    }

    if (speed != NULL)
    {
        *speed = handle->speed_percent;
    }

    return MOTOR_OK;
}

/* ==================== Brushless Motor Functions ==================== */

/**
 * @brief Initialize brushless motor
 * @param handle: Pointer to brushless motor handle
 * @return motor_result_t: Operation result
 */
motor_result_t bsp_brushless_motor_init(bsp_brushless_motor_handle_t *handle)
{
    if (handle == NULL)
    {
        return MOTOR_ERR_INVALID_PARAM;
    }

    lift_motor = handle;
    lift_reset_rate();
    lift_ab = lift_read_ab();
    /* Initialize handle */
    handle->state = MOTOR_STATE_STOP;
    handle->direction = MOTOR_DIR_UP;
    handle->power_on = false;
    handle->initialized = true;

    /* Set initial GPIO state: power off, UP direction */
    HAL_GPIO_WritePin(BRUSHLESS_GPIO_PORT, BRUSHLESS_POWER_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(BRUSHLESS_GPIO_PORT, BRUSHLESS_DIR_PIN, GPIO_PIN_RESET);  /* UP */

    return MOTOR_OK;
}

/**
 * @brief Control brushless motor
 * @param handle: Pointer to brushless motor handle
 * @param power: Power on/off
 * @param direction: Motor direction (UP/DOWN)
 * @return motor_result_t: Operation result
 */
static motor_result_t lift_control_locked(bsp_brushless_motor_handle_t *handle,
        bool power,
        motor_dir_t direction)
{
    if (handle == NULL || !handle->initialized)
    {
        return MOTOR_ERR_NOT_INITIALIZED;
    }

    if(power)
    {
        if(direction != MOTOR_DIR_UP && direction != MOTOR_DIR_DOWN)
        {
            return MOTOR_ERR_INVALID_PARAM;
        }

        if(lift_feedback.fault || !bsp_brushless_motor_check_limit(direction))
        {
            return MOTOR_ERR_FEEDBACK;
        }

        if(handle->power_on && handle->direction != direction)
        {
            return MOTOR_ERR_INVALID_PARAM;
        }

        /* Repeated same-direction commands must not reset protection timers. */
        if(!handle->power_on)
        {
            lift_reset_rate();
            lift_start(&lift_feedback, HAL_GetTick(), lift_edges);
        }
    }

    /* Update handle */
    handle->power_on = power;
    handle->direction = direction;

    if (power)
    {
        /* Set direction pin first */
        if (direction == MOTOR_DIR_UP)
        {
            HAL_GPIO_WritePin(BRUSHLESS_GPIO_PORT, BRUSHLESS_DIR_PIN, GPIO_PIN_SET);  /* UP */
        }
        else
        {
            HAL_GPIO_WritePin(BRUSHLESS_GPIO_PORT, BRUSHLESS_DIR_PIN, GPIO_PIN_RESET);  /* DOWN */
        }

        /* Then enable power */
        HAL_GPIO_WritePin(BRUSHLESS_GPIO_PORT, BRUSHLESS_POWER_PIN, GPIO_PIN_SET);
        handle->state = MOTOR_STATE_RUNNING;
    }
    else
    {
        /* Power off first, then direction pin can be set */
        HAL_GPIO_WritePin(BRUSHLESS_GPIO_PORT, BRUSHLESS_POWER_PIN, GPIO_PIN_RESET);
        handle->state = MOTOR_STATE_STOP;
    }

    return MOTOR_OK;
}

/**
 * @brief Start brushless motor (power on)
 * @param handle: Pointer to brushless motor handle
 * @param direction: Motor direction
 * @return motor_result_t: Operation result
 */
motor_result_t bsp_brushless_motor_start(bsp_brushless_motor_handle_t *handle, motor_dir_t direction)
{
    return bsp_brushless_motor_control(handle, true, direction);
}

/**
 * @brief Stop brushless motor (power off)
 * @param handle: Pointer to brushless motor handle
 * @return motor_result_t: Operation result
 */
motor_result_t bsp_brushless_motor_stop(bsp_brushless_motor_handle_t *handle)
{
    return bsp_brushless_motor_control(handle, false, MOTOR_DIR_UP);
}

/**
 * @brief Get brushless motor status
 * @param handle: Pointer to brushless motor handle
 * @param state: Pointer to store motor state
 * @param direction: Pointer to store motor direction
 * @param power: Pointer to store power state
 * @return motor_result_t: Operation result
 */
motor_result_t bsp_brushless_motor_get_status(bsp_brushless_motor_handle_t *handle,
        motor_state_t *state,
        motor_dir_t *direction,
        bool *power)
{
    if (handle == NULL || !handle->initialized)
    {
        return MOTOR_ERR_NOT_INITIALIZED;
    }

    if (state != NULL)
    {
        *state = handle->state;
    }

    if (direction != NULL)
    {
        *direction = handle->direction;
    }

    if (power != NULL)
    {
        *power = handle->power_on;
    }

    return MOTOR_OK;
}

motor_result_t bsp_brushless_motor_control(bsp_brushless_motor_handle_t *handle, bool power, motor_dir_t direction)
{
    uint32_t mask = __get_PRIMASK();
    motor_result_t result;
    __disable_irq();
    result = lift_control_locked(handle, power, direction);
    __set_PRIMASK(mask);
    return result;
}
