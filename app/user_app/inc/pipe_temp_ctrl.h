/**
 * @file pipe_temp_ctrl.h
 * @brief Pipe temperature PID control module
 */

#ifndef PIPE_TEMP_CTRL_H
#define PIPE_TEMP_CTRL_H

#include <stdint.h>
#include <stdbool.h>

#define PIPE_PID_DEFAULT_KP   2.0f
#define PIPE_PID_DEFAULT_KI   0.5f
#define PIPE_PID_DEFAULT_KD   1.0f
#define PIPE_PID_SAMPLE_MS    1000

typedef enum {
    PIPE_CTRL_IDLE = 0,
    PIPE_CTRL_HEATING,
    PIPE_CTRL_FAULT
} pipe_ctrl_state_t;

typedef struct {
    float current_temp;
    float target_temp;
    float step_temp;
    float heating_rate;
    float pid_output;
    uint8_t heater_power;
    pipe_ctrl_state_t state;
    bool heater_enabled;
    float kp, ki, kd;
} pipe_temp_status_t;

void pipe_temp_ctrl_init(void);
void pipe_temp_ctrl_set_target(float temp_celsius);
void pipe_temp_ctrl_set_rate(float rate_cpm);
void pipe_temp_ctrl_set_pid(float kp, float ki, float kd);
void pipe_temp_ctrl_start(void);
void pipe_temp_ctrl_stop(void);
void pipe_temp_ctrl_get_status(pipe_temp_status_t *status);
void pipe_temp_ctrl_get_pid(float *kp, float *ki, float *kd);
void pipe_temp_ctrl_task(void const *argument);

#endif
