/**
 * @file sys_params.c
 * @brief 全局系统参数管理实现
 */

#include "sys_params.h"
#include "cJSON.h"
#include "shell_port.h"
#include "FreeRTOS.h"
#include "timers.h"
#include <stdio.h>
#include <string.h>

/* ==================== 全局参数实例 ==================== */

sys_params_t g_sys;

/* ==================== 软件定时器句柄 ==================== */

static TimerHandle_t s_time_tick_timer = NULL;

/* ==================== 静态函数声明 ==================== */

/**
 * @brief 时间节拍软件定时器回调，每秒触发一次
 */
static void time_tick_timer_callback(TimerHandle_t xTimer);

/**
 * @brief 发送报警 JSON 到上位机
 */
static void send_alarm_json(fault_code_t code, const char *message);

/* ==================== 时间辅助函数 ==================== */

/**
 * @brief 判断是否为闰年
 */
static bool is_leap_year(uint16_t year)
{
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

/**
 * @brief 获取每月天数
 */
static uint8_t get_days_in_month(uint16_t year, uint8_t month)
{
    static const uint8_t days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && is_leap_year(year))
        return 29;
    if (month < 1 || month > 12)
        return 30;
    return days[month - 1];
}

/**
 * @brief 秒进位处理（处理进位到分/时/日/月/年的逻辑）
 */
static void increment_time(sys_time_params_t *t)
{
    t->second++;
    if (t->second >= 60) {
        t->second = 0;
        t->minute++;
        if (t->minute >= 60) {
            t->minute = 0;
            t->hour++;
            if (t->hour >= 24) {
                t->hour = 0;
                t->day++;
                uint8_t days = get_days_in_month(t->year, t->month);
                if (t->day > days) {
                    t->day = 1;
                    t->month++;
                    if (t->month > 12) {
                        t->month = 1;
                        t->year++;
                    }
                }
            }
        }
    }
}

/* ==================== 软件定时器回调 ==================== */

static void time_tick_timer_callback(TimerHandle_t xTimer)
{
    (void)xTimer;
    taskENTER_CRITICAL();
    increment_time(&g_sys.time);
    taskEXIT_CRITICAL();
}

/* ==================== 报警发送函数 ==================== */

static void send_alarm_json(fault_code_t code, const char *message)
{
    const char *code_str;
    switch (code) {
        case FAULT_CODE_518P_OFFLINE:          code_str = "518P_OFFLINE";          break;
        case FAULT_CODE_518P_SENSOR_ERR:       code_str = "518P_SENSOR_ERR";       break;
        case FAULT_CODE_WIND_SPEED_LOW:         code_str = "WIND_SPEED_LOW";         break;
        case FAULT_CODE_WIND_SENSOR_OFFLINE:    code_str = "WIND_SENSOR_OFFLINE";    break;
        case FAULT_CODE_LIMIT_SWITCH_ON:        code_str = "LIMIT_SWITCH_ON";        break;
        case FAULT_CODE_LIMIT_SWITCH_OFF:       code_str = "LIMIT_SWITCH_OFF";       break;
        case FAULT_CODE_LIMIT_SWITCH_BLDC_UP:   code_str = "LIMIT_SWITCH_BLDC_UP";   break;
        case FAULT_CODE_LIMIT_SWITCH_BLDC_DOWN: code_str = "LIMIT_SWITCH_BLDC_DOWN"; break;
        case FAULT_CODE_LIMIT_SWITCH_STUCK:     code_str = "LIMIT_SWITCH_STUCK";     break;
        case FAULT_CODE_518P_SENSOR_TYPE_MISMATCH: code_str = "518P_SENSOR_TYPE_MISMATCH"; break;
        default:                                code_str = "UNKNOWN";               break;
    }

    char time_buf[32];
    sys_time_get_string(time_buf, sizeof(time_buf));

    cJSON *root = cJSON_CreateObject();
    if (root != NULL) {
        cJSON_AddStringToObject(root, "info", "alarm");
        cJSON_AddNumberToObject(root, "code", code);
        cJSON_AddStringToObject(root, "name", code_str);
        cJSON_AddStringToObject(root, "time", time_buf);
        cJSON_AddStringToObject(root, "message", message);

        char json_buf[256];
        memset(json_buf, 0, sizeof(json_buf));
        if (cJSON_PrintPreallocated(root, json_buf, sizeof(json_buf), 0)) {
            /* JSON 末尾追加 \r\n 作为结束符 */
            size_t len = strlen(json_buf);
            if (len + 3 < sizeof(json_buf)) {
                json_buf[len] = '\r';
                json_buf[len + 1] = '\n';
                json_buf[len + 2] = '\0';
            }
            linux_shell_send(json_buf);
            debug_shell_send(json_buf);
        }
        cJSON_Delete(root);
    }
}

