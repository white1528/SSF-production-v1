extern volatile unsigned int ssf_upgrade_busy;
/**
 * @file safety_monitor.c
 * @brief 安全监控模块实现
 *
 * 功能：
 * - 518P 通信心跳监控：每秒轮询 518P 温度，超过 SAFETY_518P_OFFLINE_TIMEOUT_SEC 秒无响应则掉线
 * - 正式版未装风速传感器，不创建风速监控任务；USART2用于流量计。
 * - 限位开关监控：每 10ms 检测，触发时紧急停止对应电机；
 *   加热时 BRUSHLESS_MOTOR_LIMIT_UP 未触发立即报警；
 *   UP 和 DOWN 同时触发视为限位开关故障报警
 * - 时间维护：软件定时器每秒计数，支持上位机校时（JSON: type="time_sync"）
 */

#include "safety_monitor.h"
#include "sys_params.h"
#include "flashdb_log.h"
#include "app_518p.h"
#include "bsp_motor.h"
#include "bsp_limit_switch.h"
#include "bsp_fan.h"
#include "shell_port.h"
#include "cJSON.h"
#include "main.h"
#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"
#include "flashdb.h"
#include <string.h>
#include <stdio.h>

/* ==================== 宏定义 ==================== */

/** 518P 温度传感器异常阈值（摄氏度），超过此值认为传感器故障 */
#define SAFETY_518P_SENSOR_ERR_TEMP_THRESHOLD  1400.0f
#define SAFETY_518P_SENSOR_CHECK_PERIOD_MS     60000U

/* ==================== 外部变量声明 ==================== */

extern bsp_dc_motor_handle_t       dc_motor_handle;
extern bsp_brushless_motor_handle_t brushless_motor_handle;
extern bsp_fan_handle_t             fan_handle;

/* ==================== 静态变量 ==================== */

/** 518P 监控任务是否已初始化（防止重复初始化） */
static bool s_518p_monitor_inited = false;
static SemaphoreHandle_t s_518p_lock;
static const char s_sensor_key[] = "518p_sensor_type";

/* 启动任务加载配置，监控任务恢复 518P。运行时保存由 518P 互斥锁保护。 */
static struct {
    struct fdb_kvdb db;         /* 保存 518P 传感器类型的 FlashDB 实例。 */
    bool db_ready;              /* 数据库初始化成功，允许读写配置。 */
    volatile bool load_done;    /* 启动任务结束 Flash 加载，无论成功或失败均置位。 */
    volatile bool restore_done; /* 开机恢复流程已处理，实际下发结果以通信应答为准。 */
    uint16_t saved_type;        /* 最近成功读取或保存的类型，UINT16_MAX 表示无有效记录。 */
} s_sensor_config = { .saved_type = UINT16_MAX };

/* 巡检状态由 518P 通信互斥锁保护。 */
static struct {
    TickType_t last_check_tick; /* 60 秒计时基准，启动成功和每次巡检时更新。 */
    bool self_tuning;           /* 自整定启动成功时置位，检测到整定完成或确认停热时清除。 */
    bool stop_pending;          /* 类型不符后等待停热确认，期间重试停热并阻止新启动。 */
} s_sensor_patrol;

/** 限位监控任务是否已初始化 */
static bool s_limit_monitor_inited = false;

/* 温度监控和报警复位共用的计数及日志标志。 */
static struct {
    uint32_t offline_sec;   /* 连续通信失败轮次，按约一秒一次，用于离线判定。 */
    bool offline_logged;    /* 旧离线日志标志，目前只在报警复位时清零。 */
    bool sensor_err_logged; /* 已记录本次温度超限异常，恢复正常或复位时清除。 */
} s_518p_monitor;



/* ==================== 报警动作：停加热 + 发 JSON ==================== */

static void alarm_stop_heater(void)
{
    safety_518p_stop();
}

bool safety_518p_lock(void)
{
    return s_518p_lock != NULL && xSemaphoreTake(s_518p_lock, pdMS_TO_TICKS(500)) == pdTRUE;
}

void safety_518p_unlock(void)
{
    xSemaphoreGive(s_518p_lock);
}

bool safety_518p_stop(void)
{
    if (s_518p_lock == NULL)
        return safety_518p_stop_locked();
    if (!safety_518p_lock())
        return false;

    bool stopped = safety_518p_stop_locked();
    safety_518p_unlock();
    return stopped;
}

