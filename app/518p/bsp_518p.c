#include "bsp_518p.h"
#include <string.h>
bsp_518p_handle_t bsp_518p_handle;

/* ================================================================
 * 参数映射表：通用参数代号 → 版本寄存器地址 + ×10 策略
 * 新增参数只需在此表中加一行
 * ================================================================ */
typedef enum {
    MUL10_NEVER   = 0,  /* 整数/枚举，不乘10 */
    MUL10_ALWAYS  = 1,  /* V7和V9都需要×10 */
    MUL10_V9_ONLY = 2,  /* 仅V9需要×10 */
} mul10_policy_t;

typedef struct {
    bsp_518p_common_cmd_t common_cmd;   /* 通用参数代号 */
    uint8_t               v7_addr;      /* V7寄存器地址，0xFF=不支持 */
    uint8_t               v9_addr;      /* V9寄存器地址，0xFF=不支持 */
    mul10_policy_t        mul10;        /* ×10策略 */
} bsp_518p_param_map_entry_t;

/* 映射表：按 bsp_518p_common_cmd_t 枚举顺序排列 */
static const bsp_518p_param_map_entry_t param_map[] = {
    /* common_cmd            V7     V9     mul10        备注 */
    {BSP_518P_STEP_CMD,   0x00, 0x2E, MUL10_NEVER},
    {BSP_518P_HIAL_CMD,   0x01, 0x01, MUL10_ALWAYS},
    {BSP_518P_LoAL_CMD,   0x02, 0x02, MUL10_ALWAYS},
    {BSP_518P_dHAL_CMD,   0x03, 0x03, MUL10_ALWAYS},
    {BSP_518P_dLAL_CMD,   0x04, 0x04, MUL10_ALWAYS},
    {BSP_518P_Loc_CMD,    0x19, 0xFF, MUL10_NEVER},     /* V9不支持Loc */
    {BSP_518P_dF_CMD,     0x05, 0x05, MUL10_ALWAYS},     /* 修正: 始终×10 */
    {BSP_518P_Ctrl_CMD,   0x06, 0x06, MUL10_NEVER},
    {BSP_518P_Ctl_CMD,    0x0A, 0x0A, MUL10_ALWAYS},
    {BSP_518P_Sn_CMD,     0x0B, 0x0B, MUL10_NEVER},
    {BSP_518P_dlP_CMD,    0x0C, 0x0C, MUL10_NEVER},
    {BSP_518P_dlL_CMD,    0x0D, 0x0D, MUL10_ALWAYS},
    {BSP_518P_dlH_CMD,    0x0E, 0x0E, MUL10_ALWAYS},
    {BSP_518P_Sc_CMD,     0x10, 0x10, MUL10_V9_ONLY},   /* 修正: V7=整数, V9=×10 */
    {BSP_518P_Opt_CMD,    0x11, 0x11, MUL10_NEVER},
    {BSP_518P_OPL_CMD,    0x12, 0x12, MUL10_NEVER},
    {BSP_518P_OPH_CMD,    0x13, 0x13, MUL10_NEVER},
    {BSP_518P_ALP_CMD,    0x0F, 0x0F, MUL10_NEVER},
    {BSP_518P_CF_CMD,     0x14, 0x14, MUL10_NEVER},
    {BSP_518P_Addr_CMD,   0x16, 0x16, MUL10_NEVER},
    {BSP_518P_dL_CMD,     0x17, 0x17, MUL10_NEVER},
    {BSP_518P_Run_CMD,    0x18, 0x15, MUL10_NEVER},
    {BSP_518P_At_CMD,     0x06, 0x1D, MUL10_NEVER},     /* 修正: V7=Ctrl(0x06) */
    {BSP_518P_P_CMD,      0x08, 0x07, MUL10_V9_ONLY},
    {BSP_518P_M5_CMD,     0x07, 0x08, MUL10_NEVER},
    {BSP_518P_t_CMD,      0x09, 0x09, MUL10_V9_ONLY},
    {BSP_518P_IDN_CMD,    0x15, 0x15, MUL10_NEVER},
    {BSP_518P_STATE_CMD,  0x15, 0x1B, MUL10_NEVER},
    {BSP_518P_HdAL_CMD,   0xFF, 0x03, MUL10_ALWAYS},     /* V9独有 */
    {BSP_518P_LdAL_CMD,   0xFF, 0x04, MUL10_ALWAYS},     /* V9独有 */
    {BSP_518P_AHYS_CMD,   0xFF, 0x05, MUL10_ALWAYS},     /* V9独有 */
    {BSP_518P_AdlS_CMD,   0xFF, 0x23, MUL10_NEVER},     /* V9独有 */
    {BSP_518P_nonc_CMD,   0xFF, 0x37, MUL10_NEVER},     /* V9独有 */
    {BSP_518P_Srun_CMD,   0xFF, 0x1B, MUL10_NEVER},     /* V9独有 */
    {BSP_518P_Act_CMD,    0xFF, 0x22, MUL10_NEVER},     /* V9独有 */
    {BSP_518P_CHYS_CMD,   0xFF, 0x1C, MUL10_ALWAYS},     /* V9独有 */
    {BSP_518P_lnP_CMD,    0xFF, 0x0B, MUL10_NEVER},     /* V9独有 */
    {BSP_518P_dPt_CMD,    0xFF, 0x0C, MUL10_NEVER},     /* V9独有 */
    {BSP_518P_ScL_CMD,    0xFF, 0x0D, MUL10_ALWAYS},     /* V9独有 */
    {BSP_518P_ScH_CMD,    0xFF, 0x0E, MUL10_ALWAYS},     /* V9独有 */
    {BSP_518P_Scb_CMD,    0xFF, 0x10, MUL10_V9_ONLY},   /* V9独有 */
    {BSP_518P_FlLt_CMD,   0xFF, 0x17, MUL10_NEVER},     /* V9独有 */
    {BSP_518P_Fru_CMD,    0xFF, 0x20, MUL10_NEVER},     /* V9独有 */
    {BSP_518P_Aut_CMD,    0xFF, 0x24, MUL10_NEVER},     /* V9独有 */
    {BSP_518P_OEF_CMD,    0xFF, 0x21, MUL10_ALWAYS},     /* V9独有 */
    {BSP_518P_Et_CMD,     0xFF, 0x29, MUL10_NEVER},     /* V9独有 */
    {BSP_518P_AF_CMD,     0xFF, 0x14, MUL10_NEVER},     /* V9独有 */
    {BSP_518P_SPL_CMD,    0xFF, 0x1E, MUL10_ALWAYS},     /* V9独有 */
    {BSP_518P_SPH_CMD,    0xFF, 0x1F, MUL10_ALWAYS},     /* V9独有 */
    {BSP_518P_Pno_CMD,    0xFF, 0x2B, MUL10_NEVER},     /* V9独有 */
    {BSP_518P_PonP_CMD,   0xFF, 0x2C, MUL10_NEVER},     /* V9独有 */
    {BSP_518P_PAF_CMD,    0xFF, 0x2D, MUL10_NEVER},     /* V9独有 */
    {BSP_518P_I_CMD,      0xFF, 0x08, MUL10_NEVER},     /* V9独有 */
    {BSP_518P_D_CMD,      0xFF, 0x09, MUL10_V9_ONLY},   /* V9独有 */
    /* ---- 段参数 C01~C50 ---- */
    /* C01 */ {BSP_518P_C01_TEMP_CMD,  0x1A, 0x50, MUL10_ALWAYS},
    /* C01 */ {BSP_518P_C01_TIME_CMD,  0x1B, 0x51, MUL10_V9_ONLY},
    /* C02 */ {BSP_518P_C02_TEMP_CMD,  0x1C, 0x52, MUL10_ALWAYS},
    /* C02 */ {BSP_518P_C02_TIME_CMD,  0x1D, 0x53, MUL10_V9_ONLY},
    /* C03 */ {BSP_518P_C03_TEMP_CMD,  0x1E, 0x54, MUL10_ALWAYS},
    /* C03 */ {BSP_518P_C03_TIME_CMD,  0x1F, 0x55, MUL10_V9_ONLY},
    /* C04 */ {BSP_518P_C04_TEMP_CMD,  0x20, 0x56, MUL10_ALWAYS},
    /* C04 */ {BSP_518P_C04_TIME_CMD,  0x21, 0x57, MUL10_V9_ONLY},
    /* C05 */ {BSP_518P_C05_TEMP_CMD,  0x22, 0x58, MUL10_ALWAYS},
    /* C05 */ {BSP_518P_C05_TIME_CMD,  0x23, 0x59, MUL10_V9_ONLY},
    /* C06 */ {BSP_518P_C06_TEMP_CMD,  0x24, 0x5A, MUL10_ALWAYS},
    /* C06 */ {BSP_518P_C06_TIME_CMD,  0x25, 0x5B, MUL10_V9_ONLY},
    /* C07 */ {BSP_518P_C07_TEMP_CMD,  0x26, 0x5C, MUL10_ALWAYS},
    /* C07 */ {BSP_518P_C07_TIME_CMD,  0x27, 0x5D, MUL10_V9_ONLY},
    /* C08 */ {BSP_518P_C08_TEMP_CMD,  0x28, 0x5E, MUL10_ALWAYS},
    /* C08 */ {BSP_518P_C08_TIME_CMD,  0x29, 0x5F, MUL10_V9_ONLY},
    /* C09 */ {BSP_518P_C09_TEMP_CMD,  0x2A, 0x60, MUL10_ALWAYS},
    /* C09 */ {BSP_518P_C09_TIME_CMD,  0x2B, 0x61, MUL10_V9_ONLY},
    /* C10 */ {BSP_518P_C10_TEMP_CMD,  0x2C, 0x62, MUL10_ALWAYS},
    /* C10 */ {BSP_518P_C10_TIME_CMD,  0x2D, 0x63, MUL10_V9_ONLY},
    /* C11 */ {BSP_518P_C11_TEMP_CMD,  0x2E, 0x64, MUL10_ALWAYS},
    /* C11 */ {BSP_518P_C11_TIME_CMD,  0x2F, 0x65, MUL10_V9_ONLY},
    /* C12 */ {BSP_518P_C12_TEMP_CMD,  0x30, 0x66, MUL10_ALWAYS},
    /* C12 */ {BSP_518P_C12_TIME_CMD,  0x31, 0x67, MUL10_V9_ONLY},
    /* C13 */ {BSP_518P_C13_TEMP_CMD,  0x32, 0x68, MUL10_ALWAYS},
    /* C13 */ {BSP_518P_C13_TIME_CMD,  0x33, 0x69, MUL10_V9_ONLY},
    /* C14 */ {BSP_518P_C14_TEMP_CMD,  0x34, 0x6A, MUL10_ALWAYS},
    /* C14 */ {BSP_518P_C14_TIME_CMD,  0x35, 0x6B, MUL10_V9_ONLY},
    /* C15 */ {BSP_518P_C15_TEMP_CMD,  0x36, 0x6C, MUL10_ALWAYS},
    /* C15 */ {BSP_518P_C15_TIME_CMD,  0x37, 0x6D, MUL10_V9_ONLY},
    /* C16 */ {BSP_518P_C16_TEMP_CMD,  0x38, 0x6E, MUL10_ALWAYS},
    /* C16 */ {BSP_518P_C16_TIME_CMD,  0x39, 0x6F, MUL10_V9_ONLY},
    /* C17 */ {BSP_518P_C17_TEMP_CMD,  0x3A, 0x70, MUL10_ALWAYS},
    /* C17 */ {BSP_518P_C17_TIME_CMD,  0x3B, 0x71, MUL10_V9_ONLY},
    /* C18 */ {BSP_518P_C18_TEMP_CMD,  0x3C, 0x72, MUL10_ALWAYS},
    /* C18 */ {BSP_518P_C18_TIME_CMD,  0x3D, 0x73, MUL10_V9_ONLY},
    /* C19 */ {BSP_518P_C19_TEMP_CMD,  0x3E, 0x74, MUL10_ALWAYS},
    /* C19 */ {BSP_518P_C19_TIME_CMD,  0x3F, 0x75, MUL10_V9_ONLY},
    /* C20 */ {BSP_518P_C20_TEMP_CMD,  0x40, 0x76, MUL10_ALWAYS},
    /* C20 */ {BSP_518P_C20_TIME_CMD,  0x41, 0x77, MUL10_V9_ONLY},
    /* C21 */ {BSP_518P_C21_TEMP_CMD,  0x42, 0x78, MUL10_ALWAYS},
    /* C21 */ {BSP_518P_C21_TIME_CMD,  0x43, 0x79, MUL10_V9_ONLY},
    /* C22 */ {BSP_518P_C22_TEMP_CMD,  0x44, 0x7A, MUL10_ALWAYS},
    /* C22 */ {BSP_518P_C22_TIME_CMD,  0x45, 0x7B, MUL10_V9_ONLY},
    /* C23 */ {BSP_518P_C23_TEMP_CMD,  0x46, 0x7C, MUL10_ALWAYS},
    /* C23 */ {BSP_518P_C23_TIME_CMD,  0x47, 0x7D, MUL10_V9_ONLY},
    /* C24 */ {BSP_518P_C24_TEMP_CMD,  0x48, 0x7E, MUL10_ALWAYS},
    /* C24 */ {BSP_518P_C24_TIME_CMD,  0x49, 0x7F, MUL10_V9_ONLY},
    /* C25 */ {BSP_518P_C25_TEMP_CMD,  0x4A, 0x80, MUL10_ALWAYS},
    /* C25 */ {BSP_518P_C25_TIME_CMD,  0x4B, 0x81, MUL10_V9_ONLY},
    /* C26 */ {BSP_518P_C26_TEMP_CMD,  0x4C, 0x82, MUL10_ALWAYS},
    /* C26 */ {BSP_518P_C26_TIME_CMD,  0x4D, 0x83, MUL10_V9_ONLY},
    /* C27 */ {BSP_518P_C27_TEMP_CMD,  0x4E, 0x84, MUL10_ALWAYS},
    /* C27 */ {BSP_518P_C27_TIME_CMD,  0x4F, 0x85, MUL10_V9_ONLY},
    /* C28 */ {BSP_518P_C28_TEMP_CMD,  0x50, 0x86, MUL10_ALWAYS},
    /* C28 */ {BSP_518P_C28_TIME_CMD,  0x51, 0x87, MUL10_V9_ONLY},
    /* C29 */ {BSP_518P_C29_TEMP_CMD,  0x52, 0x88, MUL10_ALWAYS},
    /* C29 */ {BSP_518P_C29_TIME_CMD,  0x53, 0x89, MUL10_V9_ONLY},
    /* C30 */ {BSP_518P_C30_TEMP_CMD,  0x54, 0x8A, MUL10_ALWAYS},
    /* C30 */ {BSP_518P_C30_TIME_CMD,  0x55, 0x8B, MUL10_V9_ONLY},
    /* C31 */ {BSP_518P_C31_TEMP_CMD,  0xFF, 0x8C, MUL10_ALWAYS},
    /* C31 */ {BSP_518P_C31_TIME_CMD,  0xFF, 0x8D, MUL10_V9_ONLY},
    /* C32 */ {BSP_518P_C32_TEMP_CMD,  0xFF, 0x8E, MUL10_ALWAYS},
    /* C32 */ {BSP_518P_C32_TIME_CMD,  0xFF, 0x8F, MUL10_V9_ONLY},
    /* C33 */ {BSP_518P_C33_TEMP_CMD,  0xFF, 0x90, MUL10_ALWAYS},
    /* C33 */ {BSP_518P_C33_TIME_CMD,  0xFF, 0x91, MUL10_V9_ONLY},
    /* C34 */ {BSP_518P_C34_TEMP_CMD,  0xFF, 0x92, MUL10_ALWAYS},
    /* C34 */ {BSP_518P_C34_TIME_CMD,  0xFF, 0x93, MUL10_V9_ONLY},
    /* C35 */ {BSP_518P_C35_TEMP_CMD,  0xFF, 0x94, MUL10_ALWAYS},
    /* C35 */ {BSP_518P_C35_TIME_CMD,  0xFF, 0x95, MUL10_V9_ONLY},
    /* C36 */ {BSP_518P_C36_TEMP_CMD,  0xFF, 0x96, MUL10_ALWAYS},
    /* C36 */ {BSP_518P_C36_TIME_CMD,  0xFF, 0x97, MUL10_V9_ONLY},
    /* C37 */ {BSP_518P_C37_TEMP_CMD,  0xFF, 0x98, MUL10_ALWAYS},
    /* C37 */ {BSP_518P_C37_TIME_CMD,  0xFF, 0x99, MUL10_V9_ONLY},
    /* C38 */ {BSP_518P_C38_TEMP_CMD,  0xFF, 0x9A, MUL10_ALWAYS},
    /* C38 */ {BSP_518P_C38_TIME_CMD,  0xFF, 0x9B, MUL10_V9_ONLY},
    /* C39 */ {BSP_518P_C39_TEMP_CMD,  0xFF, 0x9C, MUL10_ALWAYS},
    /* C39 */ {BSP_518P_C39_TIME_CMD,  0xFF, 0x9D, MUL10_V9_ONLY},
    /* C40 */ {BSP_518P_C40_TEMP_CMD,  0xFF, 0x9E, MUL10_ALWAYS},
    /* C40 */ {BSP_518P_C40_TIME_CMD,  0xFF, 0x9F, MUL10_V9_ONLY},
    /* C41 */ {BSP_518P_C41_TEMP_CMD,  0xFF, 0xA0, MUL10_ALWAYS},
    /* C41 */ {BSP_518P_C41_TIME_CMD,  0xFF, 0xA1, MUL10_V9_ONLY},
    /* C42 */ {BSP_518P_C42_TEMP_CMD,  0xFF, 0xA2, MUL10_ALWAYS},
    /* C42 */ {BSP_518P_C42_TIME_CMD,  0xFF, 0xA3, MUL10_V9_ONLY},
    /* C43 */ {BSP_518P_C43_TEMP_CMD,  0xFF, 0xA4, MUL10_ALWAYS},
    /* C43 */ {BSP_518P_C43_TIME_CMD,  0xFF, 0xA5, MUL10_V9_ONLY},
    /* C44 */ {BSP_518P_C44_TEMP_CMD,  0xFF, 0xA6, MUL10_ALWAYS},
    /* C44 */ {BSP_518P_C44_TIME_CMD,  0xFF, 0xA7, MUL10_V9_ONLY},
    /* C45 */ {BSP_518P_C45_TEMP_CMD,  0xFF, 0xA8, MUL10_ALWAYS},
    /* C45 */ {BSP_518P_C45_TIME_CMD,  0xFF, 0xA9, MUL10_V9_ONLY},
    /* C46 */ {BSP_518P_C46_TEMP_CMD,  0xFF, 0xAA, MUL10_ALWAYS},
    /* C46 */ {BSP_518P_C46_TIME_CMD,  0xFF, 0xAB, MUL10_V9_ONLY},
    /* C47 */ {BSP_518P_C47_TEMP_CMD,  0xFF, 0xAC, MUL10_ALWAYS},
    /* C47 */ {BSP_518P_C47_TIME_CMD,  0xFF, 0xAD, MUL10_V9_ONLY},
    /* C48 */ {BSP_518P_C48_TEMP_CMD,  0xFF, 0xAE, MUL10_ALWAYS},
    /* C48 */ {BSP_518P_C48_TIME_CMD,  0xFF, 0xAF, MUL10_V9_ONLY},
    /* C49 */ {BSP_518P_C49_TEMP_CMD,  0xFF, 0xB0, MUL10_ALWAYS},
    /* C49 */ {BSP_518P_C49_TIME_CMD,  0xFF, 0xB1, MUL10_V9_ONLY},
    /* C50 */ {BSP_518P_C50_TEMP_CMD,  0xFF, 0xB2, MUL10_ALWAYS},
    /* C50 */ {BSP_518P_C50_TIME_CMD,  0xFF, 0xB3, MUL10_V9_ONLY},
};

