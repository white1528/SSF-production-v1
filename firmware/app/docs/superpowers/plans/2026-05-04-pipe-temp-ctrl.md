# Pipe Temperature PID Control Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Create a PID-based pipe temperature control task that reads MAX31855 real-time temperature, computes PID output, and drives the heater via PWM.

**Architecture:** New `pipe_temp_ctrl` module manages a FreeRTOS task running at 1Hz. The task reads MAX31855 temperature, updates a step-temperature ramp based on heating rate and elapsed time, runs the PID.c library computation (step_temp - current_temp → 0-100% output), and writes the result to `bsp_heater_set_power()`. The existing `cmd_pipe_temp_ctrl` shell command is wired to this module's public API.

**Tech Stack:** FreeRTOS (CMSIS-OS v1 osThreadDef/osThreadCreate/osDelay), PID.c floating-point library, bsp_heater (TIM3 CH3 PWM), bsp_max31855 (SPI1 temp sensor), cJSON (shell output)

---

### File Structure

| File | Action | Responsibility |
|---|---|---|
| `user_app/inc/pipe_temp_ctrl.h` | **Create** | Public types, status struct, init/start/stop/setter/getter declarations |
| `user_app/src/pipe_temp_ctrl.c` | **Create** | PID controller lifecycle, ramp math, FreeRTOS task body |
| `user_app/src/shell_commands.c` | **Modify** | Replace placeholder `cmd_pipe_temp_ctrl` body with calls to `pipe_temp_ctrl_*` API |
| `Core/Src/main.c` | **Modify** | Add `#include "pipe_temp_ctrl.h"`, call `pipe_temp_ctrl_init()` then `osThreadCreate` for the task in RTOS_THREADS block |

---

### Task 1: Create the pipe_temp_ctrl header

**Files:**
- Create: `user_app/inc/pipe_temp_ctrl.h`

- [ ] **Step 1: Write the header**

```c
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
```

---

### Task 2: Create the pipe_temp_ctrl implementation

**Files:**
- Create: `user_app/src/pipe_temp_ctrl.c`

- [ ] **Step 1: Write the implementation**

```c
/**
 * @file pipe_temp_ctrl.c
 * @brief Pipe temperature PID control module implementation
 */

#include "pipe_temp_ctrl.h"
#include "bsp_max31855.h"
#include "bsp_heater.h"
#include "PID.h"
#include "cmsis_os.h"
#include <string.h>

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
    if (s_state == PIPE_CTRL_HEATING) return;

    /* Snapshot current temperature as ramp baseline */
    max31855_temperature_t temp;
    max31855_result_t result = bsp_max31855_read_temperature(&temp);
    if (result == MAX31855_OK || result == MAX31855_ERROR_NO_THERMOCOUPLE) {
        s_start_temp = temp.temperature_celsius;
        s_input      = temp.temperature_celsius;
    } else {
        s_start_temp = 25.0f;
        s_input      = 25.0f;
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
    if (result == MAX31855_OK || result == MAX31855_ERROR_NO_THERMOCOUPLE) {
        status->current_temp = temp.temperature_celsius;
    } else {
        status->current_temp = s_input;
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

        if (s_state != PIPE_CTRL_HEATING) continue;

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
            apply_heater();
        }
    }
}
```

---

### Task 3: Wire shell command to pipe_temp_ctrl API

**Files:**
- Modify: `user_app/src/shell_commands.c`

- [ ] **Step 1: Add the include near the top (after line 19)**

```c
#include "pipe_temp_ctrl.h"
```

- [ ] **Step 2: Replace the `cmd_pipe_temp_ctrl` function body (lines 897–1036)**

Replace the entire `cmd_pipe_temp_ctrl` function with this wired-up version:

