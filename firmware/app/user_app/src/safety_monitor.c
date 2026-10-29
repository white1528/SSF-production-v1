/**
 * @file safety_monitor.c
 * @brief 安全监控模块实现
 *
 * 功能：
 * - 518P 通信心跳监控：每秒轮询 518P 温度，超过 SAFETY_518P_OFFLINE_TIMEOUT_SEC 秒无响应则掉线
 * - 风速监控：每 10s 检测一次，风速计掉线 10s 触发 WIND_SENSOR_OFFLINE 报警；
 *             风扇开启时风速 < 2m/s 触发 WIND_SPEED_LOW 报警
 * - 限位开关监控：每 10ms 检测，触发时紧急停止对应电机；
 *   加热时 BRUSHLESS_MOTOR_LIMIT_UP 未触发立即报警；
 *   UP 和 DOWN 同时触发视为限位开关故障报警
 * - 时间维护：软件定时器每秒计数，支持上位机校时（JSON: type="time_sync"）
 */

#include "safety_monitor.h"
#include "sys_params.h"
#include "flashdb_log.h"
#include "app_518p.h"
#include "wind_speed.h"
#include "bsp_motor.h"
#include "bsp_limit_switch.h"
#include "bsp_fan.h"
#include "shell_port.h"
#include "cJSON.h"
#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include <string.h>
#include <stdio.h>

/* ==================== 宏定义 ==================== */

/** 518P 温度传感器异常阈值（摄氏度），超过此值认为传感器故障 */
#define SAFETY_518P_SENSOR_ERR_TEMP_THRESHOLD  1400.0f

/* ==================== 外部变量声明 ==================== */

extern bsp_dc_motor_handle_t       dc_motor_handle;
extern bsp_brushless_motor_handle_t brushless_motor_handle;
extern bsp_fan_handle_t             fan_handle;
extern wind_speed_device_t          wind_speed_device;

/* ==================== 静态变量 ==================== */

/** 518P 掉线计时（秒） */
static uint32_t s_518p_offline_sec = 0;

/** 风速计掉线计时（秒），每次读取成功后重置 */
static uint32_t s_wind_offline_sec = 0;

/** 518P 监控任务是否已初始化（防止重复初始化） */
static bool s_518p_monitor_inited = false;

/** 限位监控任务是否已初始化 */
static bool s_limit_monitor_inited = false;

/** 风速监控任务是否已初始化 */
static bool s_wind_monitor_inited = false;

/* 故障日志去重标志（避免重复写入同一条故障） */
static bool s_518p_offline_logged = false;
static bool s_518p_sensor_err_logged = false;
static bool s_wind_offline_logged = false;
static bool s_wind_low_logged = false;

/* ==================== 报警动作：停加热 + 发 JSON ==================== */

static void alarm_stop_heater(void)
{
    app_518p_cmd_stop();
}

static void alarm_send_json(fault_code_t code, const char *message)
{
    sys_trigger_alarm(code, message);
    fault_log_write(code, message, false);
}

static void send_limit_blocked_json(const char *info, const char *cmd, const char *message)
{
    cJSON *root = cJSON_CreateObject();
    if (root != NULL) {
        cJSON_AddStringToObject(root, "info", info);
        cJSON_AddStringToObject(root, "cmd", cmd);
        cJSON_AddStringToObject(root, "message", message);

        char json_buf[256];
        memset(json_buf, 0, sizeof(json_buf));
        if (cJSON_PrintPreallocated(root, json_buf, sizeof(json_buf), 0)) {
            size_t len = strlen(json_buf);
            if (len + 9 < sizeof(json_buf)) {
                json_buf[len] = 'l';
                json_buf[len + 1] = 'e';
                json_buf[len + 2] = 't';
                json_buf[len + 3] = 't';
                json_buf[len + 4] = 'e';
                json_buf[len + 5] = 'r';
                json_buf[len + 6] = ':';
                json_buf[len + 7] = '/';
                json_buf[len + 8] = '$';
                json_buf[len + 9] = '\0';
            }
            linux_shell_send(json_buf);
            debug_shell_send(json_buf);
        }
        cJSON_Delete(root);
    }
}

/* ==================== 加热连锁接口 ==================== */