/* 编译期校验：映射表条目数 == 通用参数枚举总数 */
#define PARAM_MAP_ENTRY_COUNT \
    (sizeof(param_map) / sizeof(param_map[0]))
typedef char __param_map_assert[(PARAM_MAP_ENTRY_COUNT == (BSP_518P_C50_TIME_CMD + 1)) ? 1 : -1];

static uint8_t bsp_518p_need_multiply_by_10(bsp_518p_handle_t *handle, bsp_518p_common_cmd_t param)
{
    size_t i;
    for (i = 0; i < PARAM_MAP_ENTRY_COUNT; i++)
    {
        if (param_map[i].common_cmd == param)
        {
            if (param_map[i].mul10 == MUL10_ALWAYS)
                return 1;
            if (param_map[i].mul10 == MUL10_V9_ONLY
                && handle->version == BSP_518P_VERSION_V9)
                return 1;
            return 0;
        }
    }
    return 0;  /* 未找到，保守返回不乘10 */
}

static bsp_518p_result_t bsp_518p_parse_frame(bsp_518p_handle_t *handle)
{
    if (handle == NULL || handle->rx_count < 10)
    {
        return BSP_518P_INVALID_PARAM;
    }

    uint8_t mv, status_word;
    int16_t pv, sv,  param;
    uint32_t checksum;

    pv = handle->rx_buffer[1] * 256 + handle->rx_buffer[0];
    sv = handle->rx_buffer[3] * 256 + handle->rx_buffer[2];
    mv = handle->rx_buffer[4];
    status_word = handle->rx_buffer[5];
    param = handle->rx_buffer[7] * 256 + handle->rx_buffer[6];
    checksum = handle->rx_buffer[9] * 256 + handle->rx_buffer[8];

    uint32_t calculated_checksum = (uint32_t)(pv + sv + mv + status_word * 256 + param + handle->address) & 0xFFFF;

    if (calculated_checksum != checksum)
    {
        return BSP_518P_CHECKSUM_ERROR;
    }

    handle->status.pv = (float)pv / 10.0f;
    handle->status.sv = (float)sv / 10.0f;
    handle->status.mv = mv;

    handle->status.status_word = status_word;
    handle->param_value = param;

    return BSP_518P_OK;
}


