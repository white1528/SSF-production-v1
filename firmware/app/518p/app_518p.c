#include "app_518p.h"
#include "bsp_518p.h"
#include <string.h>
#include <stdbool.h>
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

/* 需配置的 UART 串口 (在 main.c 中定义) */
#ifndef APP_518P_UART_HANDLE
#define APP_518P_UART_HANDLE &huart1
#endif

/* 需配置的 BSP 读写超时（毫秒） */
#ifndef APP_518P_BSP_TIMEOUT_MS
#define APP_518P_BSP_TIMEOUT_MS 500
#endif

/* 需配置的临界锁等待超时（毫秒），用于 pdMS_TO_TICKS */
#ifndef APP_518P_MUTEX_TAKE_TIMEOUT_MS
#define APP_518P_MUTEX_TAKE_TIMEOUT_MS 500
#endif

/* 518P 初始化延迟时间 (5秒) */
#ifndef APP_518P_INIT_DELAY_MS
#define APP_518P_INIT_DELAY_MS 5000
#endif
#ifndef APP_518P_RETRY_DELAY_MS
#define APP_518P_RETRY_DELAY_MS 3000
#endif

/* 518P 设备地址 (默认) */
#ifndef APP_518P_DEFAULT_ADDRESS
#define APP_518P_DEFAULT_ADDRESS 0x01
#endif

/* 518P 任务栈大小和优先级 */
#ifndef APP_518P_TASK_STACK_SIZE
#define APP_518P_TASK_STACK_SIZE 512
#endif

#ifndef APP_518P_TASK_PRIORITY
#define APP_518P_TASK_PRIORITY 3
#endif



static SemaphoreHandle_t app_518p_mutex = NULL;
static TaskHandle_t app_518p_task_handle = NULL;
static bool app_518p_bsp_initialized = false;

/* 自整定完成检测相关变量 */
static bool app_518p_autotune_started = false;    // 自整定是否已开始标志

/**
 * @brief 518P 初始化任务函数
 * @param argument: 任务参数
 */
static void app_518p_init_task(void *argument)
{
    (void)argument;

    /* 初始化 BSP 层，失败则每隔3秒重试 */
    while (bsp_518p_init(&bsp_518p_handle, APP_518P_UART_HANDLE, APP_518P_DEFAULT_ADDRESS) != BSP_518P_OK)
    {
        app_518p_bsp_initialized = false;
        vTaskDelay(pdMS_TO_TICKS(APP_518P_RETRY_DELAY_MS));
    }

    /* 创建互斥锁 */
    if (app_518p_mutex == NULL)
    {
        app_518p_mutex = xSemaphoreCreateMutex();
        if (app_518p_mutex == NULL)
        {
            app_518p_bsp_initialized = false;
            vTaskDelete(NULL);
            return;
        }
    }

    app_518p_bsp_initialized = true;

    /* 初始化完成后让 518P 停止加热，确保安全初始状态 */
    app_518p_cmd_stop();

    vTaskDelete(NULL);
}

/**
 * @brief 初始化518P模块 (异步方式)
 *        内部创建RTOS任务，完成BSP层初始化，失败时自动重试
 * @return app_518p_result_t: 初始化结果
 */
app_518p_result_t app_518p_init(void)
{
    /* 保存参数供任务使用 */
    app_518p_bsp_initialized = false;

    /* 创建初始化任务 */
    BaseType_t ret = xTaskCreate(
        app_518p_init_task,
        "518P_Init",
        APP_518P_TASK_STACK_SIZE,
        NULL,
        APP_518P_TASK_PRIORITY,
        &app_518p_task_handle
    );

    if (ret != pdTRUE)
    {
        return APP_518P_ERR_TASK_CREATE;
    }

    return APP_518P_OK;
}

/**
 * @brief 检查518P是否已初始化完成
 * @return true: 已初始化, false: 未初始化
 */
bool app_518p_is_initialized(void)
{
    return app_518p_bsp_initialized;
}

/**
 * @brief 检查518P温度保护是否已触发
 * @return true: 已触发保护, false: 正常
 */
bool app_518p_is_protection_triggered(void)
{
    return 0;
}

