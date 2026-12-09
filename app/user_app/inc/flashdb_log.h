/**
 * @file flashdb_log.h
 * @brief FlashDB 日志记录接口
 *
 * 提供运行日志和故障报警日志的写入和查询接口。
 * - 运行日志 (Object ID=1): 记录系统运行事件 (加热启停、518P离线恢复等)
 * - 故障日志 (Object ID=2): 记录故障触发和恢复
 *
 * 保留正式版 32 位 TSDB 索引格式，新记录按写入顺序编号。
 * 日志结构体内部 timestamp / clear_timestamp 字段存储标准 32 位 Unix 秒级时间戳。
 */

#ifndef FLASHDB_LOG_H
#define FLASHDB_LOG_H

#include <stdint.h>
#include <stdbool.h>
#include "flashdb.h"

/* ==================== 日志等级 ==================== */

#define LOG_LEVEL_INFO     0  /**< 普通信息 */
#define LOG_LEVEL_WARN     1  /**< 警告 */
#define LOG_LEVEL_CRITICAL 2  /**< 严重/紧急 */

/* ==================== 运行日志事件码 ==================== */

#define EVT_518P_OFFLINE        0x0001  /**< 518P 掉线 */
#define EVT_518P_ONLINE         0x0002  /**< 518P 恢复在线 */
#define EVT_HEATING_START       0x0003  /**< 加热启动 */
#define EVT_HEATING_STOP        0x0004  /**< 加热停止 */
#define EVT_TEMP_REACHED        0x0005  /**< 温度到达目标 */
#define EVT_TEMP_DEVIATION      0x0006  /**< 温度偏差超限 */
#define EVT_LIMIT_UP_REACHED    0x0007  /**< 夹具升到上限位 */
#define EVT_LIMIT_DOWN_REACHED  0x0008  /**< 夹具降到下限位 */
#define EVT_WIND_OFFLINE        0x0009  /**< 风速计掉线 */
#define EVT_WIND_ONLINE         0x000A  /**< 风速计恢复在线 */
#define EVT_SENSOR_ABNORMAL     0x000B  /**< 518P 传感器异常 */
#define EVT_SENSOR_RECOVERED    0x000C  /**< 518P 传感器恢复 */
#define EVT_SYSTEM_BOOT         0x000D  /**< 系统上电/重启 */
#define EVT_USER_STOP           0x000E  /**< 用户手动停止加热 */
#define EVT_LIMIT_ALARM_CLEARED 0x000F  /**< 限位报警自动清除 */
#define EVT_518P_SENSOR_CONFIG  0x0010  /**< 518P 传感器类型配置 */

/* ==================== 日志数据结构 ==================== */

/** 运行日志条目 */
typedef struct {
    uint32_t timestamp;       /**< Unix 时间戳 (秒) */
    uint8_t  level;           /**< 日志等级 LOG_LEVEL_xxx */
    uint16_t event_code;      /**< 事件码 EVT_xxx */
    char     message[64];     /**< 描述信息 */
    float    pv;              /**< 当前温度 PV */
    float    sv;              /**< 目标温度 SV */
    uint8_t  heating_active;  /**< 加热状态 */
    uint8_t  limit_up;       /**< 上限位状态 */
} run_log_entry_t;

/** 故障日志条目 */
typedef struct {
    uint32_t timestamp;           /**< Unix 时间戳 (秒) */
    uint8_t  fault_code;          /**< 故障码 fault_code_t */
    char     message[64];         /**< 故障描述 */
    uint8_t  cleared;             /**< 0=未清除, 1=已清除 */
    uint32_t clear_timestamp;     /**< 清除时间 (秒, 仅 cleared==1 时有效) */
} fault_log_entry_t;

/* ==================== 查询结果缓冲 ==================== */

/** 日志查询最大条数 */
#define LOG_QUERY_MAX_COUNT  50

/* ==================== 初始化 ==================== */

/**
 * @brief FlashDB 日志模块初始化
 * @note 需在系统初始化阶段调用 (sys_params_init 之后)
 * @return 0=成功, 负值=失败
 */
int flashdb_log_init(void);

/* ==================== 运行日志写入接口 ==================== */

/**
 * @brief 记录 INFO 级别事件
 */
void run_log_info(uint16_t event_code, const char *msg);

/**
 * @brief 记录 WARN 级别事件
 */
void run_log_warn(uint16_t event_code, const char *msg);

/**
 * @brief 记录 CRITICAL 级别事件
 */
void run_log_critical(uint16_t event_code, const char *msg);

/* ==================== 故障日志写入接口 ==================== */

/**
 * @brief 记录故障事件
 * @param fault_code 故障码 (参见 fault_code_t)
 * @param msg 故障描述
 * @param cleared false=故障触发, true=故障清除
 */
void fault_log_write(uint8_t fault_code, const char *msg, bool cleared);

/* ==================== 日志查询接口 ==================== */

/* Capture up to limit entries and the total from the same scan. */
int run_log_snapshot(uint32_t start, uint32_t end, run_log_entry_t *entries,
                     int limit, uint32_t *total);

/**
 * @brief 查询运行日志
 * @param time_start 起始时间戳 (秒)，0 表示不限制
 * @param time_end   结束时间戳 (秒)，0 表示不限制
 * @param entries    输出缓冲区
 * @param max_count  最大返回条数
 * @return 实际返回条数
 */
int run_log_query(uint32_t time_start, uint32_t time_end,
                  run_log_entry_t *entries, int max_count);

/* Capture up to limit entries and the total from the same scan. */
int fault_log_snapshot(uint32_t start, uint32_t end, fault_log_entry_t *entries,
                     int limit, uint32_t *total);

/**
 * @brief 查询故障日志
 * @param time_start 起始时间戳 (秒)，0 表示不限制
 * @param time_end   结束时间戳 (秒)，0 表示不限制
 * @param entries    输出缓冲区
 * @param max_count  最大返回条数
 * @return 实际返回条数
 */
int fault_log_query(uint32_t time_start, uint32_t time_end,
                    fault_log_entry_t *entries, int max_count);

/**
 * @brief 获取运行日志总条数
 */
uint32_t run_log_get_count(void);

/**
 * @brief 获取故障日志总条数
 */
uint32_t fault_log_get_count(void);

#endif /* FLASHDB_LOG_H */