bool safety_518p_stop_locked(void)
{
    if (app_518p_cmd_stop() != APP_518P_OK)
        return false;

    g_sys.p518p.heating_active = false;
    s_sensor_patrol.self_tuning = false;
    s_sensor_patrol.stop_pending = false;
    return true;
}

void safety_518p_track_start(bool self_tuning)
{
    g_sys.p518p.heating_active = true;
    s_sensor_patrol.self_tuning = self_tuning;
    s_sensor_patrol.last_check_tick = xTaskGetTickCount();
}

bool safety_518p_sensor_type_valid(long sensor_type)
{
    return sensor_type == 0 || sensor_type == 1 || sensor_type == 21;
}

bool safety_518p_sensor_restore_done(void)
{
    return s_sensor_config.restore_done;
}

/* The caller holds s_518p_lock from the controller write through the save. */
bool safety_518p_save_sensor_type(uint16_t sensor_type)
{
    struct fdb_blob blob;
    if (!s_sensor_config.db_ready)
        return false;
    if (sensor_type == s_sensor_config.saved_type)
        return true;
    if (fdb_kv_set_blob(&s_sensor_config.db, s_sensor_key,
                        fdb_blob_make(&blob, &sensor_type, sizeof(sensor_type))) != FDB_NO_ERR)
        return false;

    s_sensor_config.saved_type = sensor_type;
    return true;
}

void safety_518p_load_sensor_type(void)
{
    uint16_t stored_type = UINT16_MAX;
    struct fdb_blob blob;

    s_sensor_config.db_ready = fdb_kvdb_init(&s_sensor_config.db, "sensor", "fdb_kvdb1", NULL, NULL) == FDB_NO_ERR;
    if (!s_sensor_config.db_ready)
        run_log_warn(EVT_518P_SENSOR_CONFIG, "518P sensor type storage unavailable");
    else if (fdb_kv_get_blob(&s_sensor_config.db, s_sensor_key,
                             fdb_blob_make(&blob, &stored_type, sizeof(stored_type))) == sizeof(stored_type) &&
             blob.saved.len == sizeof(stored_type) && safety_518p_sensor_type_valid(stored_type))
        s_sensor_config.saved_type = stored_type;
    s_sensor_config.load_done = true;
}

static void restore_518p_sensor_type(void)
{
    uint16_t sensor_type = s_sensor_config.saved_type == UINT16_MAX ? 1 : s_sensor_config.saved_type; /* S type */
    bsp_518p_version_t version = bsp_518p_get_version(&bsp_518p_handle);
    if (version == BSP_518P_VERSION_V7 || version == BSP_518P_VERSION_V9)
    {
        bsp_518p_common_cmd_t cmd = version == BSP_518P_VERSION_V7 ? BSP_518P_Sn_CMD : BSP_518P_lnP_CMD;
        if (bsp_518p_write(&bsp_518p_handle, cmd, (float)sensor_type, 500) != BSP_518P_OK)
            run_log_warn(EVT_518P_SENSOR_CONFIG, "Failed to restore 518P sensor type");
    }
    else
        run_log_warn(EVT_518P_SENSOR_CONFIG, "Cannot restore sensor type: unknown 518P version");

    s_sensor_config.restore_done = true;
}

static void alarm_send_json(fault_code_t code, const char *message)
{
    sys_trigger_alarm(code, message);
    fault_log_write(code, message, false);
}

static safety_sensor_type_result_t read_518p_sensor_type(uint16_t *expected, uint16_t *actual)
{
    if (!s_sensor_config.db_ready)
        return SENSOR_TYPE_STORAGE_UNAVAILABLE;

    bsp_518p_version_t version = bsp_518p_get_version(&bsp_518p_handle);
    if (version != BSP_518P_VERSION_V7 && version != BSP_518P_VERSION_V9)
        return SENSOR_TYPE_READ_FAILED;

    bsp_518p_common_cmd_t cmd = version == BSP_518P_VERSION_V7 ? BSP_518P_Sn_CMD : BSP_518P_lnP_CMD;
    if (bsp_518p_read(&bsp_518p_handle, cmd, actual, 500) != BSP_518P_OK)
        return SENSOR_TYPE_READ_FAILED;

    *expected = s_sensor_config.saved_type == UINT16_MAX ? 1 : s_sensor_config.saved_type;
    return *expected == *actual ? SENSOR_TYPE_MATCH : SENSOR_TYPE_MISMATCH;
}