static bsp_518p_result_t bsp_518p_wait_for_response(bsp_518p_handle_t *handle, uint32_t timeout_ms)
{
    uint32_t start_time = port_get_tick();

    while ((port_get_tick() - start_time) < timeout_ms)
    {
        port_enter_critical();
        volatile uint8_t rx_count = handle->rx_count;
        volatile uint32_t last_rx_tick = handle->last_rx_tick;
        port_exit_critical();

        if (rx_count > 0 && (port_get_tick() - last_rx_tick) > 10)
        {
            port_delay_task_ms(5);
            port_enter_critical();
            uint8_t count = handle->rx_count;
            port_exit_critical();

            bsp_518p_result_t result = bsp_518p_parse_frame(handle);

            port_enter_critical();
            handle->rx_count = 0;
            handle->last_rx_tick = port_get_tick();
            port_exit_critical();

            port_uart_receive_it(handle->huart, &handle->res, 1);
            memset(handle->rx_buffer, 0, sizeof(handle->rx_buffer));
            return result;
        }

        port_delay_task_ms(5);
    }

    port_enter_critical();
    handle->rx_count = 0;
    handle->last_rx_tick = port_get_tick();
    port_exit_critical();

    port_uart_receive_it(handle->huart, &handle->res, 1);
    return BSP_518P_TIMEOUT;
}