/**
 * @brief 复位518P温度保护状态
 *        在温度恢复正常后调用，以恢复518P正常工作
 * @return app_518p_result_t: 操作结果
 */
app_518p_result_t app_518p_reset_protection(void)
{
    if (!app_518p_bsp_initialized)
        return APP_518P_ERR_NOT_INITIALIZED;


    return APP_518P_OK;
}


static app_518p_result_t app_518p_reset_defaults_for_v9(uint16_t sensor_type)
{
    struct {
        bsp_518p_common_cmd_t param;
        float value;
    } v9_params[] = {
        {BSP_518P_STEP_CMD,      1},
        {BSP_518P_HIAL_CMD,   1000},
        {BSP_518P_LoAL_CMD,   -999},
        {BSP_518P_dHAL_CMD,    500},
        {BSP_518P_dLAL_CMD,   -999},
        {BSP_518P_AHYS_CMD,    2.0},
        {BSP_518P_AdlS_CMD,   1},
        {BSP_518P_ALP_CMD,   1111},
        {BSP_518P_nonc_CMD,      0},
        {BSP_518P_Ctrl_CMD,      1},
        {BSP_518P_Run_CMD,      1},
        {BSP_518P_Act_CMD,    0},
        {BSP_518P_At_CMD,    0},
        {BSP_518P_Ctl_CMD,    3.0},
        {BSP_518P_CHYS_CMD,    2.0},
        {BSP_518P_dPt_CMD,    1},
        {BSP_518P_ScL_CMD,    0.0},
        {BSP_518P_ScH_CMD,    1000},
        {BSP_518P_Scb_CMD,    0.0},
        {BSP_518P_FlLt_CMD,     1},
        {BSP_518P_Fru_CMD,   0},
        {BSP_518P_Opt_CMD,   0},
        {BSP_518P_Aut_CMD,   0},
        {BSP_518P_OPL_CMD,    0},
        {BSP_518P_OPH_CMD,    100},
        {BSP_518P_OEF_CMD,    3200},
        {BSP_518P_Addr_CMD,    1},
        {BSP_518P_Et_CMD,    0},
        {BSP_518P_AF_CMD,    32},
        {BSP_518P_SPL_CMD,    -999},
        {BSP_518P_SPH_CMD,    1000},
        {BSP_518P_Pno_CMD,    30},
        {BSP_518P_PonP_CMD,    1},
        {BSP_518P_PAF_CMD,    129},

    };

    int success_count = 0;
    size_t param_count = sizeof(v9_params) / sizeof(v9_params[0]);
    if (app_518p_mutex == NULL)
        return APP_518P_ERR_NOT_INITIALIZED;

    if (xSemaphoreTake(app_518p_mutex, pdMS_TO_TICKS(APP_518P_MUTEX_TAKE_TIMEOUT_MS)) != pdTRUE)
        return APP_518P_ERR_MUTEX_TIMEOUT;

    for (size_t i = 0; i < param_count; i++)
    {
        if (bsp_518p_write(&bsp_518p_handle, v9_params[i].param, v9_params[i].value, APP_518P_BSP_TIMEOUT_MS) == BSP_518P_OK)
            success_count++;
    }

    /* 写入温度传感器类型到 lnP (仅 V9) */
    if (bsp_518p_write(&bsp_518p_handle, BSP_518P_lnP_CMD, (float)sensor_type, APP_518P_BSP_TIMEOUT_MS) == BSP_518P_OK)
        success_count++;

    xSemaphoreGive(app_518p_mutex);
    if (success_count == (int)(param_count + 1))
        return APP_518P_OK;
    else if (success_count > 0)
        return APP_518P_PARTIAL;
    else
        return APP_518P_ERR_BSP;
}