bool safety_check_limit_interlock(void)
{
    limit_switch_state_t states[LIMIT_SWITCH_MAX];
    bsp_limit_switch_read_all(states);

    return (states[DC_MOTOR_LIMIT_OFF]    == LIMIT_SWITCH_NOT_TRIGGERED &&
            states[DC_MOTOR_LIMIT_ON]     == LIMIT_SWITCH_NOT_TRIGGERED &&
            states[BRUSHLESS_MOTOR_LIMIT_UP]   == LIMIT_SWITCH_NOT_TRIGGERED &&
            states[BRUSHLESS_MOTOR_LIMIT_DOWN] == LIMIT_SWITCH_NOT_TRIGGERED);
}

void safety_trigger_limit_interlock_alarm(uint8_t limit_id)
{
    fault_code_t code;
    const char *msg;

    switch (limit_id) {
        case DC_MOTOR_LIMIT_OFF:    code = FAULT_CODE_LIMIT_SWITCH_OFF;       msg = "Door opened (OFF limit) during heating, heater stopped"; break;
        case DC_MOTOR_LIMIT_ON:     code = FAULT_CODE_LIMIT_SWITCH_ON;        msg = "Door opened (ON limit) during heating, heater stopped"; break;
        case BRUSHLESS_MOTOR_LIMIT_UP:   code = FAULT_CODE_LIMIT_SWITCH_BLDC_UP;   msg = "Upper limit triggered during heating, heater stopped"; break;
        case BRUSHLESS_MOTOR_LIMIT_DOWN: code = FAULT_CODE_LIMIT_SWITCH_BLDC_DOWN; msg = "Lower limit triggered during heating, heater stopped"; break;
        case 0xFF:                       code = FAULT_CODE_LIMIT_SWITCH_STUCK;     msg = "Both BLDC limit switches triggered simultaneously, possible switch fault"; break;
        default:                                             code = FAULT_CODE_NONE;          msg = "Unknown limit triggered"; break;
    }

    alarm_stop_heater();
    alarm_send_json(code, msg);
}

/**
 * @brief 检查无刷电机上下限位是否同时触发（双重触发故障）
 *        UP 和 DOWN 不可能同时触发，如果同时触发说明开关故障
 */
static void safety_check_bldc_limit_stuck(void)
{
    limit_switch_state_t states[LIMIT_SWITCH_MAX];
    bsp_limit_switch_read_all(states);

    bool up_triggered   = (states[BRUSHLESS_MOTOR_LIMIT_UP]   == LIMIT_SWITCH_TRIGGERED);
    bool down_triggered = (states[BRUSHLESS_MOTOR_LIMIT_DOWN] == LIMIT_SWITCH_TRIGGERED);

    if (up_triggered && down_triggered) {
        fault_code_t code = FAULT_CODE_LIMIT_SWITCH_STUCK;
        if (!sys_is_alarm_active() || sys_get_fault_code() != code) {
            fault_code_t current = sys_get_fault_code();
            bool is_same = (current == FAULT_CODE_LIMIT_SWITCH_STUCK ||
                            current == FAULT_CODE_LIMIT_SWITCH_BLDC_UP ||
                            current == FAULT_CODE_LIMIT_SWITCH_BLDC_DOWN);
            if (!is_same) {
                alarm_stop_heater();
                alarm_send_json(code, "Both BLDC limit switches triggered simultaneously, possible switch fault");
            }
        }
    }
}

/* ==================== 报警复位 ==================== */

void safety_alarm_reset(void)
{
    fault_code_t prev_code = sys_get_fault_code();
    s_518p_offline_sec = 0;
    s_wind_offline_sec = 0;
    s_518p_offline_logged = false;
    s_518p_sensor_err_logged = false;
    s_wind_offline_logged = false;
    s_wind_low_logged = false;
    g_sys.p518p.status   = SYS_518P_STATUS_NORMAL;
    g_sys.p518p.offline_sec = 0;
    g_sys.wind.offline_sec   = 0;
    sys_clear_alarm();

    if (prev_code != FAULT_CODE_NONE) {
        fault_log_write(prev_code, "Fault cleared by user", true);
    }
}

bool safety_is_alarm_active(void)
{
    return sys_is_alarm_active();
}

fault_code_t safety_get_fault_code(void)
{
    return sys_get_fault_code();
}

/* ==================== 518P 监控任务 ==================== */

