extern volatile unsigned int ssf_upgrade_busy;
/**
 * @file pipe_temp_ctrl.c
 * @brief Pipe temperature PID control module implementation
 */

#include "pipe_temp_ctrl.h"
#include "bsp_max31855.h"
#include "bsp_heater.h"
#include "PID.h"
#include "cmsis_os.h"

extern bsp_heater_handle_t heater_handle;

/* ---- PID controller instance ---- */
static struct pid_controller s_pid;
static float s_input;
static float s_output;
static float s_setpoint;

/* ---- Control parameters ---- */
static float s_target_temp;
static float s_heating_rate;
static float s_step_temp;
static float s_start_temp;

/* ---- State ---- */
static pipe_ctrl_state_t s_state = PIPE_CTRL_IDLE;
static bool s_heater_enabled = false;
static uint32_t s_start_tick;

/* ================================================================
 * Private helpers
 * ================================================================ */

static void update_step_temp(void)
{
    if (s_heating_rate <= 0.0f) {
        s_step_temp = s_target_temp;
        return;
    }

    uint32_t elapsed_ticks = osKernelSysTick() - s_start_tick;
    float elapsed_minutes = (float)elapsed_ticks
                          / (float)osKernelSysTickFrequency
                          / 60.0f;

    float rise = s_heating_rate * elapsed_minutes;
    float computed = s_start_temp + rise;

    s_step_temp = (computed >= s_target_temp) ? s_target_temp : computed;
}

static void apply_heater(void)
{
    if (s_state == PIPE_CTRL_HEATING && s_heater_enabled) {
        uint8_t power = (uint8_t)s_output;
        if (power > 100) power = 100;
        bsp_heater_set_power(&heater_handle, power);
    } else {
        bsp_heater_set_power(&heater_handle, 0);
    }
}

/* ================================================================
 * Public API
 * ================================================================ */

void pipe_temp_ctrl_init(void)
{
    s_target_temp   = 0.0f;
    s_heating_rate  = 0.0f;
    s_step_temp     = 0.0f;
    s_start_temp    = 0.0f;
    s_input         = 0.0f;
    s_output        = 0.0f;
    s_setpoint      = 0.0f;
    s_state         = PIPE_CTRL_IDLE;
    s_heater_enabled = false;

    pid_create(&s_pid, &s_input, &s_output, &s_setpoint,
               PIPE_PID_DEFAULT_KP, PIPE_PID_DEFAULT_KI, PIPE_PID_DEFAULT_KD);
    pid_limits(&s_pid, 0.0f, 100.0f);
    pid_sample(&s_pid, PIPE_PID_SAMPLE_MS);
    pid_direction(&s_pid, E_PID_DIRECT);
    pid_manual(&s_pid);
}

void pipe_temp_ctrl_set_target(float temp_celsius)
{
    if (temp_celsius < 0.0f || temp_celsius > 1500.0f) return;
    s_target_temp = temp_celsius;
}

void pipe_temp_ctrl_set_rate(float rate_cpm)
{
    s_heating_rate = rate_cpm;
}

void pipe_temp_ctrl_set_pid(float kp, float ki, float kd)
{
    pid_tune(&s_pid, kp, ki, kd);
}

void pipe_temp_ctrl_start(void)
{
    if (ssf_upgrade_busy) return;
    if (s_state != PIPE_CTRL_IDLE) return;

    /* Snapshot current temperature as ramp baseline */
    max31855_temperature_t temp;
    max31855_result_t result = bsp_max31855_read_temperature(&temp);
    if (result == MAX31855_OK) {
        s_start_temp = temp.temperature_celsius;
        s_input      = temp.temperature_celsius;
    } else {
        s_state = PIPE_CTRL_FAULT;
        return;
    }

    s_step_temp = s_start_temp;
    s_setpoint  = s_step_temp;
    s_output    = 0.0f;
    s_start_tick = osKernelSysTick();

    bsp_heater_enable(&heater_handle);
    s_heater_enabled = true;
    pid_auto(&s_pid);
    s_state = PIPE_CTRL_HEATING;
}

void pipe_temp_ctrl_stop(void)
{
    pid_manual(&s_pid);
    bsp_heater_set_power(&heater_handle, 0);
    bsp_heater_disable(&heater_handle);
    s_heater_enabled = false;
    s_state = PIPE_CTRL_IDLE;
    s_output = 0.0f;
}

void pipe_temp_ctrl_get_status(pipe_temp_status_t *status)
{
    if (status == NULL) return;

    max31855_temperature_t temp;
    max31855_result_t result = bsp_max31855_read_temperature(&temp);
    if (result == MAX31855_OK) {
        status->current_temp = temp.temperature_celsius;
    } else {
        status->current_temp = -999.0f;
    }

    status->target_temp    = s_target_temp;
    status->step_temp      = s_step_temp;
    status->heating_rate   = s_heating_rate;
    status->pid_output     = s_output;
    status->heater_power   = (uint8_t)s_output;
    status->state          = s_state;
    status->heater_enabled = s_heater_enabled;
    status->kp = s_pid.Kp;
    status->ki = s_pid.Ki;
    status->kd = s_pid.Kd;
}

void pipe_temp_ctrl_get_pid(float *kp, float *ki, float *kd)
{
    if (kp) *kp = s_pid.Kp;
    if (ki) *ki = s_pid.Ki;
    if (kd) *kd = s_pid.Kd;
}

/* ================================================================
 * FreeRTOS Task
 * ================================================================ */

void pipe_temp_ctrl_task(void const *argument)
{
    (void)argument;

    for (;;) {
        osDelay(PIPE_PID_SAMPLE_MS);

        if (ssf_upgrade_busy || s_state != PIPE_CTRL_HEATING) continue;

        /* Read real-time temperature */
        max31855_temperature_t temp;
        max31855_result_t result = bsp_max31855_read_temperature(&temp);

        if (result == MAX31855_ERROR_FAULT ||
            result == MAX31855_ERROR_NO_THERMOCOUPLE) {
            pipe_temp_ctrl_stop();
            s_state = PIPE_CTRL_FAULT;
            continue;
        }

        if (result != MAX31855_OK) continue;

        s_input = temp.temperature_celsius;

        /* Advance ramp setpoint */
        update_step_temp();
        s_setpoint = s_step_temp;

        /* Run PID */
        if (pid_need_compute(&s_pid)) {
            pid_compute(&s_pid);
            taskENTER_CRITICAL();
            if (!ssf_upgrade_busy) apply_heater();
            taskEXIT_CRITICAL();
        }
    }
}