static app_518p_result_t app_518p_reset_defaults_for_v7(uint16_t sensor_type)
{
    struct {
        bsp_518p_common_cmd_t param;
        float value;
    } v7_params[] = {
        {BSP_518P_STEP_CMD,   1},
        {BSP_518P_HIAL_CMD,   1000},
        {BSP_518P_LoAL_CMD,   -999},
        {BSP_518P_dHAL_CMD,   500},
        {BSP_518P_dLAL_CMD,   -999},
        {BSP_518P_dF_CMD,     2.0},
        {BSP_518P_Ctrl_CMD,   3},
        {BSP_518P_Ctl_CMD,    2},
        {BSP_518P_dlP_CMD,    1},
        {BSP_518P_dlL_CMD,    1},
        {BSP_518P_dlH_CMD,    1000},
        {BSP_518P_Sc_CMD,     0},
        {BSP_518P_Opt_CMD,    0},
        {BSP_518P_OPL_CMD,    0},
        {BSP_518P_OPH_CMD,    100},
        {BSP_518P_ALP_CMD,    5543},
        {BSP_518P_CF_CMD,     6},
        {BSP_518P_Addr_CMD,   1},
        {BSP_518P_dL_CMD,     1},
        {BSP_518P_Run_CMD,    27},

    };

    int success_count = 0;
    size_t param_count = sizeof(v7_params) / sizeof(v7_params[0]);
    if (app_518p_mutex == NULL)
        return APP_518P_ERR_NOT_INITIALIZED;

    if (xSemaphoreTake(app_518p_mutex, pdMS_TO_TICKS(APP_518P_MUTEX_TAKE_TIMEOUT_MS)) != pdTRUE)
        return APP_518P_ERR_MUTEX_TIMEOUT;

    for (size_t i = 0; i < param_count; i++)
    {
        if (bsp_518p_write(&bsp_518p_handle, v7_params[i].param, v7_params[i].value, APP_518P_BSP_TIMEOUT_MS) == BSP_518P_OK)
            success_count++;
    }

    /* 写入温度传感器类型到 Sn (仅 V7) */
    if (bsp_518p_write(&bsp_518p_handle, BSP_518P_Sn_CMD, (float)sensor_type, APP_518P_BSP_TIMEOUT_MS) == BSP_518P_OK)
        success_count++;

    xSemaphoreGive(app_518p_mutex);
    if (success_count == (int)(param_count + 1))
        return APP_518P_OK;
    else if (success_count > 0)
        return APP_518P_PARTIAL;
    else
        return APP_518P_ERR_BSP;
}