void safety_518p_monitor_task(void const *argument)
{
    (void)argument;

    if (s_518p_monitor_inited) {
        vTaskDelete(NULL);
        return;
    }
    s_518p_monitor_inited = true;

    for (;;)
    {
        float pv = 0.0f;
        float sv = 0.0f;
        uint8_t ctrl = 0;

        /* 尝试读取 518P 温度 */
        app_518p_result_t ret = app_518p_cmd_read_temp(&pv, &sv, &ctrl);

        g_sys.p518p.pv = pv;
        g_sys.p518p.sv = sv;
        g_sys.p518p.ctrl = ctrl;

        if (ret == APP_518P_OK)
        {
            /* 通信正常，重置计数器 */
            s_518p_offline_sec = 0;
            g_sys.p518p.is_online = true;
            g_sys.p518p.offline_sec = 0;

            if (g_sys.p518p.status == SYS_518P_STATUS_FAULT) {
                /* 518P 恢复在线，记录日志 */
                g_sys.p518p.status = SYS_518P_STATUS_NORMAL;
                run_log_info(EVT_518P_ONLINE, "518P communication recovered");
            } else if (pv >= SAFETY_518P_SENSOR_ERR_TEMP_THRESHOLD) {
                if (g_sys.p518p.status != SYS_518P_STATUS_SENSOR_ERR && !s_518p_sensor_err_logged) {
                    run_log_warn(EVT_SENSOR_ABNORMAL, "518P temperature sensor abnormal (out of range)");
                    s_518p_sensor_err_logged = true;
                }
                g_sys.p518p.status = SYS_518P_STATUS_SENSOR_ERR;
            } else if (g_sys.p518p.status == SYS_518P_STATUS_SENSOR_ERR) {
                g_sys.p518p.status = SYS_518P_STATUS_NORMAL;
                s_518p_sensor_err_logged = false;
                run_log_info(EVT_SENSOR_RECOVERED, "518P temperature sensor recovered");
            } else {
                g_sys.p518p.status = SYS_518P_STATUS_NORMAL;
            }
        }
        else
        {
            /* 通信失败，累加超时计数 */
            s_518p_offline_sec++;
            g_sys.p518p.is_online = false;
            g_sys.p518p.offline_sec = s_518p_offline_sec;

            if (s_518p_offline_sec >= SAFETY_518P_OFFLINE_TIMEOUT_SEC)
            {
                if (g_sys.p518p.status != SYS_518P_STATUS_FAULT) {
                    alarm_stop_heater();
                    g_sys.p518p.status = SYS_518P_STATUS_FAULT;
                    alarm_send_json(FAULT_CODE_518P_OFFLINE,
                        "518P communication timeout, heater stopped");
                }
            } else if (s_518p_offline_sec == 1) {
                /* 首次检测到通信异常（仅记录一次） */
                run_log_warn(EVT_518P_OFFLINE, "518P communication lost");
            }
        }

        osDelay(1000);  /* 每秒轮询一次 */
    }
}

/* ==================== 限位开关监控任务 ==================== */

void safety_limit_monitor_task(void const *argument)
{
    (void)argument;

    if (s_limit_monitor_inited) {
        vTaskDelete(NULL);
        return;
    }
    s_limit_monitor_inited = true;

    for (;;)
    {
        limit_switch_state_t current_states[LIMIT_SWITCH_MAX];
        bsp_limit_switch_read_all(current_states);

        bool dc_off_triggered  = (current_states[DC_MOTOR_LIMIT_OFF]     == LIMIT_SWITCH_TRIGGERED);
        bool dc_on_triggered   = (current_states[DC_MOTOR_LIMIT_ON]      == LIMIT_SWITCH_TRIGGERED);
        bool bldcm_down_triggered = (current_states[BRUSHLESS_MOTOR_LIMIT_DOWN] == LIMIT_SWITCH_TRIGGERED);

        g_sys.p518p.limit_up_triggered = (current_states[BRUSHLESS_MOTOR_LIMIT_UP] == LIMIT_SWITCH_TRIGGERED);

        /* === 无刷电机限位双重触发检查 ===
         * UP 和 DOWN 不可能同时触发，同时触发说明限位开关故障 */
        safety_check_bldc_limit_stuck();

        /* === 电机急停检查 ===
         * 仅在限位触发方向与电机运动方向一致时停止对应电机 */
        motor_state_t brushless_state;
        motor_dir_t brushless_dir;
        bool brushless_power;
        bsp_brushless_motor_get_status(&brushless_motor_handle, &brushless_state, &brushless_dir, &brushless_power);

        motor_state_t dc_state;
        dc_motor_cmd_t dc_cmd;
        uint8_t dc_speed;
        bsp_dc_motor_get_status(&dc_motor_handle, &dc_state, &dc_cmd, &dc_speed);

        if (dc_state == MOTOR_STATE_RUNNING) {
            if (dc_cmd == DC_MOTOR_OFF && dc_off_triggered) {
                bsp_dc_motor_emergency_stop();
                send_limit_blocked_json("dc_motor", "off",
                    "DC Motor off blocked by limit switch (PB8)!");
            } else if (dc_cmd == DC_MOTOR_ON && dc_on_triggered) {
                bsp_dc_motor_emergency_stop();
                send_limit_blocked_json("dc_motor", "on",
                    "DC Motor on blocked by limit switch (PB9)!");
            }
        }

        if (brushless_power && brushless_state == MOTOR_STATE_RUNNING) {
            if (brushless_dir == MOTOR_DIR_UP && g_sys.p518p.limit_up_triggered) {
                bsp_brushless_motor_emergency_stop();
                send_limit_blocked_json("bldcm", "up",
                    "Brushless motor up blocked by limit switch (PE2)!");
            } else if (brushless_dir == MOTOR_DIR_DOWN && bldcm_down_triggered) {
                bsp_brushless_motor_emergency_stop();
                send_limit_blocked_json("bldcm", "down",
                    "Brushless motor down blocked by limit switch (PE3)!");
            }
        }

        osDelay(10);
    }
}

