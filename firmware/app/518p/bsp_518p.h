#ifndef BSP_518P_H
#define BSP_518P_H

#include "bsp_518p_port.h"
#include "518p_types.h"

// 驱动版本号（与设备V7/V9版本独立）
#define BSP_518P_DRIVER_VERSION "1.1.0"
#define BSP_518P_DRIVER_VERSION_MAJOR  1
#define BSP_518P_DRIVER_VERSION_MINOR  1
#define BSP_518P_DRIVER_VERSION_PATCH  0

// 错误码定义
typedef enum
{
    BSP_518P_OK = 0,
    BSP_518P_ERROR,
    BSP_518P_TIMEOUT,
    BSP_518P_INVALID_PARAM,
    BSP_518P_UNSUPPORTED_PARAM,   /* 新增：参数合法但当前版本不支持 */
    BSP_518P_CHECKSUM_ERROR
} bsp_518p_result_t;

// 操作模式
typedef enum
{
    BSP_518P_READ = 0x52,
    BSP_518P_WRITE = 0x43,
} bsp_518p_mode_t;

typedef enum
{
    BSP_518P_VERSION_UNKNOWN = 0,
    BSP_518P_VERSION_V7,
    BSP_518P_VERSION_V9,
} bsp_518p_version_t;


// 通用参数枚举类型，用于Send518PCMD和Com518P函数
typedef enum
{
    BSP_518P_STEP_CMD = 0,
    BSP_518P_HIAL_CMD,
    BSP_518P_LoAL_CMD,
    BSP_518P_dHAL_CMD,
    BSP_518P_dLAL_CMD,
    BSP_518P_Loc_CMD,
    BSP_518P_dF_CMD, 
    BSP_518P_Ctrl_CMD,
    BSP_518P_Ctl_CMD,
    BSP_518P_Sn_CMD,  
    BSP_518P_dlP_CMD, 
    BSP_518P_dlL_CMD, 
    BSP_518P_dlH_CMD, 
    BSP_518P_Sc_CMD,  
    BSP_518P_Opt_CMD, 
    BSP_518P_OPL_CMD,
    BSP_518P_OPH_CMD,
    BSP_518P_ALP_CMD, 
    BSP_518P_CF_CMD,
    BSP_518P_Addr_CMD,
    BSP_518P_dL_CMD,
    BSP_518P_Run_CMD, 
    BSP_518P_At_CMD,
    BSP_518P_P_CMD,
    BSP_518P_M5_CMD, 
    BSP_518P_t_CMD,  
    BSP_518P_IDN_CMD,
    BSP_518P_STATE_CMD,
    // V9 特有命令
    BSP_518P_HdAL_CMD, 
    BSP_518P_LdAL_CMD, 
    BSP_518P_AHYS_CMD, 
    BSP_518P_AdlS_CMD,
    BSP_518P_nonc_CMD, 
    BSP_518P_Srun_CMD, 
    BSP_518P_Act_CMD,  
    BSP_518P_CHYS_CMD, 
    BSP_518P_lnP_CMD,  
    BSP_518P_dPt_CMD,  
    BSP_518P_ScL_CMD,  
    BSP_518P_ScH_CMD,  
    BSP_518P_Scb_CMD,  
    BSP_518P_FlLt_CMD, 
    BSP_518P_Fru_CMD,  
    BSP_518P_Aut_CMD,  
    BSP_518P_OEF_CMD,  
    BSP_518P_Et_CMD,   
    BSP_518P_AF_CMD,   
    BSP_518P_SPL_CMD,  
    BSP_518P_SPH_CMD,  
    BSP_518P_Pno_CMD,  
    BSP_518P_PonP_CMD, 
    BSP_518P_PAF_CMD,  
    BSP_518P_I_CMD,    
    BSP_518P_D_CMD,    

    // 段参数：C01~C50（V7支持30段，V9支持50段，超出返回不支持）
    BSP_518P_C01_TEMP_CMD,
    BSP_518P_C01_TIME_CMD,
    BSP_518P_C02_TEMP_CMD,
    BSP_518P_C02_TIME_CMD,
    BSP_518P_C03_TEMP_CMD,
    BSP_518P_C03_TIME_CMD,
    BSP_518P_C04_TEMP_CMD,
    BSP_518P_C04_TIME_CMD,
    BSP_518P_C05_TEMP_CMD,
    BSP_518P_C05_TIME_CMD,
    BSP_518P_C06_TEMP_CMD,
    BSP_518P_C06_TIME_CMD,
    BSP_518P_C07_TEMP_CMD,
    BSP_518P_C07_TIME_CMD,
    BSP_518P_C08_TEMP_CMD,
    BSP_518P_C08_TIME_CMD,
    BSP_518P_C09_TEMP_CMD,
    BSP_518P_C09_TIME_CMD,
    BSP_518P_C10_TEMP_CMD,
    BSP_518P_C10_TIME_CMD,
    BSP_518P_C11_TEMP_CMD,
    BSP_518P_C11_TIME_CMD,
    BSP_518P_C12_TEMP_CMD,
    BSP_518P_C12_TIME_CMD,
    BSP_518P_C13_TEMP_CMD,
    BSP_518P_C13_TIME_CMD,
    BSP_518P_C14_TEMP_CMD,
    BSP_518P_C14_TIME_CMD,
    BSP_518P_C15_TEMP_CMD,
    BSP_518P_C15_TIME_CMD,
    BSP_518P_C16_TEMP_CMD,
    BSP_518P_C16_TIME_CMD,
    BSP_518P_C17_TEMP_CMD,
    BSP_518P_C17_TIME_CMD,
    BSP_518P_C18_TEMP_CMD,
    BSP_518P_C18_TIME_CMD,
    BSP_518P_C19_TEMP_CMD,
    BSP_518P_C19_TIME_CMD,
    BSP_518P_C20_TEMP_CMD,
    BSP_518P_C20_TIME_CMD,
    BSP_518P_C21_TEMP_CMD,
    BSP_518P_C21_TIME_CMD,
    BSP_518P_C22_TEMP_CMD,
    BSP_518P_C22_TIME_CMD,
    BSP_518P_C23_TEMP_CMD,
    BSP_518P_C23_TIME_CMD,
    BSP_518P_C24_TEMP_CMD,
    BSP_518P_C24_TIME_CMD,
    BSP_518P_C25_TEMP_CMD,
    BSP_518P_C25_TIME_CMD,
    BSP_518P_C26_TEMP_CMD,
    BSP_518P_C26_TIME_CMD,
    BSP_518P_C27_TEMP_CMD,
    BSP_518P_C27_TIME_CMD,
    BSP_518P_C28_TEMP_CMD,
    BSP_518P_C28_TIME_CMD,
    BSP_518P_C29_TEMP_CMD,
    BSP_518P_C29_TIME_CMD,
    BSP_518P_C30_TEMP_CMD,
    BSP_518P_C30_TIME_CMD,
    BSP_518P_C31_TEMP_CMD,
    BSP_518P_C31_TIME_CMD,
    BSP_518P_C32_TEMP_CMD,
    BSP_518P_C32_TIME_CMD,
    BSP_518P_C33_TEMP_CMD,
    BSP_518P_C33_TIME_CMD,
    BSP_518P_C34_TEMP_CMD,
    BSP_518P_C34_TIME_CMD,
    BSP_518P_C35_TEMP_CMD,
    BSP_518P_C35_TIME_CMD,
    BSP_518P_C36_TEMP_CMD,
    BSP_518P_C36_TIME_CMD,
    BSP_518P_C37_TEMP_CMD,
    BSP_518P_C37_TIME_CMD,
    BSP_518P_C38_TEMP_CMD,
    BSP_518P_C38_TIME_CMD,
    BSP_518P_C39_TEMP_CMD,
    BSP_518P_C39_TIME_CMD,
    BSP_518P_C40_TEMP_CMD,
    BSP_518P_C40_TIME_CMD,
    BSP_518P_C41_TEMP_CMD,
    BSP_518P_C41_TIME_CMD,
    BSP_518P_C42_TEMP_CMD,
    BSP_518P_C42_TIME_CMD,
    BSP_518P_C43_TEMP_CMD,
    BSP_518P_C43_TIME_CMD,
    BSP_518P_C44_TEMP_CMD,
    BSP_518P_C44_TIME_CMD,
    BSP_518P_C45_TEMP_CMD,
    BSP_518P_C45_TIME_CMD,
    BSP_518P_C46_TEMP_CMD,
    BSP_518P_C46_TIME_CMD,
    BSP_518P_C47_TEMP_CMD,
    BSP_518P_C47_TIME_CMD,
    BSP_518P_C48_TEMP_CMD,
    BSP_518P_C48_TIME_CMD,
    BSP_518P_C49_TEMP_CMD,
    BSP_518P_C49_TIME_CMD,
    BSP_518P_C50_TEMP_CMD,
    BSP_518P_C50_TIME_CMD,
} bsp_518p_common_cmd_t;



