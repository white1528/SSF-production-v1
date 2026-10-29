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
#include "semphr.h"
#include <string.h>

/* ==================== FlashDB 实例 ==================== */

static struct fdb_tsdb g_run_log;
static struct fdb_tsdb g_fault_log;
static SemaphoreHandle_t s_run_log_lock = NULL;
static SemaphoreHandle_t s_fault_log_lock = NULL;

static bool s_log_inited = false;

/* ==================== FlashDB 互斥锁 ==================== */
/* 回调签名必须是 void (*)(fdb_db_t db)，db_lock 宏会传入 db 指针 */

static void run_log_storage_lock(fdb_db_t db)
{
    (void)db;
    if (s_run_log_lock != NULL) {
        xSemaphoreTake(s_run_log_lock, portMAX_DELAY);
    }
}

static void run_log_storage_unlock(fdb_db_t db)
{
    (void)db;
    if (s_run_log_lock != NULL) {
        xSemaphoreGive(s_run_log_lock);
    }
}

static void fault_log_storage_lock(fdb_db_t db)
{
    (void)db;
    if (s_fault_log_lock != NULL) {
        xSemaphoreTake(s_fault_log_lock, portMAX_DELAY);
    }
}

static void fault_log_storage_unlock(fdb_db_t db)
{
    (void)db;
    if (s_fault_log_lock != NULL) {
        xSemaphoreGive(s_fault_log_lock);
    }
}

/* ==================== 时间戳回调 ==================== */

static fdb_time_t get_timestamp(void)
{
    return (fdb_time_t)sys_time_get_timestamp_ms();
}

/**
 * @brief 确保时间戳大于指定最小值
 */
static fdb_time_t ensure_increment_timestamp(fdb_time_t ts, fdb_time_t min_ts)
{
    if (ts <= min_ts) {
        return min_ts + 1;
    }
    return ts;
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
    entry.timestamp = get_timestamp();
    /* 确保时间戳递增，防止同秒内多次调用导致重复 */
    entry.timestamp = ensure_increment_timestamp(entry.timestamp, g_run_log.last_time);
    entry.level     = level;
    entry.event_code = event_code;
    strncpy(entry.message, msg, sizeof(entry.message) - 1);
    entry.pv = g_sys.p518p.pv;
    entry.sv = g_sys.p518p.sv;
    entry.heating_active = g_sys.p518p.heating_active ? 1 : 0;
    entry.limit_up = g_sys.p518p.limit_up_triggered ? 1 : 0;

    struct fdb_blob blob;
    fdb_blob_make(&blob, &entry, sizeof(entry));
    fdb_tsl_append_with_ts(&g_run_log, &blob, entry.timestamp);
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

    fault_log_entry_t entry;
    memset(&entry, 0, sizeof(entry));
    entry.timestamp = get_timestamp();
    /* 确保时间戳递增，防止同秒内多次调用导致重复 */
    entry.timestamp = ensure_increment_timestamp(entry.timestamp, g_fault_log.last_time);
    entry.fault_code = fault_code;
    strncpy(entry.message, msg, sizeof(entry.message) - 1);
    entry.cleared = cleared ? 1 : 0;
    if (cleared) {
        entry.clear_timestamp = get_timestamp();
    }

    struct fdb_blob blob;
    fdb_blob_make(&blob, &entry, sizeof(entry));
    fdb_tsl_append_with_ts(&g_fault_log, &blob, entry.timestamp);
}

/* ==================== 查询回调上下文 ==================== */

struct query_cb_ctx {
    void *entries;
    uint32_t time_start;
    uint32_t time_end;
    int max_count;
    int result_count;
    bool is_run_log;
};

static bool run_log_query_cb(fdb_tsl_t tsl, void *arg)
{
    struct query_cb_ctx *ctx = (struct query_cb_ctx *)arg;

    if (tsl->time < ctx->time_start || tsl->time > ctx->time_end) {
        return false;
    }

    if (ctx->result_count >= ctx->max_count) {
        return true;
    }

    run_log_entry_t *dst = ((run_log_entry_t *)ctx->entries) + ctx->result_count;
    struct fdb_blob blob;
    fdb_blob_make(&blob, dst, sizeof(run_log_entry_t));
    fdb_tsl_to_blob(tsl, &blob);
    ctx->result_count++;
    return false;
}