/* ==================== 518P 参数访问接口 ==================== */

void sys_get_518p_last_read(float *pv, float *sv, uint8_t *ctrl)
{
    if (pv != NULL)
        *pv = g_sys.p518p.pv;
    if (sv != NULL)
        *sv = g_sys.p518p.sv;
    if (ctrl != NULL)
        *ctrl = g_sys.p518p.ctrl;
}

sys_518p_status_t sys_get_518p_status(void)
{
    return g_sys.p518p.status;
}

void sys_set_518p_status(sys_518p_status_t status)
{
    g_sys.p518p.status = status;
}

/* ==================== 故障码管理接口 ==================== */

fault_code_t sys_get_fault_code(void)
{
    return g_sys.fault_code;
}

void sys_set_fault_code(fault_code_t code)
{
    g_sys.fault_code = code;
}

bool sys_is_alarm_active(void)
{
    return g_sys.alarm_active;
}

void sys_trigger_alarm(fault_code_t code, const char *message)
{
    g_sys.fault_code = code;
    g_sys.alarm_active = true;
    send_alarm_json(code, message);
}

void sys_clear_alarm(void)
{
    g_sys.fault_code = FAULT_CODE_NONE;
    g_sys.alarm_active = false;
}

/* ==================== 时间管理接口 ==================== */

bool sys_time_set(uint32_t year, uint32_t month, uint32_t day, uint32_t hour, uint32_t minute)
{
    /* 日志使用 32 位 Unix 秒数，接受可完整表示的年份。 */
    if (year < 1970 || year > 2105 || month < 1 || month > 12 ||
        day < 1 || day > get_days_in_month((uint16_t)year, (uint8_t)month) ||
        hour > 23 || minute > 59) {
        return false;
    }

    taskENTER_CRITICAL();
    g_sys.time.year   = (uint16_t)year;
    g_sys.time.month  = (uint8_t)month;
    g_sys.time.day    = (uint8_t)day;
    g_sys.time.hour   = (uint8_t)hour;
    g_sys.time.minute = (uint8_t)minute;
    g_sys.time.second = 0;
    g_sys.time.synced = true;
    taskEXIT_CRITICAL();
    return true;
}

bool sys_time_sync_from_json(const char *json_str)
{
    if (json_str == NULL)
        return false;

    cJSON *root = cJSON_Parse(json_str);
    if (root == NULL)
        return false;

    cJSON *type = cJSON_GetObjectItem(root, "type");
    if (!cJSON_IsString(type) || strcmp(type->valuestring, "time_sync") != 0) {
        cJSON_Delete(root);
        return false;
    }

    cJSON *year  = cJSON_GetObjectItem(root, "year");
    cJSON *month = cJSON_GetObjectItem(root, "month");
    cJSON *day   = cJSON_GetObjectItem(root, "day");
    cJSON *hour  = cJSON_GetObjectItem(root, "hour");
    cJSON *minute = cJSON_GetObjectItem(root, "minute");

    if (!cJSON_IsNumber(year) || !cJSON_IsNumber(month) || !cJSON_IsNumber(day) ||
        !cJSON_IsNumber(hour) || !cJSON_IsNumber(minute)) {
        cJSON_Delete(root);
        return false;
    }

    bool ok = sys_time_set(year->valueint, month->valueint, day->valueint, hour->valueint, minute->valueint);
    cJSON_Delete(root);
    return ok;
}