// 518P设备句柄结构体
typedef struct
{
    UART_HandleTypeDef *huart; // UART句柄 
    app_518p_status_t status;  // 设备状态（PV/SV/MV/状态字） 
    bsp_518p_version_t version; // 设备版本 
    uint16_t param_value;      // 参数值
    uint8_t address;           // 设备地址
    uint8_t rx_buffer[10];     // 接收缓冲区
    uint8_t res;               // 单字节临时接收缓冲区
    volatile uint8_t rx_count;         // 接收计数
    volatile uint32_t last_rx_tick;    // 最后一次接收字节的tick（用于字符超时检测）
} bsp_518p_handle_t;


// 函数声明
bsp_518p_result_t bsp_518p_init(bsp_518p_handle_t *handle, UART_HandleTypeDef *huart, uint8_t address);

void bsp_518p_uart_rx_callback(UART_HandleTypeDef *huart);

// 读取参数（阻塞，timeout 指定最大等待毫秒），返回原始 uint16 值在 out_value 中
bsp_518p_result_t bsp_518p_read(bsp_518p_handle_t *handle, bsp_518p_common_cmd_t cmd, uint16_t *out_value, uint32_t timeout_ms);

// 写入参数（阻塞，返回成功/失败）
bsp_518p_result_t bsp_518p_write(bsp_518p_handle_t *handle, bsp_518p_common_cmd_t cmd, float value, uint32_t timeout_ms);

bsp_518p_version_t bsp_518p_get_version(bsp_518p_handle_t *handle);

// 获取驱动版本号字符串（如 "1.0.0"）
const char* bsp_518p_get_driver_version(void);

extern bsp_518p_handle_t bsp_518p_handle;

bsp_518p_result_t bsp_518p_write_segment(bsp_518p_handle_t *handle,
                                          uint8_t seg_idx,
                                          float temp,
                                          int16_t time_val,
                                          uint32_t timeout_ms);

/* ================================================================
 * 向后兼容宏：旧版本的三段命名映射到 C01/C02/C03
 * ================================================================ */
#define BSP_518P_HTemp_CMD  BSP_518P_C01_TEMP_CMD
#define BSP_518P_HTime_CMD  BSP_518P_C01_TIME_CMD
#define BSP_518P_CTemp_CMD  BSP_518P_C02_TEMP_CMD
#define BSP_518P_CTime_CMD  BSP_518P_C02_TIME_CMD
#define BSP_518P_LTemp_CMD  BSP_518P_C03_TEMP_CMD
#define BSP_518P_LTime_CMD  BSP_518P_C03_TIME_CMD

#endif