// 构建 8 字节数据帧（复制原有映射/打包逻辑），不执行发送
static bsp_518p_result_t bsp_518p_build_packet(bsp_518p_handle_t *handle, bsp_518p_mode_t mode, bsp_518p_common_cmd_t param, float value, uint8_t tx_buffer[8])
{
    if (handle == NULL || tx_buffer == NULL)
    {
        return BSP_518P_INVALID_PARAM;
    }

    // 初始化帧头
    tx_buffer[0] = 0x81;
    tx_buffer[1] = 0x81;

    uint16_t sum = 0;
    uint16_t param_value = 0;
    uint16_t actual_value = 0;
    uint8_t actual_param = 0xFF;

    /* 查表：通用参数 → 版本寄存器地址 */
    size_t i;
    for (i = 0; i < PARAM_MAP_ENTRY_COUNT; i++)
    {
        if (param_map[i].common_cmd == param)
        {
            actual_param = (handle->version == BSP_518P_VERSION_V7)
                           ? param_map[i].v7_addr
                           : param_map[i].v9_addr;
            break;
        }
    }

    /* 该版本不支持此参数（或参数代号非法） */
    if (actual_param == 0xFF)
        return BSP_518P_UNSUPPORTED_PARAM;

    tx_buffer[2] = (uint8_t)mode;

    param_value = (uint16_t)actual_param;
    tx_buffer[3] = (uint8_t)param_value;

    if (bsp_518p_need_multiply_by_10(handle, param))
    {
        value *= 10;
    }

    if (value < 0)
    {
        actual_value = 65536 - (uint16_t)(-value);
    }
    else
    {
        actual_value = (uint16_t)value;
    }

    tx_buffer[4] = (uint8_t)actual_value;
    tx_buffer[5] = (uint8_t)(actual_value >> 8);

    sum += tx_buffer[3] * 256 + tx_buffer[2];
    sum += (uint16_t)(tx_buffer[5] * 256 + tx_buffer[4] + handle->address);
    tx_buffer[6] = (uint8_t)sum;
    tx_buffer[7] = (uint8_t)(sum >> 8);

    return BSP_518P_OK;
}