static void alarm_518p_sensor_type_mismatch(uint16_t expected, uint16_t actual)
{
    char message[64];
    snprintf(message, sizeof(message), "518P sensor type mismatch: expected %u, actual %u",
             (unsigned)expected, (unsigned)actual);
    alarm_send_json(FAULT_CODE_518P_SENSOR_TYPE_MISMATCH, message);
}

safety_sensor_type_result_t safety_518p_check_sensor_type(uint16_t *expected, uint16_t *actual)
{
    if (s_sensor_patrol.stop_pending)
        return SENSOR_TYPE_STOP_PENDING;

    safety_sensor_type_result_t result = read_518p_sensor_type(expected, actual);
    if (result == SENSOR_TYPE_MISMATCH)
        alarm_518p_sensor_type_mismatch(*expected, *actual);
    return result;
}

static bool is_518p_program_stopped(void)
{
    uint16_t state;
    if (bsp_518p_read(&bsp_518p_handle, BSP_518P_STATE_CMD, &state, 500) != BSP_518P_OK)
        return false;

    /* V7 program word has HOLD and STOP set. V9 Srun uses 1 for StoP. */
    if (bsp_518p_get_version(&bsp_518p_handle) == BSP_518P_VERSION_V7)
        return (state & 0xff03U) == 0x0003U;
    return state == 1U;
}

static void check_518p_sensor_during_run(uint8_t ctrl)
{
    if (ctrl == 1)
        s_sensor_patrol.self_tuning = false; /* Driver reports completed autotuning. */
    if (!g_sys.p518p.heating_active)
        return;

    TickType_t now = xTaskGetTickCount();
    if ((TickType_t)(now - s_sensor_patrol.last_check_tick) < pdMS_TO_TICKS(SAFETY_518P_SENSOR_CHECK_PERIOD_MS))
        return;
    s_sensor_patrol.last_check_tick = now;

    if (!s_sensor_patrol.self_tuning && is_518p_program_stopped())
    {
        g_sys.p518p.heating_active = false;
        return;
    }

    uint16_t expected, actual;
    safety_sensor_type_result_t result = read_518p_sensor_type(&expected, &actual);
    if (result == SENSOR_TYPE_MISMATCH)
    {
        s_sensor_patrol.stop_pending = true;
        safety_518p_stop_locked();
        alarm_518p_sensor_type_mismatch(expected, actual);
    }
    else if (result != SENSOR_TYPE_MATCH)
        run_log_warn(EVT_518P_SENSOR_CONFIG, "518P periodic sensor type check failed");
}