/* ==================== 风速监控任务 ==================== */

void safety_wind_monitor_task(void const *argument)
{
    (void)argument;

    if (s_wind_monitor_inited) {
        vTaskDelete(NULL);
        return;
    }
    s_wind_monitor_inited = true;

    for (;;)
    {
        /* 每 10 秒检测一次 */
        osDelay(pdMS_TO_TICKS(SAFETY_WIND_MONITOR_INTERVAL_SEC * 1000));

        /* 读取风速 */
        float speed = wind_speed_device.func_get_wind_speed(&wind_speed_device);
        g_sys.wind.speed = speed;

        if (speed >= 0) {
            /* 风速计通信正常，重置掉线计时 */
            if (!g_sys.wind.is_online) {
                run_log_info(EVT_WIND_ONLINE, "Wind speed sensor recovered");
            }
            s_wind_offline_sec = 0;
            g_sys.wind.is_online = true;
            g_sys.wind.offline_sec = 0;

            /* 检查风扇是否开启（通过 PWM 运行状态判断） */
            fan_status_t fan_status;
            if (bsp_fan_get_status(&fan_handle, &fan_status) == FAN_OK &&
                    fan_status.is_running && !sys_is_alarm_active()) {
                /* 风扇开启时，风速低于阈值则报警 */
                if (speed < SAFETY_WIND_SPEED_LOW_THRESHOLD) {
                    alarm_stop_heater();
                    alarm_send_json(FAULT_CODE_WIND_SPEED_LOW,
                        "Wind speed too low during heating, heater stopped");
                }
            }
        } else {
            /* 风速读取失败，累加掉线计时 */
            s_wind_offline_sec++;
            g_sys.wind.is_online = false;
            g_sys.wind.offline_sec = s_wind_offline_sec;

            if (s_wind_offline_sec >= SAFETY_WIND_SENSOR_OFFLINE_TIMEOUT_SEC) {
                if (!sys_is_alarm_active()) {
                    alarm_stop_heater();
                    alarm_send_json(FAULT_CODE_WIND_SENSOR_OFFLINE,
                        "Wind sensor offline timeout, heater stopped");
                }
            } else if (s_wind_offline_sec == 1) {
                /* 首次检测到风速计通信异常（仅记录一次） */
                run_log_warn(EVT_WIND_OFFLINE, "Wind speed sensor communication lost");
            }
        }
    }
}

/* ==================== 模块初始化 ==================== */

void safety_monitor_init(void)
{
    /* 初始化全局系统参数（默认时间 2026/04/22 08:00:00 + 软件定时器） */
    sys_params_init();

    /* FlashDB 日志模块初始化（依赖 sys_params_init 完成） */
    flashdb_log_init();

    /* 系统上电日志 */
    run_log_info(EVT_SYSTEM_BOOT, "System booted");

    /* 限位开关监控任务 */
    osThreadDef(limitMonitor, safety_limit_monitor_task, osPriorityRealtime, 0, 1024);
    osThreadCreate(osThread(limitMonitor), NULL);

    /* 518P 监控任务 */
    osThreadDef(ctrl518pMonitor, safety_518p_monitor_task, osPriorityRealtime, 0, 1024);
    osThreadCreate(osThread(ctrl518pMonitor), NULL);

    /* 风速监控任务 */
    osThreadDef(windMonitor, safety_wind_monitor_task, osPriorityRealtime, 0, 1024);
    osThreadCreate(osThread(windMonitor), NULL);
}