// 传输帧并设置接收准备
static bsp_518p_result_t bsp_518p_transmit_packet(bsp_518p_handle_t *handle, uint8_t tx_buffer[8], size_t len, uint32_t timeout_ms)
{
    (void)timeout_ms;

    if (handle == NULL || handle->huart == NULL || tx_buffer == NULL)
    {
        return BSP_518P_INVALID_PARAM;
    }

    port_rs485_set_tx();
    port_delay_ms(10);

    if (port_uart_transmit(handle->huart, tx_buffer, len, 10) != HAL_OK)
    {
        port_rs485_set_rx();
        return BSP_518P_ERROR;
    }

    memset(handle->rx_buffer, 0, sizeof(handle->rx_buffer));
    handle->rx_count = 0;

    port_rs485_set_rx();
    return BSP_518P_OK;
}

static bsp_518p_result_t bsp_518p_send_command(bsp_518p_handle_t *handle, bsp_518p_mode_t mode, bsp_518p_common_cmd_t param, float value)
{
    if (handle == NULL || handle->huart == NULL)
    {
        return BSP_518P_INVALID_PARAM;
    }
    uint8_t tx_buffer[8] = {0};
    bsp_518p_result_t res = bsp_518p_build_packet(handle, mode, param, value, tx_buffer);
    if (res != BSP_518P_OK)
    {
        return res;
    }

    res = bsp_518p_transmit_packet(handle, tx_buffer, sizeof(tx_buffer), 10);
    return res;
}