```c
static int cmd_pipe_temp_ctrl(int argc, char *argv[])
{
    Shell *shell = shellGetCurrent();

    if (argc < 2)
    {
        cJSON *root = cJSON_CreateObject();
        cJSON_AddStringToObject(root, "info", "tempctrl");
        cJSON_AddStringToObject(root, "error", "missing command");
        cJSON_AddStringToObject(root, "Usage",
            "tempctrl <start|stop|target|rate|pid|status|getpid>");

        char json_buf[256];
        memset(json_buf, 0, sizeof(json_buf));
        cJSON_PrintPreallocated(root, json_buf, sizeof(json_buf), 0);
        shellPrint(shell, "%s\r\n", json_buf);
        cJSON_Delete(root);
        return -1;
    }

    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "info", "tempctrl");
    cJSON_AddStringToObject(root, "cmd", argv[1]);

    if (strcmp(argv[1], "start") == 0)
    {
        pipe_temp_ctrl_start();
        cJSON_AddStringToObject(root, "status", "ok");
        cJSON_AddStringToObject(root, "message", "Temperature control started");
    }
    else if (strcmp(argv[1], "stop") == 0)
    {
        pipe_temp_ctrl_stop();
        cJSON_AddStringToObject(root, "status", "ok");
        cJSON_AddStringToObject(root, "message", "Temperature control stopped");
    }
    else if (strcmp(argv[1], "target") == 0)
    {
        if (argc < 3)
        {
            cJSON_AddStringToObject(root, "error", "missing temperature value");
            cJSON_AddStringToObject(root, "Usage", "tempctrl target <temperature>");
        }
        else
        {
            float target_temp = atof(argv[2]);
            pipe_temp_ctrl_set_target(target_temp);
            cJSON_AddNumberToObject(root, "value", target_temp);
            cJSON_AddStringToObject(root, "status", "ok");
            cJSON_AddStringToObject(root, "message", "Target temperature set");
        }
    }
    else if (strcmp(argv[1], "rate") == 0)
    {
        if (argc < 3)
        {
            cJSON_AddStringToObject(root, "error", "missing rate value");
            cJSON_AddStringToObject(root, "Usage", "tempctrl rate <0|3|6|9>");
        }
        else
        {
            int rate_value = atoi(argv[2]);
            if (rate_value == 0 || rate_value == 3 ||
                rate_value == 6 || rate_value == 9)
            {
                pipe_temp_ctrl_set_rate((float)rate_value);
                cJSON_AddNumberToObject(root, "value", rate_value);
                cJSON_AddStringToObject(root, "status", "ok");
                cJSON_AddStringToObject(root, "message", "Heating rate set");
            }
            else
            {
                cJSON_AddStringToObject(root, "error",
                    "Invalid heating rate. Use 0, 3, 6, or 9");
            }
        }
    }
    else if (strcmp(argv[1], "pid") == 0)
    {
        if (argc < 5)
        {
            cJSON_AddStringToObject(root, "error", "missing parameters");
            cJSON_AddStringToObject(root, "Usage", "tempctrl pid <kp> <ki> <kd>");
        }
        else
        {
            float kp = atof(argv[2]);
            float ki = atof(argv[3]);
            float kd = atof(argv[4]);
            pipe_temp_ctrl_set_pid(kp, ki, kd);
            cJSON_AddStringToObject(root, "status", "ok");
            char msg[64];
            snprintf(msg, sizeof(msg),
                "Kp=%.2f, Ki=%.2f, Kd=%.2f PID parameters set", kp, ki, kd);
            cJSON_AddStringToObject(root, "message", msg);
        }
    }
    else if (strcmp(argv[1], "getpid") == 0)
    {
        float kp, ki, kd;
        pipe_temp_ctrl_get_pid(&kp, &ki, &kd);
        cJSON_AddNumberToObject(root, "p", kp);
        cJSON_AddNumberToObject(root, "i", ki);
        cJSON_AddNumberToObject(root, "d", kd);
        cJSON_AddStringToObject(root, "status", "ok");
    }
    else if (strcmp(argv[1], "status") == 0)
    {
        pipe_temp_status_t st;
        pipe_temp_ctrl_get_status(&st);

        char buf[32];
        snprintf(buf, sizeof(buf), "%.2f", st.current_temp);
        cJSON_AddStringToObject(root, "Current_Temperature", buf);
        snprintf(buf, sizeof(buf), "%.2f", st.target_temp);
        cJSON_AddStringToObject(root, "Final_Target_Temperature", buf);
        snprintf(buf, sizeof(buf), "%.2f", st.step_temp);
        cJSON_AddStringToObject(root, "Current_Target_Temperature", buf);
        snprintf(buf, sizeof(buf), "%.1f", st.heating_rate);
        cJSON_AddStringToObject(root, "Heating_Rate", buf);
        snprintf(buf, sizeof(buf), "%.2f", st.pid_output);
        cJSON_AddStringToObject(root, "PID_Output", buf);
        cJSON_AddStringToObject(root, "Heater_Enabled",
            st.heater_enabled ? "Yes" : "No");
        snprintf(buf, sizeof(buf), "%u%%", st.heater_power);
        cJSON_AddStringToObject(root, "Heater_Power", buf);
        cJSON_AddStringToObject(root, "Active",
            st.state == PIPE_CTRL_HEATING ? "Yes" : "No");
        cJSON_AddStringToObject(root, "status", "ok");
    }
    else
    {
        cJSON_AddStringToObject(root, "error", "unknown command");
    }

    char json_buf[512];
    memset(json_buf, 0, sizeof(json_buf));
    cJSON_PrintPreallocated(root, json_buf, sizeof(json_buf), 0);
    shellPrint(shell, "%s\r\n", json_buf);
    cJSON_Delete(root);

    return 0;
}
```

