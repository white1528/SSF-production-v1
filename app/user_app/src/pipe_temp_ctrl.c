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

/* PID 保存输入、输出和设定值的地址，温控启动时记录升温起点及时间。 */
static struct {
    struct pid_controller pid; /* 管路温控 PID 实例，初始化时绑定下面三个成员。 */
    float input;               /* 热电偶实测温度，单位 °C。 */
    float output;              /* PID 输出功率百分比，限幅为 0～100。 */
    float setpoint;            /* 本轮计算使用的温度设定值，单位 °C。 */

    float target_temp;         /* 上位机设置的最终目标温度，单位 °C。 */
    float heating_rate;        /* 升温速率，单位 °C/min，非正值时直接使用最终目标。 */
    float step_temp;           /* 当前斜坡目标温度，供本轮 PID 使用，单位 °C。 */
    float start_temp;          /* 启动时采样的温度，作为斜坡起点，单位 °C。 */
    uint32_t start_tick;       /* 启动时的系统节拍，用于计算升温经过时间。 */

    pipe_ctrl_state_t state;   /* 管路温控状态，切换于启动、停止及传感器故障路径。 */
    bool heater_enabled;       /* 加热输出使能标志，由启动和停止路径更新。 */
} s_pipe = { .state = PIPE_CTRL_IDLE };

/* ================================================================
 * Private helpers
 * ================================================================ */

static void update_step_temp(void)
{
    if (s_pipe.heating_rate <= 0.0f) {
        s_pipe.step_temp = s_pipe.target_temp;
        return;
    }

    uint32_t elapsed_ticks = osKernelSysTick() - s_pipe.start_tick;
    float elapsed_minutes = (float)elapsed_ticks
                          / (float)osKernelSysTickFrequency
                          / 60.0f;

    float rise = s_pipe.heating_rate * elapsed_minutes;
    float computed = s_pipe.start_temp + rise;

    s_pipe.step_temp = (computed >= s_pipe.target_temp) ? s_pipe.target_temp : computed;
}

static void apply_heater(void)
{
    if (s_pipe.state == PIPE_CTRL_HEATING && s_pipe.heater_enabled) {
        uint8_t power = (uint8_t)s_pipe.output;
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
    s_pipe.target_temp    = 0.0f;
    s_pipe.heating_rate   = 0.0f;
    s_pipe.step_temp      = 0.0f;
    s_pipe.start_temp     = 0.0f;
    s_pipe.input          = 0.0f;
    s_pipe.output         = 0.0f;
    s_pipe.setpoint       = 0.0f;
    s_pipe.state          = PIPE_CTRL_IDLE;
    s_pipe.heater_enabled = false;

    pid_create(&s_pipe.pid, &s_pipe.input, &s_pipe.output, &s_pipe.setpoint,
               PIPE_PID_DEFAULT_KP, PIPE_PID_DEFAULT_KI, PIPE_PID_DEFAULT_KD);
    pid_limits(&s_pipe.pid, 0.0f, 100.0f);
    pid_sample(&s_pipe.pid, PIPE_PID_SAMPLE_MS);
    pid_direction(&s_pipe.pid, E_PID_DIRECT);
    pid_manual(&s_pipe.pid);
}

void pipe_temp_ctrl_set_target(float temp_celsius)
{
    if (temp_celsius < 0.0f || temp_celsius > 1500.0f) return;
    s_pipe.target_temp = temp_celsius;
}

void pipe_temp_ctrl_set_rate(float rate_cpm)
{
    s_pipe.heating_rate = rate_cpm;
}

void pipe_temp_ctrl_set_pid(float kp, float ki, float kd)
{
    pid_tune(&s_pipe.pid, kp, ki, kd);
}

void pipe_temp_ctrl_start(void)
{
    if (ssf_upgrade_busy) return;
    if (s_pipe.state != PIPE_CTRL_IDLE) return;

    /* Snapshot current temperature as ramp baseline */
    max31855_temperature_t temp;
    max31855_result_t result = bsp_max31855_read_temperature(&temp);
    if (result == MAX31855_OK) {
        s_pipe.start_temp = temp.temperature_celsius;
        s_pipe.input      = temp.temperature_celsius;
    } else {
        s_pipe.state = PIPE_CTRL_FAULT;
        return;
    }

    s_pipe.step_temp  = s_pipe.start_temp;
    s_pipe.setpoint   = s_pipe.step_temp;
    s_pipe.output     = 0.0f;
    s_pipe.start_tick = osKernelSysTick();

    bsp_heater_enable(&heater_handle);
    s_pipe.heater_enabled = true;
    pid_auto(&s_pipe.pid);
    s_pipe.state = PIPE_CTRL_HEATING;
}

void pipe_temp_ctrl_stop(void)
{
    pid_manual(&s_pipe.pid);
    bsp_heater_set_power(&heater_handle, 0);
    bsp_heater_disable(&heater_handle);
    s_pipe.heater_enabled = false;
    s_pipe.state = PIPE_CTRL_IDLE;
    s_pipe.output = 0.0f;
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

    status->target_temp    = s_pipe.target_temp;
    status->step_temp      = s_pipe.step_temp;
    status->heating_rate   = s_pipe.heating_rate;
    status->pid_output     = s_pipe.output;
    status->heater_power   = (uint8_t)s_pipe.output;
    status->state          = s_pipe.state;
    status->heater_enabled = s_pipe.heater_enabled;
    status->kp = s_pipe.pid.Kp;
    status->ki = s_pipe.pid.Ki;
    status->kd = s_pipe.pid.Kd;
}

void pipe_temp_ctrl_get_pid(float *kp, float *ki, float *kd)
{
    if (kp) *kp = s_pipe.pid.Kp;
    if (ki) *ki = s_pipe.pid.Ki;
    if (kd) *kd = s_pipe.pid.Kd;
}

/* ================================================================
 * FreeRTOS Task
 * ================================================================ */

void pipe_temp_ctrl_task(void const *argument)
{
    (void)argument;

    for (;;) {
        osDelay(PIPE_PID_SAMPLE_MS);

        if (ssf_upgrade_busy || s_pipe.state != PIPE_CTRL_HEATING) continue;

        /* Read real-time temperature */
        max31855_temperature_t temp;
        max31855_result_t result = bsp_max31855_read_temperature(&temp);

        if (result == MAX31855_ERROR_FAULT ||
            result == MAX31855_ERROR_NO_THERMOCOUPLE) {
            pipe_temp_ctrl_stop();
            s_pipe.state = PIPE_CTRL_FAULT;
            continue;
        }

        if (result != MAX31855_OK) continue;

        s_pipe.input = temp.temperature_celsius;

        /* Advance ramp setpoint */
        update_step_temp();
        s_pipe.setpoint = s_pipe.step_temp;

        /* Run PID */
        if (pid_need_compute(&s_pipe.pid)) {
            pid_compute(&s_pipe.pid);
            taskENTER_CRITICAL();
            if (!ssf_upgrade_busy) apply_heater();
            taskEXIT_CRITICAL();
        }
    }
}