static void send_lift_fault_json(unsigned fault)
{
    const char *message = fault == 1 ? "Lift stopped: no encoder feedback" :
                          fault == 2 ? "Lift stopped: encoder speed below threshold" :
                                       "Lift stopped: travel timeout";
    cJSON *root = cJSON_CreateObject();
    if (root != NULL) {
        cJSON_AddStringToObject(root, "info", "bldcm");
        cJSON_AddStringToObject(root, "cmd", "fault");
        cJSON_AddNumberToObject(root, "feedback_fault", fault);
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
    s_518p_monitor.offline_sec = 0;

    s_518p_monitor.offline_logged = false;
    s_518p_monitor.sensor_err_logged = false;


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
    bool controller_polled = false;

    for (;;)
    {
        float pv = 0.0f;
        float sv = 0.0f;
        uint8_t ctrl = 0;

        /* 尝试读取 518P 温度 */
        if (ssf_upgrade_busy) { osDelay(100); continue; }
        if (s_518p_lock != NULL && !safety_518p_lock()) { osDelay(100); continue; }
        if (ssf_upgrade_busy)
        {
            if (s_518p_lock != NULL)
                safety_518p_unlock();
            osDelay(100);
            continue;
        }
        if (s_sensor_patrol.stop_pending)
            safety_518p_stop_locked();

        app_518p_result_t ret = app_518p_cmd_read_temp(&pv, &sv, &ctrl);

        if (!s_sensor_config.restore_done && (ret == APP_518P_OK || ret == APP_518P_ERR_BSP))
        {
            /* Allow the driver's startup stop to run, then poll through its mutex before writing. */
            if (controller_polled && s_sensor_config.load_done && s_518p_lock != NULL && !ssf_upgrade_busy)
                restore_518p_sensor_type();
            controller_polled = true;
        }
        if (ret == APP_518P_OK && s_sensor_config.restore_done && !s_sensor_patrol.stop_pending && !ssf_upgrade_busy)
            check_518p_sensor_during_run(ctrl);
        if (s_518p_lock != NULL)
            safety_518p_unlock();

        g_sys.p518p.pv = pv;
        g_sys.p518p.sv = sv;
        g_sys.p518p.ctrl = ctrl;

        if (ret == APP_518P_OK)
        {
            /* 通信正常，重置计数器 */
            s_518p_monitor.offline_sec = 0;
            g_sys.p518p.is_online = true;
            g_sys.p518p.offline_sec = 0;

            if (g_sys.p518p.status == SYS_518P_STATUS_FAULT) {
                /* 518P 恢复在线，记录日志 */
                g_sys.p518p.status = SYS_518P_STATUS_NORMAL;
                run_log_info(EVT_518P_ONLINE, "518P communication recovered");
            } else if (pv >= SAFETY_518P_SENSOR_ERR_TEMP_THRESHOLD) {
                if (g_sys.p518p.status != SYS_518P_STATUS_SENSOR_ERR && !s_518p_monitor.sensor_err_logged) {
                    run_log_warn(EVT_SENSOR_ABNORMAL, "518P temperature sensor abnormal (out of range)");
                    s_518p_monitor.sensor_err_logged = true;
                }
                g_sys.p518p.status = SYS_518P_STATUS_SENSOR_ERR;
            } else if (g_sys.p518p.status == SYS_518P_STATUS_SENSOR_ERR) {
                g_sys.p518p.status = SYS_518P_STATUS_NORMAL;
                s_518p_monitor.sensor_err_logged = false;
                run_log_info(EVT_SENSOR_RECOVERED, "518P temperature sensor recovered");
            } else {
                g_sys.p518p.status = SYS_518P_STATUS_NORMAL;
            }
        }
        else
        {
            /* 通信失败，累加超时计数 */
            s_518p_monitor.offline_sec++;
            g_sys.p518p.is_online = false;
            g_sys.p518p.offline_sec = s_518p_monitor.offline_sec;

            if (s_518p_monitor.offline_sec >= SAFETY_518P_OFFLINE_TIMEOUT_SEC)
            {
                if (g_sys.p518p.status != SYS_518P_STATUS_FAULT) {
                    alarm_stop_heater();
                    g_sys.p518p.status = SYS_518P_STATUS_FAULT;
                    alarm_send_json(FAULT_CODE_518P_OFFLINE,
                        "518P communication timeout, heater stopped");
                }
            } else if (s_518p_monitor.offline_sec == 1) {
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
                shell_report_limit(0);
            } else if (dc_cmd == DC_MOTOR_ON && dc_on_triggered) {
                bsp_dc_motor_emergency_stop();
                shell_report_limit(1);
            }
        }

        if (brushless_power && brushless_state == MOTOR_STATE_RUNNING) {
            if (brushless_dir == MOTOR_DIR_UP && g_sys.p518p.limit_up_triggered) {
                bsp_brushless_motor_emergency_stop();
                shell_report_limit(2);
            } else if (brushless_dir == MOTOR_DIR_DOWN && bldcm_down_triggered) {
                bsp_brushless_motor_emergency_stop();
                shell_report_limit(3);
            }
        }

        {
            unsigned fault = bsp_lift_monitor(bldcm_down_triggered, g_sys.p518p.limit_up_triggered);
            if (fault) send_lift_fault_json(fault);
        }
        osDelay(10);
    }
}

/* Wind monitoring removed: no wind sensor in production schematic. */



/* ==================== 模块初始化 ==================== */

void safety_monitor_init(void)
{
    /* 初始化全局系统参数（默认时间 + 软件定时器）；FlashDB 日志在调度器启动后由 defaultTask 初始化 */
    sys_params_init();
    s_518p_lock = xSemaphoreCreateMutex();

    /* 限位开关监控任务 */
    osThreadDef(limitMonitor, safety_limit_monitor_task, osPriorityRealtime, 0, 1024);
    osThreadCreate(osThread(limitMonitor), NULL);

    /* 518P 监控任务 */
    osThreadDef(ctrl518pMonitor, safety_518p_monitor_task, osPriorityRealtime, 0, 1024);
    osThreadCreate(osThread(ctrl518pMonitor), NULL);

    /* Production V1 has no wind-speed sensor. */


}