// 高层写执行器：带重试、单位转换和校验
static bsp_518p_result_t bsp_518p_execute_write(bsp_518p_handle_t *handle, bsp_518p_common_cmd_t cmd, float value, uint32_t timeout_ms, uint8_t retries)
{
    if (handle == NULL)
    {
        return BSP_518P_INVALID_PARAM;
    }

    uint8_t attempt = 0;
    uint16_t comparparam = 0;

    if (bsp_518p_need_multiply_by_10(handle, cmd))
    {
        comparparam = (uint16_t)(value * 10);
        if (value < 0)
        {
            comparparam = (uint16_t)(-value * 10);
            comparparam = 65536 - comparparam;
        }
    }
    else
    {
        comparparam = (uint16_t)value;
    }

    for (attempt = 0; attempt <= retries; attempt++)
    {
        bsp_518p_result_t res = bsp_518p_send_command(handle, BSP_518P_WRITE, cmd, value);
        if (res != BSP_518P_OK)
        {
            continue;
        }

        res = bsp_518p_wait_for_response(handle, timeout_ms);
        if (res != BSP_518P_OK)
        {
            continue;
        }

        if (handle->param_value == comparparam)
        {
            return BSP_518P_OK;
        }
    }

    return BSP_518P_ERROR;
}


bsp_518p_result_t bsp_518p_init(bsp_518p_handle_t *handle, UART_HandleTypeDef *huart, uint8_t address)
{
    if (handle == NULL || huart == NULL)
    {
        return BSP_518P_INVALID_PARAM;
    }

    memset(handle, 0, sizeof(bsp_518p_handle_t));
    handle->huart = huart;
    handle->address = address;
    handle->version = BSP_518P_VERSION_UNKNOWN;

    /* Register UART receive callback */
    if (port_uart_register_callback(handle->huart, HAL_UART_RX_COMPLETE_CB_ID, bsp_518p_uart_rx_callback) != HAL_OK)
    {
        return BSP_518P_ERROR;
    }

    port_rs485_set_rx();
    port_uart_receive_it(handle->huart, &handle->res, 1);
    handle->last_rx_tick = port_get_tick();
    
    uint16_t idn_raw = 0;
    bsp_518p_result_t probe_res = bsp_518p_read(handle, BSP_518P_IDN_CMD, &idn_raw, 200);
    if (probe_res != BSP_518P_OK)
    {
        handle->version = BSP_518P_VERSION_UNKNOWN;
        return probe_res;
    }
    if (idn_raw == 0x1493)
    {
        handle->version = BSP_518P_VERSION_V9;
    }
    else if (idn_raw > 0 && idn_raw < 0xFF)
    {
        handle->version = BSP_518P_VERSION_V7;
    }
    else if(idn_raw == 0x1c1d) 
    {
        handle->version = BSP_518P_VERSION_V9;
    }    
    
    return BSP_518P_OK;
}