uint32_t sys_time_get_total_seconds(void)
{
    taskENTER_CRITICAL();
    uint16_t y = g_sys.time.year;
    uint8_t mo = g_sys.time.month;
    uint8_t d  = g_sys.time.day;
    uint8_t h  = g_sys.time.hour;
    uint8_t mi = g_sys.time.minute;
    uint8_t s  = g_sys.time.second;
    taskEXIT_CRITICAL();

    uint32_t days = 0;
    for (uint16_t yy = 1970; yy < y; yy++) {
        days += is_leap_year(yy) ? 366 : 365;
    }
    for (uint8_t mm = 1; mm < mo; mm++) {
        days += get_days_in_month(y, mm);
    }
    days += (d - 1);

    return (uint32_t)days * 86400UL + (uint32_t)h * 3600UL + (uint32_t)mi * 60UL + s;
}

/**
 * @brief 获取 64 位毫秒级 Unix 时间戳（用于 FlashDB TSDB 索引）
 * @return Unix 时间戳（毫秒），格式为 seconds * 1000 + ms
 */
int64_t sys_time_get_timestamp_ms(void)
{
    uint32_t seconds = sys_time_get_total_seconds();
    uint32_t ms = 0;
    if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED) {
        ms = (uint32_t)(xTaskGetTickCount() % configTICK_RATE_HZ);
    }
    return (int64_t)seconds * 1000LL + (int64_t)ms;
}

void sys_time_get_string(char *buf, size_t len)
{
    if (buf == NULL || len == 0)
        return;

    taskENTER_CRITICAL();
    uint16_t y  = g_sys.time.year;
    uint8_t mo = g_sys.time.month;
    uint8_t d  = g_sys.time.day;
    uint8_t h  = g_sys.time.hour;
    uint8_t mi = g_sys.time.minute;
    uint8_t s  = g_sys.time.second;
    taskEXIT_CRITICAL();

    snprintf(buf, len, "%04u/%02u/%02u %02u:%02u:%02u",
             y, mo, d, h, mi, s);
}

/**
 * @brief 将指定时间戳转换为可读字符串
 */
void sys_time_tostring(uint32_t timestamp, char *buf, size_t len)
{
    if (buf == NULL || len == 0)
        return;

    if (timestamp == 0) {
        snprintf(buf, len, "N/A");
        return;
    }

    uint32_t total_days = timestamp / 86400UL;
    uint32_t remaining = timestamp % 86400UL;
    uint8_t hour = remaining / 3600UL;
    remaining %= 3600UL;
    uint8_t minute = remaining / 60UL;
    uint8_t second = remaining % 60UL;

    uint16_t year = 1970;
    uint8_t month = 1;
    uint8_t day = 1;

    uint32_t days_left = total_days;
    while (days_left >= 365) {
        uint32_t days_in_year = is_leap_year(year) ? 366 : 365;
        if (days_left >= days_in_year) {
            days_left -= days_in_year;
            year++;
        } else {
            break;
        }
    }

    for (uint8_t m = 1; m <= 12; m++) {
        uint8_t dim = get_days_in_month(year, m);
        if (days_left >= dim) {
            days_left -= dim;
        } else {
            month = m;
            day = (uint8_t)(days_left + 1);
            break;
        }
    }

    snprintf(buf, len, "%04u/%02u/%02u %02u:%02u:%02u",
             year, month, day, hour, minute, second);
}

/* ==================== 初始化 ==================== */

void sys_params_init(void)
{
    memset(&g_sys, 0, sizeof(g_sys));

    /* 默认时间: 2026/04/27 08:00:00 */
    g_sys.time.year   = 2026;
    g_sys.time.month  = 4;
    g_sys.time.day    = 27;
    g_sys.time.hour   = 8;
    g_sys.time.minute = 0;
    g_sys.time.second = 0;
    g_sys.time.synced = false;

    /* 518P 初始状态 */
    g_sys.p518p.status = SYS_518P_STATUS_NORMAL;

    /* 创建软件定时器，每秒触发一次 */
    if (s_time_tick_timer == NULL) {
        s_time_tick_timer = xTimerCreate(
            "TimeTick",
            pdMS_TO_TICKS(1000),
            pdTRUE,           /* 自动重载 */
            NULL,
            time_tick_timer_callback
        );
        if (s_time_tick_timer != NULL) {
            xTimerStart(s_time_tick_timer, 0);
        }
    }
}
