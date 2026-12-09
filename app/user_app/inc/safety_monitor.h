/**
 * @file safety_monitor.h
 * @brief 安全监控模块
 *
 * 功能：
 * - 518P 通信心跳监控：每秒轮询，超时认为掉线
 * - 风速监控：每10s检测，风扇开启时风速<2m/s则报警；10s无响应视为掉线
 * - 限位开关加热连锁：加热时任一限位触发则报警
 * - 系统时间维护：软件定时器每秒计数，支持上位机校时
 */

#ifndef SAFETY_MONITOR_H
#define SAFETY_MONITOR_H

#include <stdint.h>
#include <stdbool.h>
#include "cmsis_os.h"
#include "sys_params.h"

/* ==================== 风速监控阈值 ==================== */

/** 风速报警阈值 (m/s)，加热时风速低于此值触发报警 */
#ifndef SAFETY_WIND_SPEED_LOW_THRESHOLD
#define SAFETY_WIND_SPEED_LOW_THRESHOLD   2.0f
#endif

/** 风速计掉线超时阈值（秒），10秒无响应视为掉线 */
#ifndef SAFETY_WIND_SENSOR_OFFLINE_TIMEOUT_SEC
#define SAFETY_WIND_SENSOR_OFFLINE_TIMEOUT_SEC  10
#endif

/** 风速监控周期（秒） */
#ifndef SAFETY_WIND_MONITOR_INTERVAL_SEC
#define SAFETY_WIND_MONITOR_INTERVAL_SEC  10
#endif

/** 518P 掉线超时阈值（秒） */
#ifndef SAFETY_518P_OFFLINE_TIMEOUT_SEC
#define SAFETY_518P_OFFLINE_TIMEOUT_SEC 60
#endif

/* ==================== 加热连锁接口 ==================== */

/**
 * @brief 检查加热时限位连锁是否正常
 *        当加热激活（heating_active = true）时，任一限位开关触发则返回 false
 * @return true: 连锁正常（可以加热）, false: 连锁触发（禁止加热）
 */
bool safety_check_limit_interlock(void);

/**
 * @brief 触发加热连锁报警
 *        当加热期间检测到限位触发时调用，停止加热并发送报警
 * @param limit_id: 触发的限位 ID
 */
void safety_trigger_limit_interlock_alarm(uint8_t limit_id);

/* ==================== 报警复位（通过shell命令） ==================== */

/**
 * @brief 通过 shell 命令复位报警
 *        清除故障码和报警状态，恢复正常运行
 */
void safety_alarm_reset(void);

/**
 * @brief 获取当前是否处于报警状态
 */
bool safety_is_alarm_active(void);

/**
 * @brief 获取当前故障码
 */
fault_code_t safety_get_fault_code(void);

/* ==================== 模块初始化 ==================== */

/**
 * @brief 初始化安全监控模块
 *        创建 518P 监控任务、限位监控任务、风速监控任务，创建时间节拍软件定时器
 */
void safety_monitor_init(void);
void safety_518p_load_sensor_type(void);

bool safety_518p_lock(void);
void safety_518p_unlock(void);
bool safety_518p_stop(void);
/* Call with the 518P lock held. */
bool safety_518p_stop_locked(void);
void safety_518p_track_start(bool self_tuning);
bool safety_518p_sensor_type_valid(long sensor_type);
bool safety_518p_sensor_restore_done(void);
bool safety_518p_save_sensor_type(uint16_t sensor_type);

typedef enum {
    SENSOR_TYPE_MATCH,
    SENSOR_TYPE_MISMATCH,
    SENSOR_TYPE_READ_FAILED,
    SENSOR_TYPE_STORAGE_UNAVAILABLE,
    SENSOR_TYPE_STOP_PENDING
} safety_sensor_type_result_t;

/* The caller holds the 518P lock through the check and heating command. */
safety_sensor_type_result_t safety_518p_check_sensor_type(uint16_t *expected, uint16_t *actual);

/* ==================== 任务函数声明 ==================== */

/**
 * @brief 518P 监控任务
 *        每秒轮询 518P 温度，超时则认为掉线，触发故障处理
 */
void safety_518p_monitor_task(void const *argument);

/**
 * @brief 限位开关监控任务
 *        每 10ms 检测一次限位开关，触发时紧急停止对应电机
 *        加热时检测到限位触发，触发加热连锁报警
 */
void safety_limit_monitor_task(void const *argument);

/**
 * @brief 风速监控任务
 *        每 10 秒检测一次风速：
 *        - 风速计掉线超过 10 秒，触发 WIND_SENSOR_OFFLINE 报警
 *        - 风扇开启时风速 < 2m/s，触发 WIND_SPEED_LOW 报警
 */

#endif /* SAFETY_MONITOR_H */