/**
 * @brief UART接收完成回调函数
 * 当UART接收到1字节时被调用
 * 注：这个回调函数在BSP层，因为它需要访问BSP层的全局句柄
 */
void bsp_518p_uart_rx_callback(UART_HandleTypeDef *huart)
{
    if (huart != bsp_518p_handle.huart)
    {
        return;
    }

    if (bsp_518p_handle.rx_count < sizeof(bsp_518p_handle.rx_buffer))
    {
        bsp_518p_handle.rx_buffer[bsp_518p_handle.rx_count] = bsp_518p_handle.res;
        bsp_518p_handle.rx_count++;
    }
    bsp_518p_handle.last_rx_tick = port_get_tick();
    port_uart_receive_it(bsp_518p_handle.huart, &bsp_518p_handle.res, 1);
}
// 读取参数（阻塞），通过 out_value 返回参数原始数值（未做单位转换）
bsp_518p_result_t bsp_518p_read(bsp_518p_handle_t *handle, bsp_518p_common_cmd_t cmd, uint16_t *out_value, uint32_t timeout_ms)
{
    if (handle == NULL || out_value == NULL)
    {
        return BSP_518P_INVALID_PARAM;
    }

    bsp_518p_result_t res = bsp_518p_send_command(handle, BSP_518P_READ, cmd, 0.0f);
    if (res != BSP_518P_OK)
    {
        return res;
    }

    res = bsp_518p_wait_for_response(handle, timeout_ms);
    if (res != BSP_518P_OK)
    {
        return res;
    }

    *out_value = handle->param_value;
    return BSP_518P_OK;
}

