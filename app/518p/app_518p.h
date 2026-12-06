#ifndef APP_518P_H
#define APP_518P_H

#include <stdint.h>
#include <stdbool.h>
#include "main.h"
#include "bsp_518p.h"
#include "518p_types.h"
typedef enum {
    APP_518P_OK = 0,
    APP_518P_PARTIAL = 1,
    APP_518P_ERR_INVALID_PARAM = -1,
    APP_518P_ERR_BSP = -2,
    APP_518P_ERR_NOT_INITIALIZED = -3,
    APP_518P_ERR_MUTEX_TIMEOUT = -4,
    APP_518P_ERR_BSP_TIMEOUT = -5,
    APP_518P_ERR_MUTEX_CREATE = -6,
    APP_518P_ERR_TASK_CREATE = -7,
    APP_518P_ERR_PROTECTION_TRIGGERED = -8,
    APP_518P_ERR_SET_P = -10,
    APP_518P_ERR_SET_I = -11,
    APP_518P_ERR_SET_D = -12,
    APP_518P_ERR_READ_P = -20,
    APP_518P_ERR_READ_I = -21,
    APP_518P_ERR_READ_D = -22,
    APP_518P_ERR_UNKNOWN = -100
} app_518p_result_t;

/* 单个程序段定义 */
typedef struct {
    float    temp;      /* 温度设定值 */
    int16_t  time_val;  /* 时间值（分钟），负数表示段结束等特殊含义 */
} app_518p_segment_t;

/* 最大段数 */
#define APP_518P_MAX_SEGMENTS  50

app_518p_result_t app_518p_init(void);
bool app_518p_is_initialized(void);
bool app_518p_is_protection_triggered(void);
app_518p_result_t app_518p_reset_protection(void);


const char* app_518p_get_version(void);
app_518p_result_t app_518p_get_status(app_518p_status_t *status);
app_518p_result_t app_518p_cmd_read_pid(float *kp, float *ki, float *kd);
app_518p_result_t app_518p_cmd_write_pid(float kp, float ki, float kd);
app_518p_result_t app_518p_cmd_stop(void);
app_518p_result_t app_518p_cmd_set_stage_temp(float htemp, uint16_t htime, float ctemp, uint16_t ctime, uint8_t mode);
app_518p_result_t app_518p_cmd_reset_params(uint16_t sensor_type); 
app_518p_result_t app_518p_cmd_self_tuning(float temp);
app_518p_result_t app_518p_cmd_read_temp(float *pv, float *sv, uint8_t *ctrl);
app_518p_result_t app_518p_cmd_write_segments(uint8_t seg_count,
                                               const app_518p_segment_t *segs);
app_518p_result_t app_518p_cmd_read_step(uint8_t *step);

#endif


