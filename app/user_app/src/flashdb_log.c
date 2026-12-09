/**
 * @file flashdb_log.c
 * @brief FlashDB 日志模块实现
 *
 * 使用 FlashDB TSDB 存储运行日志和故障日志：
 * - 运行日志分区: fdb_run_log (起始地址 0x100000, 大小 2MB)
 * - 故障日志分区: fdb_fault_log (起始地址 0x300000, 大小 3MB)
 *
 * FAL 分区名对应:
 * - fdb_run_log   -> W25Q128 0x100000 ~ 0x2FFFFF
 * - fdb_fault_log -> W25Q128 0x300000 ~ 0x5FFFFF
 */

#include "flashdb_log.h"
#include "sys_params.h"
#include "flashdb.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include <stdint.h>
#include <string.h>

#ifdef FDB_USING_TIMESTAMP_64BIT
#define FDB_LOG_TIME_MAX  INT64_MAX
#else
#define FDB_LOG_TIME_MAX  INT32_MAX
#endif

/* ==================== FlashDB 实例 ==================== */

/* 每个日志库绑定自己的互斥锁，FlashDB 通过回调在读写时加锁。 */
static struct {
    struct fdb_tsdb db;      /* 对应运行或故障日志分区的时序数据库实例。 */
    SemaphoreHandle_t lock; /* 该库独用的读写互斥锁，由 FlashDB 回调获取和释放。 */
} s_run_log, s_fault_log;

static bool s_log_inited = false;

/* ==================== FlashDB 互斥锁 ==================== */
/* 回调签名必须是 void (*)(fdb_db_t db)，db_lock 宏会传入 db 指针 */

static void run_log_storage_lock(fdb_db_t db)
{
    (void)db;
    if (s_run_log.lock != NULL && xTaskGetSchedulerState() == taskSCHEDULER_RUNNING) {
        xSemaphoreTake(s_run_log.lock, portMAX_DELAY);
    }
}

static void run_log_storage_unlock(fdb_db_t db)
{
    (void)db;
    if (s_run_log.lock != NULL && xTaskGetSchedulerState() == taskSCHEDULER_RUNNING) {
        xSemaphoreGive(s_run_log.lock);
    }
}

static void fault_log_storage_lock(fdb_db_t db)
{
    (void)db;
    if (s_fault_log.lock != NULL && xTaskGetSchedulerState() == taskSCHEDULER_RUNNING) {
        xSemaphoreTake(s_fault_log.lock, portMAX_DELAY);
    }
}

static void fault_log_storage_unlock(fdb_db_t db)
{
    (void)db;
    if (s_fault_log.lock != NULL && xTaskGetSchedulerState() == taskSCHEDULER_RUNNING) {
        xSemaphoreGive(s_fault_log.lock);
    }
}

/* ==================== 时间戳回调（在 db_lock 保护下调用） ==================== */

/**
 * @brief 确保时间戳严格大于上一条记录，避免同毫秒/回退时间导致 TSDB 拒写
 */
static fdb_time_t next_record_id(fdb_time_t last)
{
    /* At exhaustion FlashDB rejects the duplicate rather than wrapping. */
    return last < INT32_MAX ? last + 1 : last;
}

static fdb_time_t get_run_log_timestamp(void)
{
    return next_record_id(s_run_log.db.last_time);
}

static fdb_time_t get_fault_log_timestamp(void)
{
    return next_record_id(s_fault_log.db.last_time);
}

/* ==================== 内部辅助函数 ==================== */

/**
 * @brief 写入运行日志内部函数
 */
static void run_log_write_internal(uint8_t level, uint16_t event_code, const char *msg)
{
    if (!s_log_inited) return;

    run_log_entry_t entry;
    memset(&entry, 0, sizeof(entry));
    /* 日志内容保存标准 32 位 Unix 秒级时间戳 */
    entry.timestamp      = sys_time_get_total_seconds();
    entry.level          = level;
    entry.event_code     = event_code;
    if (msg != NULL) {
        strncpy(entry.message, msg, sizeof(entry.message) - 1);
    }
    entry.pv             = g_sys.p518p.pv;
    entry.sv             = g_sys.p518p.sv;
    entry.heating_active = g_sys.p518p.heating_active ? 1 : 0;
    entry.limit_up       = g_sys.p518p.limit_up_triggered ? 1 : 0;

    struct fdb_blob blob;
    fdb_blob_make(&blob, &entry, sizeof(entry));
    /* fdb_tsl_append 内部在持锁状态下调用 get_run_log_timestamp()，消除多任务竞态 */
    fdb_tsl_append(&s_run_log.db, &blob);
}

/* ==================== 运行日志写入 ==================== */

void run_log_info(uint16_t event_code, const char *msg)
{
    run_log_write_internal(LOG_LEVEL_INFO, event_code, msg);
}

void run_log_warn(uint16_t event_code, const char *msg)
{
    run_log_write_internal(LOG_LEVEL_WARN, event_code, msg);
}

void run_log_critical(uint16_t event_code, const char *msg)
{
    run_log_write_internal(LOG_LEVEL_CRITICAL, event_code, msg);
}

/* ==================== 故障日志写入 ==================== */

void fault_log_write(uint8_t fault_code, const char *msg, bool cleared)
{
    if (!s_log_inited) return;

    uint32_t now_sec = sys_time_get_total_seconds();
    fault_log_entry_t entry;
    memset(&entry, 0, sizeof(entry));
    entry.timestamp  = now_sec;
    entry.fault_code = fault_code;
    if (msg != NULL) {
        strncpy(entry.message, msg, sizeof(entry.message) - 1);
    }
    entry.cleared = cleared ? 1 : 0;
    if (cleared) {
        entry.clear_timestamp = now_sec;
    }

    struct fdb_blob blob;
    fdb_blob_make(&blob, &entry, sizeof(entry));
    /* fdb_tsl_append 内部在持锁状态下调用 get_fault_log_timestamp()，消除多任务竞态 */
    fdb_tsl_append(&s_fault_log.db, &blob);
}