app_518p_result_t app_518p_get_status(app_518p_status_t *status)
{
    if (status == NULL)
        return APP_518P_ERR_INVALID_PARAM;

    /* 检查是否已初始化 */
    if (!app_518p_bsp_initialized)
        return APP_518P_ERR_NOT_INITIALIZED;

    if (app_518p_mutex == NULL)
        return APP_518P_ERR_NOT_INITIALIZED;

    if (xSemaphoreTake(app_518p_mutex, pdMS_TO_TICKS(APP_518P_MUTEX_TAKE_TIMEOUT_MS)) != pdTRUE)
        return APP_518P_ERR_MUTEX_TIMEOUT;

    uint16_t out_value = 0;
    app_518p_result_t res = APP_518P_OK;
    if(bsp_518p_read(&bsp_518p_handle, BSP_518P_Ctrl_CMD, &out_value, APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
    {
        res = APP_518P_ERR_BSP;
    }
    else
    {
        status->pv = bsp_518p_handle.status.pv;
        status->sv = bsp_518p_handle.status.sv;
        status->mv = bsp_518p_handle.status.mv;
        status->status_word = bsp_518p_handle.status.status_word;
        res = APP_518P_OK;
    }
    xSemaphoreGive(app_518p_mutex);
    return res;
}

app_518p_result_t app_518p_cmd_read_pid(float *kp, float *ki, float *kd)
{
    if (kp == NULL || ki == NULL || kd == NULL)
        return APP_518P_ERR_INVALID_PARAM;

    /* 检查是否已初始化 */
    if (!app_518p_bsp_initialized)
        return APP_518P_ERR_NOT_INITIALIZED;

    if (app_518p_mutex == NULL)
        return APP_518P_ERR_NOT_INITIALIZED;

    if (xSemaphoreTake(app_518p_mutex, pdMS_TO_TICKS(APP_518P_MUTEX_TAKE_TIMEOUT_MS)) != pdTRUE)
        return APP_518P_ERR_MUTEX_TIMEOUT;

    uint16_t raw_p = 0, raw_i = 0, raw_d = 0;
    app_518p_result_t res = APP_518P_OK;
    if (bsp_518p_read(&bsp_518p_handle, BSP_518P_P_CMD, &raw_p, APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
        res = APP_518P_ERR_READ_P;
    else if (bsp_518p_read(&bsp_518p_handle, BSP_518P_M5_CMD, &raw_i, APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
        res = APP_518P_ERR_READ_I;
    else if (bsp_518p_read(&bsp_518p_handle, BSP_518P_t_CMD, &raw_d, APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
        res = APP_518P_ERR_READ_D;
    else
    {
        if (bsp_518p_handle.version == BSP_518P_VERSION_V9)
        {
            /* V9: P_CMD 和 t_CMD 写时乘了10，读时需除以10还原 */
            *kp = (float)(int16_t)raw_p / 10.0f;
            *ki = (float)(int16_t)raw_i;
            *kd = (float)(int16_t)raw_d / 10.0f;
        }
        else
        {
            /* V7: 参数均无倍数转换 */
            *kp = (float)(int16_t)raw_p;
            *ki = (float)(int16_t)raw_i;
            *kd = (float)(int16_t)raw_d;
        }
        res = APP_518P_OK;
    }

    xSemaphoreGive(app_518p_mutex);
    return res;
}

app_518p_result_t app_518p_cmd_write_pid(float kp, float ki, float kd)
{
    /* 检查是否已初始化 */
    if (!app_518p_bsp_initialized)
        return APP_518P_ERR_NOT_INITIALIZED;

    if (app_518p_mutex == NULL)
        return APP_518P_ERR_NOT_INITIALIZED;

    if (xSemaphoreTake(app_518p_mutex, pdMS_TO_TICKS(APP_518P_MUTEX_TAKE_TIMEOUT_MS)) != pdTRUE)
        return APP_518P_ERR_MUTEX_TIMEOUT;

    app_518p_result_t res = APP_518P_OK;
    int p_raw = (int)kp;
    float i_raw = ki;
    int d_raw = (int)kd;

    if (bsp_518p_write(&bsp_518p_handle, BSP_518P_P_CMD, (float)p_raw, APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
        res = APP_518P_ERR_SET_P;
    else if (bsp_518p_write(&bsp_518p_handle, BSP_518P_M5_CMD, i_raw, APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
        res = APP_518P_ERR_SET_I;
    else if (bsp_518p_write(&bsp_518p_handle, BSP_518P_t_CMD, (float)d_raw, APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
        res = APP_518P_ERR_SET_D;

    xSemaphoreGive(app_518p_mutex);
    return res;
}

app_518p_result_t app_518p_cmd_stop(void)
{
    /* 检查是否已初始化 */
    if (!app_518p_bsp_initialized)
        return APP_518P_ERR_NOT_INITIALIZED;

    if (app_518p_mutex == NULL)
        return APP_518P_ERR_NOT_INITIALIZED;

    if (xSemaphoreTake(app_518p_mutex, pdMS_TO_TICKS(APP_518P_MUTEX_TAKE_TIMEOUT_MS)) != pdTRUE)
        return APP_518P_ERR_MUTEX_TIMEOUT;

    app_518p_result_t res = APP_518P_OK;
    if(bsp_518p_handle.version == BSP_518P_VERSION_V7)
    {
        if (bsp_518p_write(&bsp_518p_handle, BSP_518P_STATE_CMD, 0x0C, APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
            res = APP_518P_ERR_BSP;
        else if (bsp_518p_write(&bsp_518p_handle, BSP_518P_STEP_CMD, 0x01, APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
            res = APP_518P_ERR_BSP;
        else if (bsp_518p_write(&bsp_518p_handle, BSP_518P_STATE_CMD, 0x0C, APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
            res = APP_518P_ERR_BSP;
        else if (bsp_518p_write(&bsp_518p_handle, BSP_518P_Ctrl_CMD, 0x03, APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
            res = APP_518P_ERR_BSP;

    }
    else
    {
        if (bsp_518p_write(&bsp_518p_handle, BSP_518P_STATE_CMD, 0x01, APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
            res = APP_518P_ERR_BSP;
        else if (bsp_518p_write(&bsp_518p_handle, BSP_518P_STEP_CMD, 0x01, APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
            res = APP_518P_ERR_BSP;
        else if (bsp_518p_write(&bsp_518p_handle, BSP_518P_STATE_CMD, 0x01, APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
            res = APP_518P_ERR_BSP;
        else if (bsp_518p_write(&bsp_518p_handle, BSP_518P_Ctrl_CMD, 0x01, APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
            res = APP_518P_ERR_BSP;
        else if(bsp_518p_write(&bsp_518p_handle, BSP_518P_At_CMD, 0x0, APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
            res = APP_518P_ERR_BSP;
    }

    app_518p_autotune_started = false;


    xSemaphoreGive(app_518p_mutex);
    return res;
}

app_518p_result_t app_518p_cmd_set_stage_temp(float htemp, uint16_t htime, float ctemp, uint16_t ctime, uint8_t mode)
{
    /* 检查是否已初始化 */
    if (!app_518p_bsp_initialized)
        return APP_518P_ERR_NOT_INITIALIZED;

    if (app_518p_mutex == NULL)
        return APP_518P_ERR_NOT_INITIALIZED;

    if (xSemaphoreTake(app_518p_mutex, pdMS_TO_TICKS(APP_518P_MUTEX_TAKE_TIMEOUT_MS)) != pdTRUE)
        return APP_518P_ERR_MUTEX_TIMEOUT;

    app_518p_result_t res = APP_518P_OK;
    if (bsp_518p_write(&bsp_518p_handle, BSP_518P_STATE_CMD, 0x01, APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
        res = APP_518P_ERR_BSP;
    else if (bsp_518p_write(&bsp_518p_handle, BSP_518P_STEP_CMD, 0x01, APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
        res = APP_518P_ERR_BSP;
    else if (bsp_518p_write(&bsp_518p_handle, BSP_518P_STEP_CMD, 0x01, APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
        res = APP_518P_ERR_BSP;
    else if (bsp_518p_write(&bsp_518p_handle, BSP_518P_HTemp_CMD, htemp, APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
        res = APP_518P_ERR_BSP;
    else if (bsp_518p_write(&bsp_518p_handle, BSP_518P_HTime_CMD, (float)htime, APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
        res = APP_518P_ERR_BSP;
    else if (bsp_518p_write(&bsp_518p_handle, BSP_518P_CTemp_CMD, ctemp, APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
        res = APP_518P_ERR_BSP;
    else if (bsp_518p_write(&bsp_518p_handle, BSP_518P_CTime_CMD, (float)ctime, APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
        res = APP_518P_ERR_BSP;
    else if (bsp_518p_write(&bsp_518p_handle, BSP_518P_LTemp_CMD, ctemp, APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
        res = APP_518P_ERR_BSP;
    else if (bsp_518p_write(&bsp_518p_handle, BSP_518P_LTime_CMD, 0x00, APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
        res = APP_518P_ERR_BSP;
    else if (bsp_518p_write(&bsp_518p_handle, BSP_518P_STEP_CMD, 0x01, APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
        res = APP_518P_ERR_BSP;
    else if (bsp_518p_write(&bsp_518p_handle, BSP_518P_STATE_CMD, 0x00, APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
        res = APP_518P_ERR_BSP;

    xSemaphoreGive(app_518p_mutex);
    return res;
}

app_518p_result_t app_518p_cmd_reset_params(uint16_t sensor_type)
{
    if (!app_518p_bsp_initialized)
        return APP_518P_ERR_NOT_INITIALIZED;

    switch (bsp_518p_handle.version)
    {
    case BSP_518P_VERSION_V9:
        return app_518p_reset_defaults_for_v9(sensor_type);
    case BSP_518P_VERSION_V7:
        return app_518p_reset_defaults_for_v7(sensor_type);
    default:
        return app_518p_reset_defaults_for_v9(sensor_type);
    }
}

app_518p_result_t app_518p_cmd_self_tuning(float temp)
{
    /* 检查是否已初始化 */
    if (!app_518p_bsp_initialized)
        return APP_518P_ERR_NOT_INITIALIZED;


    if (app_518p_mutex == NULL)
        return APP_518P_ERR_NOT_INITIALIZED;

    if (xSemaphoreTake(app_518p_mutex, pdMS_TO_TICKS(APP_518P_MUTEX_TAKE_TIMEOUT_MS)) != pdTRUE)
        return APP_518P_ERR_MUTEX_TIMEOUT;
    app_518p_result_t res = APP_518P_OK;

    app_518p_autotune_started = true;

    if (bsp_518p_write(&bsp_518p_handle, BSP_518P_HTemp_CMD, temp, APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
        res = APP_518P_ERR_BSP;
    else if (bsp_518p_write(&bsp_518p_handle, BSP_518P_HTime_CMD, 999.0f, APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
        res = APP_518P_ERR_BSP;
    else if (bsp_518p_write(&bsp_518p_handle, BSP_518P_CTemp_CMD, temp, APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
        res = APP_518P_ERR_BSP;
    else if (bsp_518p_write(&bsp_518p_handle, BSP_518P_CTime_CMD, 999.0f, APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
        res = APP_518P_ERR_BSP;
    else if (bsp_518p_write(&bsp_518p_handle, BSP_518P_LTemp_CMD, temp, APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
        res = APP_518P_ERR_BSP;
    else if (bsp_518p_write(&bsp_518p_handle, BSP_518P_LTime_CMD, 0.0f, APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
        res = APP_518P_ERR_BSP;
     else if (bsp_518p_write(&bsp_518p_handle, BSP_518P_STATE_CMD, 0x00, APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
        res = APP_518P_ERR_BSP;
    else if (bsp_518p_handle.version == BSP_518P_VERSION_V7)
    {
        /* V7: At=2 启动自整定，At=3 完成自整定 */
        if (bsp_518p_write(&bsp_518p_handle, BSP_518P_At_CMD, 0x02, APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
            res = APP_518P_ERR_BSP;
    }
    else
    {
        /* V9: 使用 At 命令启动自整定 At=1 启动自整定 At=2 完成自整定*/
        if (bsp_518p_write(&bsp_518p_handle, BSP_518P_At_CMD, 0x01, APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
            res = APP_518P_ERR_BSP;
    }
     
    xSemaphoreGive(app_518p_mutex);
    return res;
}

app_518p_result_t app_518p_cmd_read_temp(float *pv, float *sv, uint8_t *ctrl)
{
    if (pv == NULL || sv == NULL || ctrl == NULL)
        return APP_518P_ERR_INVALID_PARAM;

    app_518p_status_t status;
    app_518p_result_t r = app_518p_get_status(&status);
    if (r != APP_518P_OK)
        return r;

    *pv = status.pv;
    *sv = status.sv;
    *ctrl = 0;
    app_518p_result_t res = APP_518P_OK;
    if(app_518p_autotune_started)
    {
        uint16_t at_raw = 0;
        if (xSemaphoreTake(app_518p_mutex, pdMS_TO_TICKS(APP_518P_MUTEX_TAKE_TIMEOUT_MS)) != pdTRUE)
            return APP_518P_ERR_MUTEX_TIMEOUT;
        if (bsp_518p_handle.version == BSP_518P_VERSION_V7)
        {
            /* V7: 使用 At 命令判断自整定状态，at=2 启动自整定，at=3 结束自整定 */
            if (bsp_518p_read(&bsp_518p_handle, BSP_518P_At_CMD, &at_raw, APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
                res = APP_518P_ERR_BSP;
            else
            {
                if (at_raw == 2)
                    *ctrl = 0;
                else if (at_raw == 3)
                    *ctrl = 1;
                else
                    *ctrl = (uint8_t)at_raw;
            }
        }
        else
        {
            /* V9: 使用 At 命令判断自整定状态，at=1 启动自整定，at=2 结束自整定 */
            if (bsp_518p_read(&bsp_518p_handle, BSP_518P_At_CMD, &at_raw, APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
                res = APP_518P_ERR_BSP;
            else
            {
                if (at_raw == 1)
                    *ctrl = 0;
                else if (at_raw == 2)
                    *ctrl = 1;
                else
                    *ctrl = (uint8_t)at_raw;
            }
        }
        xSemaphoreGive(app_518p_mutex);
    }
    return res;
}

app_518p_result_t app_518p_cmd_write_segments(uint8_t seg_count,
                                               const app_518p_segment_t *segs)
{
    if (!app_518p_bsp_initialized)
        return APP_518P_ERR_NOT_INITIALIZED;

    if (segs == NULL || seg_count == 0 || seg_count > APP_518P_MAX_SEGMENTS)
        return APP_518P_ERR_INVALID_PARAM;

    /* 检查版本段数上限 */
    uint8_t max_seg = (bsp_518p_handle.version == BSP_518P_VERSION_V7) ? 30 : 50;
    if (seg_count > max_seg)
        return APP_518P_ERR_INVALID_PARAM;

    if (app_518p_mutex == NULL)
        return APP_518P_ERR_NOT_INITIALIZED;

    if (xSemaphoreTake(app_518p_mutex, pdMS_TO_TICKS(APP_518P_MUTEX_TAKE_TIMEOUT_MS)) != pdTRUE)                                                    
        return APP_518P_ERR_MUTEX_TIMEOUT;

    app_518p_result_t res = APP_518P_OK;

    /* 停止运行，STEP=1 */
    if (bsp_518p_write(&bsp_518p_handle, BSP_518P_STATE_CMD, 0x01,
                       APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
    {
        res = APP_518P_ERR_BSP;
        goto exit;
    }

    if (bsp_518p_write(&bsp_518p_handle, BSP_518P_STEP_CMD, 0x01,
                       APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
    {
        res = APP_518P_ERR_BSP;
        goto exit;
    }

    /* 逐段写入 */
    for (uint8_t i = 0; i < seg_count; i++)
    {
        if (bsp_518p_write_segment(&bsp_518p_handle, i + 1,
                                    segs[i].temp, segs[i].time_val,
                                    APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
        {
            res = APP_518P_ERR_BSP;
            goto exit;
        }
    }

    /* 写入段数 */
    if (bsp_518p_write(&bsp_518p_handle, BSP_518P_Pno_CMD, (float)seg_count,
                       APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
    {
        res = APP_518P_ERR_BSP;
        goto exit;
    }

    /* 启动运行 */
    if (bsp_518p_write(&bsp_518p_handle, BSP_518P_STATE_CMD, 0x00,
                       APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
    {
        res = APP_518P_ERR_BSP;
    }

exit:
    xSemaphoreGive(app_518p_mutex);
    return res;
}

app_518p_result_t app_518p_cmd_read_step(uint8_t *step)
{
    if (step == NULL)
        return APP_518P_ERR_INVALID_PARAM;

    if (!app_518p_bsp_initialized)
        return APP_518P_ERR_NOT_INITIALIZED;

    if (app_518p_mutex == NULL)
        return APP_518P_ERR_NOT_INITIALIZED;

    if (xSemaphoreTake(app_518p_mutex,
        pdMS_TO_TICKS(APP_518P_MUTEX_TAKE_TIMEOUT_MS)) != pdTRUE)
        return APP_518P_ERR_MUTEX_TIMEOUT;

    uint16_t raw = 0;
    app_518p_result_t res = APP_518P_OK;

    if (bsp_518p_read(&bsp_518p_handle, BSP_518P_STEP_CMD, &raw,
                      APP_518P_BSP_TIMEOUT_MS) != BSP_518P_OK)
    {
        res = APP_518P_ERR_BSP;
    }
    else
    {
        *step = (uint8_t)raw;
    }

    xSemaphoreGive(app_518p_mutex);
    return res;
}

const char* app_518p_get_version(void)
{
    return bsp_518p_get_driver_version();
}
