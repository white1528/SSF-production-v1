/**
 * @file sys_params.h
 * @brief 全局系统参数结构体定义
 *
 * 统一管理所有模块的运行时参数，包括：
 * - 518P 温控器参数（PV/SV/ctrl）
 * - 风速监控参数
 * - 系统时间参数
 * - 加热器状态参数
 *
 * 使用单一全局实例 g_sys 供所有模块访问，避免分散的全局变量。
 */

#ifndef SYS_PARAMS_H
#define SYS_PARAMS_H

#include <stdint.h>
#include <stdbool.h>
#include "cmsis_os.h"

/* ==================== 518P 全局状态枚举 ==================== */

typedef enum {
    SYS_518P_STATUS_NORMAL = 0,      /**< 正常运行 */
    SYS_518P_STATUS_FAULT,           /**< 通信异常（掉线/故障） */
    SYS_518P_STATUS_SENSOR_ERR       /**< 温度传感器异常（温度超限） */
} sys_518p_status_t;

/* ==================== 系统故障码定义 ==================== */

typedef enum {
    FAULT_CODE_NONE = 0,
    FAULT_CODE_518P_OFFLINE,            /**< 518P 掉线 */
    FAULT_CODE_518P_SENSOR_ERR,         /**< 518P 温度传感器异常 */
    FAULT_CODE_WIND_SPEED_LOW,          /**< 加热时风速过低 */
    FAULT_CODE_WIND_SENSOR_OFFLINE,     /**< 风速计掉线 */
    FAULT_CODE_LIMIT_SWITCH_ON,         /**< 加热时门打开（ON限位触发） */
    FAULT_CODE_LIMIT_SWITCH_OFF,        /**< 加热时门打开（OFF限位触发） */
    FAULT_CODE_LIMIT_SWITCH_BLDC_UP,    /**< 加热时上行程开关触发 */
    FAULT_CODE_LIMIT_SWITCH_BLDC_DOWN,  /**< 加热时下行程开关触发 */
    FAULT_CODE_LIMIT_SWITCH_STUCK,      /**< 上下限位同时触发（限位开关故障） */
    FAULT_CODE_518P_SENSOR_TYPE_MISMATCH, /**< 518P 回读类型与保存值不一致 */
} fault_code_t;

/* ==================== 518P 参数子结构 ==================== */

typedef struct {
    float pv;           /**< 当前温度值 */
    float sv;           /**< 目标温度值 */
    uint8_t ctrl;       /**< 控制状态（自整定标志，上位机用） */
    uint32_t offline_sec;    /**< 掉线计时（秒） */
    bool is_online;          /**< 是否在线 */
    sys_518p_status_t status;  /**< 全局状态 */
    bool limit_up_triggered;   /**< 无刷电机上限位触发标志 */
    bool heating_active;        /**< 加热激活标志（用于安全连锁判断） */
} sys_518p_params_t;

/* ==================== 风速监控参数子结构 ==================== */

typedef struct {
    float speed;         /**< 当前风速值 (m/s) */
    bool is_online;          /**< 是否在线（10s无响应视为掉线） */
    uint32_t offline_sec;    /**< 掉线计时（秒） */
    bool heater_was_on;      /**< 上次检测时加热器是否开启（用于低风速报警判断） */
} sys_wind_params_t;

/* ==================== 系统时间参数子结构 ==================== */

typedef struct {
    uint16_t year;      /**< 年 */
    uint8_t month;      /**< 月 (1-12) */
    uint8_t day;        /**< 日 (1-31) */
    uint8_t hour;        /**< 时 (0-23) */
    uint8_t minute;     /**< 分 (0-59) */
    uint8_t second;     /**< 秒 (0-59) */
    bool synced;         /**< 是否已通过上位机校时 */
} sys_time_params_t;

/* ==================== 加热器参数子结构 ==================== */

typedef struct {
    bool is_active;     /**< 是否处于加热状态（518P 运行中） */
    uint8_t ctrl;       /**< 上次读取的 ctrl 值 */
} sys_heater_params_t;

/* ==================== 全局系统参数结构 ==================== */

typedef struct {
    /* --- 子模块参数 --- */
    sys_518p_params_t   p518p;     /**< 518P 温控器参数 */
    sys_wind_params_t   wind;       /**< 风速监控参数 */
    sys_time_params_t   time;       /**< 系统时间参数 */
    sys_heater_params_t heater;    /**< 加热器状态参数 */

    /* --- 当前故障码 --- */
    fault_code_t fault_code;

    /* --- 报警状态 --- */
    bool alarm_active;
} sys_params_t;

/* ==================== 外部全局实例声明 ==================== */

extern sys_params_t g_sys;

/* ==================== 518P 参数访问接口（兼容旧代码 s_518p_ctrl） ==================== */

/**
 * @brief 获取 518P 最近一次读取的温度数据
 * @param pv:   指向返回 PV（当前温度）的变量，可为 NULL
 * @param sv:   指向返回 SV（目标温度）的变量，可为 NULL
 * @param ctrl: 指向返回控制状态的变量，可为 NULL
 */
void sys_get_518p_last_read(float *pv, float *sv, uint8_t *ctrl);

/**
 * @brief 获取 518P 全局状态
 */
sys_518p_status_t sys_get_518p_status(void);

/**
 * @brief 设置 518P 全局状态
 */
void sys_set_518p_status(sys_518p_status_t status);

/**
 * @brief 获取当前故障码
 */
fault_code_t sys_get_fault_code(void);

/**
 * @brief 设置当前故障码
 */
void sys_set_fault_code(fault_code_t code);

/**
 * @brief 检查是否有报警激活
 */
bool sys_is_alarm_active(void);

/**
 * @brief 激活报警并设置故障码
 */
void sys_trigger_alarm(fault_code_t code, const char *message);

/**
 * @brief 清除报警和故障码
 */
void sys_clear_alarm(void);

/* ==================== 时间管理接口 ==================== */

/** @brief 设置设备日期和时间，成功时秒数清零。 */
bool sys_time_set(uint32_t year, uint32_t month, uint32_t day, uint32_t hour, uint32_t minute);

/**
 * @brief 兼容旧版上位机 JSON 校时请求
 *        JSON 格式: {"type":"time_sync","year":2026,"month":4,"day":22,"hour":10,"minute":30}
 * @return true: 解析成功, false: 解析失败
 */
bool sys_time_sync_from_json(const char *json_str);

/**
 * @brief 获取当前系统时间（秒为单位，距默认时间的天数）
 *        用于日志时间戳
 */
uint32_t sys_time_get_total_seconds(void);

/**
 * @brief 获取 64 位毫秒级 Unix 时间戳（用于 FlashDB TSDB 索引）
 * @return Unix 时间戳（毫秒），格式为 seconds * 1000 + ms
 */
int64_t sys_time_get_timestamp_ms(void);

/**
 * @brief 获取当前系统时间的可读字符串
 * @param buf: 输出缓冲区
 * @param len: 缓冲区长度
 */
void sys_time_get_string(char *buf, size_t len);

/**
 * @brief 将指定时间戳转换为可读字符串
 * @param timestamp: Unix 时间戳 (秒)
 * @param buf: 输出缓冲区
 * @param len: 缓冲区长度
 */
void sys_time_tostring(uint32_t timestamp, char *buf, size_t len);

/* ==================== 初始化 ==================== */

/**
 * @brief 全局系统参数初始化
 *        设置默认时间 2026/04/22 08:00:00，清除所有状态
 */
void sys_params_init(void);

#endif /* SYS_PARAMS_H */