// 写入参数（阻塞），value 可读浮点数为单位（函数内部处理 *10 与负数编码）
bsp_518p_result_t bsp_518p_write(bsp_518p_handle_t *handle, bsp_518p_common_cmd_t cmd, float value, uint32_t timeout_ms)
{
    if (handle == NULL)
    {
        return BSP_518P_INVALID_PARAM;
    }

    return bsp_518p_execute_write(handle, cmd, value, timeout_ms, 1);
}

bsp_518p_version_t  bsp_518p_get_version(bsp_518p_handle_t *handle)
{
    if (handle == NULL)
        return BSP_518P_VERSION_UNKNOWN;
    return handle->version;
}

const char* bsp_518p_get_driver_version(void)
{
    return BSP_518P_DRIVER_VERSION;
}

bsp_518p_result_t bsp_518p_write_segment(bsp_518p_handle_t *handle,
                                          uint8_t seg_idx,
                                          float temp,
                                          int16_t time_val,
                                          uint32_t timeout_ms)
{
    if (handle == NULL || seg_idx < 1 || seg_idx > 50)
        return BSP_518P_INVALID_PARAM;

    /* C01_TEMP 和 C01_TIME 在枚举中相邻 (TEMP在前, TIME在后, 差值为1) */
    bsp_518p_common_cmd_t temp_cmd = (bsp_518p_common_cmd_t)(
        BSP_518P_C01_TEMP_CMD + (seg_idx - 1) * 2);
    bsp_518p_common_cmd_t time_cmd = (bsp_518p_common_cmd_t)(
        BSP_518P_C01_TIME_CMD + (seg_idx - 1) * 2);

    /* 写入温度 */
    bsp_518p_result_t res = bsp_518p_write(handle, temp_cmd, temp, timeout_ms);
    if (res != BSP_518P_OK)
        return res;

    /* 写入时间 */
    return bsp_518p_write(handle, time_cmd, (float)time_val, timeout_ms);
}