---

### Task 4: Register the task in main.c

**Files:**
- Modify: `Core/Src/main.c`

- [ ] **Step 1: Add include near the other user includes (insert at ~line 29, after `#include "bsp_vacuum_pump.h"`)**

In `main.c`, find the USER CODE BEGIN Includes section and add:
```c
#include "pipe_temp_ctrl.h"
```

The exact insertion point is after line 20 in main.c (inside the `/* USER CODE BEGIN Includes */` block). Check main.c for the exact `USER CODE BEGIN Includes` marker and add after the existing user includes.

- [ ] **Step 2: Remove the stale forward declarations (lines 102, 105)**

Delete these two lines from main.c:
```c
void temp_ctrl_driver_init(void);
void temp_ctrl_task(void const * argument);
```

- [ ] **Step 3: Add init + task creation in RTOS_THREADS block (~line 192)**

Replace:
```c
    /* USER CODE BEGIN RTOS_THREADS */
    safety_monitor_init();
    /* USER CODE END RTOS_THREADS */
```

With:
```c
    /* USER CODE BEGIN RTOS_THREADS */
    safety_monitor_init();

    pipe_temp_ctrl_init();
    osThreadDef(pipeTempCtrl, pipe_temp_ctrl_task, osPriorityNormal, 0, 512);
    osThreadCreate(osThread(pipeTempCtrl), NULL);
    /* USER CODE END RTOS_THREADS */
```

---

### Task 5: Build verification

**Files:** None (verification only)

- [ ] **Step 1: Build the project**

Run the Keil/IAR/arm-none-eabi-gcc build command. Expected: 0 errors, 0 warnings.

- [ ] **Step 2: Verify the symbol table**

Check that `pipe_temp_ctrl_init`, `pipe_temp_ctrl_task`, `pipe_temp_ctrl_start`, `pipe_temp_ctrl_stop`, `pipe_temp_ctrl_set_target`, `pipe_temp_ctrl_set_rate`, `pipe_temp_ctrl_set_pid`, `pipe_temp_ctrl_get_status`, `pipe_temp_ctrl_get_pid` are all resolved in the map file.

- [ ] **Step 3: Verify no regressions**

Confirm `cmd_pipe_temp_ctrl` still appears in the shell command table (it's registered via `SHELL_EXPORT_CMD` which is unchanged).

---

## Self-Review

**1. Spec coverage:**
- [x] PID.c library integration — `pid_create`, `pid_tune`, `pid_compute`, `pid_auto`, `pid_manual` all used
- [x] heater_driver_init PWM — `bsp_heater_set_power`, `bsp_heater_enable`, `bsp_heater_disable` called
- [x] MAX31855 real-time reading — `bsp_max31855_read_temperature` called in task loop and status
- [x] Shell command sets target temp → `pipe_temp_ctrl_set_target`
- [x] Shell command sets heating rate → `pipe_temp_ctrl_set_rate` + ramp math in `update_step_temp`
- [x] Error calculation (real-time vs target) — PID library computes `setpoint - input`
- [x] PID output calculation → `pid_compute` → `s_output` → `apply_heater`

**2. Placeholder scan:** No TBD, TODO, or "implement later" markers. Every function body is complete.

**3. Type consistency:**
- `pipe_temp_status_t` field names match between header and `pipe_temp_ctrl_get_status` implementation: `current_temp`, `target_temp`, `step_temp`, `heating_rate`, `pid_output`, `heater_power`, `state`, `heater_enabled`, `kp`, `ki`, `kd`
- API function signatures match between header and implementation
- Shell command calls match the public API exactly