static bool fault_log_query_cb(fdb_tsl_t tsl, void *arg)
{
    struct query_cb_ctx *ctx = (struct query_cb_ctx *)arg;

    if (tsl->time < ctx->time_start || tsl->time > ctx->time_end) {
        return false;
    }

    if (ctx->result_count >= ctx->max_count) {
        return true;
    }

    fault_log_entry_t *dst = ((fault_log_entry_t *)ctx->entries) + ctx->result_count;
    struct fdb_blob blob;
    fdb_blob_make(&blob, dst, sizeof(fault_log_entry_t));
    fdb_tsl_to_blob(tsl, &blob);
    ctx->result_count++;
    return false;
}

/* ==================== 日志查询 ==================== */

int run_log_query(uint32_t time_start, uint32_t time_end,
                  run_log_entry_t *entries, int max_count)
{
    if (!s_log_inited || entries == NULL || max_count <= 0) {
        return 0;
    }

    if (time_start == 0 && time_end == 0) {
        time_end = (uint32_t)-1;
    }

    struct query_cb_ctx ctx = {
        .entries      = entries,
        .time_start   = time_start,
        .time_end     = time_end,
        .max_count    = max_count,
        .result_count = 0,
        .is_run_log   = true,
    };

    fdb_tsl_iter_by_time(&g_run_log, time_start, time_end, run_log_query_cb, &ctx);
    return ctx.result_count;
}

int fault_log_query(uint32_t time_start, uint32_t time_end,
                    fault_log_entry_t *entries, int max_count)
{
    if (!s_log_inited || entries == NULL || max_count <= 0) {
        return 0;
    }

    if (time_start == 0 && time_end == 0) {
        time_end = (uint32_t)-1;
    }

    struct query_cb_ctx ctx = {
        .entries      = entries,
        .time_start   = time_start,
        .time_end     = time_end,
        .max_count    = max_count,
        .result_count = 0,
        .is_run_log   = false,
    };

    fdb_tsl_iter_by_time(&g_fault_log, time_start, time_end, fault_log_query_cb, &ctx);
    return ctx.result_count;
}

/* ==================== 条目计数 ==================== */

uint32_t run_log_get_count(void)
{
    if (!s_log_inited) return 0;
    return fdb_tsl_query_count(&g_run_log, 0, (fdb_time_t)-1, FDB_TSL_UNUSED);
}

uint32_t fault_log_get_count(void)
{
    if (!s_log_inited) return 0;
    return fdb_tsl_query_count(&g_fault_log, 0, (fdb_time_t)-1, FDB_TSL_UNUSED);
}

/* ==================== 初始化 ==================== */

int flashdb_log_init(void)
{
    fdb_err_t ret;

    /* 创建互斥锁，保护 FlashDB TSDB 读写 */
    if (s_run_log_lock == NULL) {
        s_run_log_lock = xSemaphoreCreateMutex();
        if (s_run_log_lock == NULL) {
            return -3;
        }
    }
    if (s_fault_log_lock == NULL) {
        s_fault_log_lock = xSemaphoreCreateMutex();
        if (s_fault_log_lock == NULL) {
            return -4;
        }
    }

    ret = fdb_tsdb_init(&g_run_log, "run_log", "fdb_run_log",
                        get_timestamp, sizeof(run_log_entry_t), NULL);
    if (ret != FDB_NO_ERR) {
        return -1;
    }
    fdb_tsdb_control(&g_run_log, FDB_TSDB_CTRL_SET_LOCK,   (void *)run_log_storage_lock);
    fdb_tsdb_control(&g_run_log, FDB_TSDB_CTRL_SET_UNLOCK, (void *)run_log_storage_unlock);

    ret = fdb_tsdb_init(&g_fault_log, "fault_log", "fdb_fault_log",
                        get_timestamp, sizeof(fault_log_entry_t), NULL);
    if (ret != FDB_NO_ERR) {
        return -2;
    }
    fdb_tsdb_control(&g_fault_log, FDB_TSDB_CTRL_SET_LOCK,   (void *)fault_log_storage_lock);
    fdb_tsdb_control(&g_fault_log, FDB_TSDB_CTRL_SET_UNLOCK, (void *)fault_log_storage_unlock);

    s_log_inited = true;
    return 0;
}
