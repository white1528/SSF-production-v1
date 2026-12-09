/**
 * @file bsp_motor.c
 * @brief Motor driver BSP (Board Support Package) layer implementation
 * @note DC Motor: PD3=Forward, PD4=Backward
 *       Brushless Motor: PB11=Power, PB10=Direction
 */

#include "bsp_motor.h"
#include "bsp_limit_switch.h"
#include "lift_feedback.h"

/* 编码器中断更新计数和相位，任务通过关中断读取快照并更新测速、归零及保护状态。 */
static struct {
    volatile uint32_t position; /* 编码器中断按方向增减的累计位置，使用无符号回绕。 */
    volatile uint32_t edges;    /* 编码器中断累计的有效边沿数，与运动方向无关。 */
    volatile uint32_t invalid;  /* A、B 两相同时变化的非法跳变累计次数。 */
    unsigned ab;                /* 上次读取的 A、B 相组合，供中断判断方向。 */

    uint32_t rate_ms;           /* 上次采样的系统毫秒时刻，也是下一测速窗口的起点。 */
    uint32_t rate_edges;        /* 测速窗口起点的累计有效边沿数。 */
    uint32_t rate;              /* 最近一次计算的有效边沿率，单位为边沿/秒。 */
    uint32_t sample_edges;      /* 最近一个已完成测速窗口内的有效边沿数。 */
    uint32_t sample_ms;         /* 最近一个已完成测速窗口的实际时长，单位 ms。 */
    uint32_t rate_invalid;      /* 测速窗口起点的非法跳变累计次数。 */
    bool sample_valid;          /* 最近完成的测速窗口内无非法跳变，重置测速时清除。 */

    uint32_t zero;              /* 停在稳定下限位时锁存的位置计数，作为相对位置零点。 */
    volatile bool homed;        /* 已建立位置基准，非法跳变或限位冲突时清除。 */
    uint32_t home_ms;           /* 首次满足归零条件的系统毫秒时刻，用于限位稳态确认。 */
    bool home_pending;          /* 已开始下限位稳定计时，归零条件中断时清除。 */

    lift_feedback_t feedback;   /* 反馈保护的计时、测速窗口和锁存故障状态。 */
    bsp_brushless_motor_handle_t *motor; /* 初始化时关联的升降电机句柄，供保护路径停机。 */
} s_lift;
/* 39:1 reduction, one encoder cycle per motor revolution, four edges per cycle. */
static const uint32_t lift_cpr = 156;
static const uint32_t lift_min_edges = 31; /* Edges per second, approximately 2 mm/s. */
static const uint32_t lift_timeout = 60000;
static const int lift_sign = 1;

static unsigned lift_read_ab(void)
{
    uint32_t pins = GPIOE->IDR;
    return ((pins & GPIO_PIN_13) ? 2u : 0u) | ((pins & GPIO_PIN_11) ? 1u : 0u);
}
void bsp_lift_encoder_irq(void)
{
    unsigned next = lift_read_ab();
    int step = lift_step(s_lift.ab, next);

    if((s_lift.ab ^ next) == 3u)
    {
        s_lift.invalid++;
        s_lift.homed = false;
    }

    if(step)
    {
        s_lift.position += (uint32_t)(step * lift_sign);
        s_lift.edges++;
    }

    s_lift.ab = next;
}
static void lift_reset_rate(void)
{
    s_lift.rate_ms = HAL_GetTick();
    s_lift.rate_edges = s_lift.edges;
    s_lift.rate_invalid = s_lift.invalid;
    s_lift.rate = 0;
    s_lift.sample_valid = false;
}
void bsp_lift_get_status(bsp_lift_status_t *s)
{
    uint32_t mask = __get_PRIMASK();
    __disable_irq();
    s->counts = (int32_t)(s_lift.position - s_lift.zero);
    s->edges = s_lift.edges;
    s->invalid_transitions = s_lift.invalid;
    s->edges_per_second = s_lift.rate;
    s->counts_per_rev = lift_cpr;
    s->min_edges = lift_min_edges;
    s->timeout_ms = lift_timeout;
    s->direction_sign = lift_sign;
    s->fault = s_lift.feedback.fault;
    s->homed = s_lift.homed;
    s->speed_mm_s = -1.0;
    if (lift_cpr && s_lift.sample_valid && s_lift.invalid == s_lift.rate_invalid &&
        (uint32_t)(HAL_GetTick() - s_lift.rate_ms) <= 2000)
    {
        s->speed_mm_s = (double)s_lift.sample_edges * 10000.0 / s_lift.sample_ms / lift_cpr;
    }
    __set_PRIMASK(mask);
}
bool bsp_lift_clear_fault(void)
{
    uint32_t mask = __get_PRIMASK();
    bool ok = false;
    __disable_irq();

    if(s_lift.motor && !s_lift.motor->power_on)
    {
        s_lift.feedback.fault = 0;
        lift_reset_rate();
        s_lift.homed = false;
        s_lift.home_pending = false;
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

    if(now - s_lift.rate_ms >= 100)
    {
        s_lift.sample_edges = s_lift.edges - s_lift.rate_edges;
        s_lift.sample_ms = now - s_lift.rate_ms;
        s_lift.sample_valid = (s_lift.invalid == s_lift.rate_invalid);
        s_lift.rate_invalid = s_lift.invalid;
        s_lift.rate = (uint32_t)((uint64_t)s_lift.sample_edges * 1000 / s_lift.sample_ms);
        s_lift.rate_edges = s_lift.edges;
        s_lift.rate_ms = now;
    }

    if(s_lift.motor && s_lift.motor->power_on && !s_lift.feedback.fault)
    {
        event = lift_check(&s_lift.feedback, now, s_lift.edges, 1500, 1000, 500, lift_timeout, lift_min_edges);

        if(event)
        {
            bsp_brushless_motor_stop(s_lift.motor);
            s_lift.homed = false;
        }
    }

    /* Reference only when stopped at a stable, unambiguous lower limit. */
    if(s_lift.motor && !s_lift.motor->power_on && down && !up && !s_lift.feedback.fault)
    {
        if(!s_lift.home_pending)
        {
            s_lift.home_pending = true;
            s_lift.home_ms = now;
        }

        if(now - s_lift.home_ms >= 100)
        {
            s_lift.zero = s_lift.position;
            s_lift.homed = true;
        }
    }
    else
    {
        s_lift.home_pending = false;
    }

    if(down && up)
    {
        s_lift.homed = false;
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

    s_lift.motor = handle;
    lift_reset_rate();
    s_lift.ab = lift_read_ab();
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

        if(s_lift.feedback.fault || !bsp_brushless_motor_check_limit(direction))
        {
            return MOTOR_ERR_FEEDBACK;
        }

        /* Keep protection timers running while driven, including on reversal. */
        if(!handle->power_on)
        {
            lift_reset_rate();
            lift_start(&s_lift.feedback, HAL_GetTick(), s_lift.edges);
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