/* ==================== 查询回调上下文 ==================== */

/* Collect a consistent result while the FlashDB iterator owns the DB lock.
 * The caller transmits only after the iterator has released it. */
struct query_ctx {
    fdb_tsdb_t db;
    uint32_t start, end, total;
    unsigned char *entries;
    size_t entry_size;
    int capacity, count;
};

static bool collect_record(fdb_tsl_t tsl, void *arg)
{
    struct query_ctx *q = arg;
    struct fdb_blob blob;
    uint32_t event_time;
    if (tsl->status != FDB_TSL_WRITE) return false;
    ++q->total;
    if (q->count == q->capacity) return false;
    unsigned char *dst = q->entries + q->count * q->entry_size;
    if (fdb_blob_read((fdb_db_t)q->db, fdb_tsl_to_blob(tsl,
            fdb_blob_make(&blob, dst, q->entry_size))) != q->entry_size) return false;
    /* Both persistent payloads begin with the event time in seconds. */
    memcpy(&event_time, dst, sizeof(event_time));
    if (event_time < q->start || (q->end && event_time > q->end)) return false;
    if (q->db == &s_run_log.db) {
        run_log_entry_t *e = (run_log_entry_t *)dst;
        e->message[sizeof(e->message)-1] = 0;
    } else {
        fault_log_entry_t *e = (fault_log_entry_t *)dst;
        e->message[sizeof(e->message)-1] = 0;
    }
    ++q->count;
    return false;
}

static int snapshot(fdb_tsdb_t db, uint32_t start, uint32_t end,
                    void *entries, size_t size, int limit, uint32_t *total)
{
    struct query_ctx q = {db, start, end, 0, entries, size, limit, 0};
    if (s_log_inited && entries && limit > 0) {
        if (start || end) fdb_tsl_iter(db, collect_record, &q);
        else fdb_tsl_iter_reverse(db, collect_record, &q);
    }
    if (total) *total = q.total;
    return q.count;
}

int run_log_snapshot(uint32_t start, uint32_t end, run_log_entry_t *entries,
                     int limit, uint32_t *total)
{
    return snapshot(&s_run_log.db, start, end, entries, sizeof(*entries), limit, total);
}

int run_log_query(uint32_t start, uint32_t end, run_log_entry_t *entries, int limit)
{
    return run_log_snapshot(start, end, entries, limit, NULL);
}

int fault_log_snapshot(uint32_t start, uint32_t end, fault_log_entry_t *entries,
                     int limit, uint32_t *total)
{
    return snapshot(&s_fault_log.db, start, end, entries, sizeof(*entries), limit, total);
}

int fault_log_query(uint32_t start, uint32_t end, fault_log_entry_t *entries, int limit)
{
    return fault_log_snapshot(start, end, entries, limit, NULL);
}

/* ==================== 条目计数 ==================== */

uint32_t run_log_get_count(void)
{
    if (!s_log_inited) return 0;
    return (uint32_t)fdb_tsl_query_count(&s_run_log.db, 0, FDB_LOG_TIME_MAX, FDB_TSL_WRITE);
}

uint32_t fault_log_get_count(void)
{
    if (!s_log_inited) return 0;
    return (uint32_t)fdb_tsl_query_count(&s_fault_log.db, 0, FDB_LOG_TIME_MAX, FDB_TSL_WRITE);
}

/* ==================== 初始化 ==================== */

int flashdb_log_init(void)
{
    fdb_err_t ret;

    if (s_log_inited) {
        return 0;
    }

    /* 创建互斥锁，保护 FlashDB TSDB 读写 */
    if (s_run_log.lock == NULL) {
        s_run_log.lock = xSemaphoreCreateMutex();
        if (s_run_log.lock == NULL) {
            return -3;
        }
    }
    if (s_fault_log.lock == NULL) {
        s_fault_log.lock = xSemaphoreCreateMutex();
        if (s_fault_log.lock == NULL) {
            return -4;
        }
    }

    memset(&s_run_log.db, 0, sizeof(s_run_log.db));
    fdb_tsdb_control(&s_run_log.db, FDB_TSDB_CTRL_SET_LOCK,   (void *)run_log_storage_lock);
    fdb_tsdb_control(&s_run_log.db, FDB_TSDB_CTRL_SET_UNLOCK, (void *)run_log_storage_unlock);
    ret = fdb_tsdb_init(&s_run_log.db, "run_log", "fdb_run_log",
                        get_run_log_timestamp, sizeof(run_log_entry_t), NULL);
    if (ret != FDB_NO_ERR) {
        return -1;
    }

    memset(&s_fault_log.db, 0, sizeof(s_fault_log.db));
    fdb_tsdb_control(&s_fault_log.db, FDB_TSDB_CTRL_SET_LOCK,   (void *)fault_log_storage_lock);
    fdb_tsdb_control(&s_fault_log.db, FDB_TSDB_CTRL_SET_UNLOCK, (void *)fault_log_storage_unlock);
    ret = fdb_tsdb_init(&s_fault_log.db, "fault_log", "fdb_fault_log",
                        get_fault_log_timestamp, sizeof(fault_log_entry_t), NULL);
    if (ret != FDB_NO_ERR) {
        return -2;
    }

    s_log_inited = true;
    return 0;
}
