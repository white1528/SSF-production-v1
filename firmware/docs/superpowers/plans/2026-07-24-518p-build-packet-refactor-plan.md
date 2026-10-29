# 518P BSP: `build_packet` Switch 重构实现计划

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 将 `bsp_518p_build_packet` 的两个 switch 和 `bsp_518p_need_multiply_by_10` 的三个数组合并为一个静态查找表，同时修正 3 个地址/×10 错误。

**Architecture:** 在 `bsp_518p.c` 中新增查找表 + 两个重写函数，在 `bsp_518p.h` 中新增错误码。`app_518p.c` 和 `518p_types.h` 不变。纯 C 重构，行为等价（除 3 处修正外）。

**Tech Stack:** C99, Keil MDK-ARM (ARMCC), STM32 HAL

---

### Task 1: 新增错误码 `BSP_518P_UNSUPPORTED_PARAM`

**Files:**
- Modify: `app/518p/bsp_518p.h:14-21`

- [ ] **Step 1: 在错误码枚举中加入新值**

在 `BSP_518P_CHECKSUM_ERROR` 之前插入：

```c
typedef enum
{
    BSP_518P_OK = 0,
    BSP_518P_ERROR,
    BSP_518P_TIMEOUT,
    BSP_518P_INVALID_PARAM,
    BSP_518P_UNSUPPORTED_PARAM,   /* 新增：参数合法但当前版本不支持 */
    BSP_518P_CHECKSUM_ERROR
} bsp_518p_result_t;
```

编辑位置：`app/518p/bsp_518p.h` 第 14-21 行。

- [ ] **Step 2: 确认文件语法正确**

运行编译确认无语法错误：
```bash
# 在 MDK-ARM IDE 中 Build 项目，或使用命令行编译
```

- [ ] **Step 3: 提交**

```bash
git add app/518p/bsp_518p.h
git commit -m "feat: add BSP_518P_UNSUPPORTED_PARAM error code
Co-Authored-By: Claude <noreply@anthropic.com>"
```

---

### Task 2: 新增查找表数据结构与完整映射表

**Files:**
- Modify: `app/518p/bsp_518p.c` — 在 `#include` 之后、第一个函数之前插入

- [ ] **Step 1: 新增 ×10 策略枚举和映射表条目类型**

在 `app/518p/bsp_518p.c` 的 `#include "bsp_518p.h"` 之后、`static uint8_t bsp_518p_need_multiply_by_10(...)` 之前，插入：

```c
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

/* 映射表：按 bsp_518p_common_cmd_t 枚举顺序排列，以哨兵结尾 */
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
    {BSP_518P_At_CMD,     0x06, 0x1D, MUL10_NEVER},     /* 修正: V7=Ctrl, V9=At */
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
    {BSP_518P_HTemp_CMD,  0x1A, 0x50, MUL10_ALWAYS},
    {BSP_518P_HTime_CMD,  0x1B, 0x51, MUL10_V9_ONLY},
    {BSP_518P_CTemp_CMD,  0x1C, 0x52, MUL10_ALWAYS},
    {BSP_518P_CTime_CMD,  0x1D, 0x53, MUL10_V9_ONLY},
    {BSP_518P_LTemp_CMD,  0x1E, 0x54, MUL10_ALWAYS},
    {BSP_518P_LTime_CMD,  0x1F, 0x55, MUL10_V9_ONLY},

    /* 哨兵（必须为最后一项） */
    {0xFF, 0xFF, 0xFF, MUL10_NEVER},
};

/* 编译期校验：映射表条目数 == 通用参数枚举总数 */
_Static_assert(
    (sizeof(param_map) / sizeof(param_map[0]) - 1) == (BSP_518P_LTime_CMD + 1),
    "param_map entry count must match bsp_518p_common_cmd_t enum count"
);
```

- [ ] **Step 2: 编译验证**

在 MDK-ARM IDE 中 Build，确认无编译错误和 `_Static_assert` 未触发。

Expected: 编译成功，0 errors，0 warnings。

- [ ] **Step 3: 提交**

```bash
git add app/518p/bsp_518p.c
git commit -m "feat: add param_map lookup table with _Static_assert
Co-Authored-By: Claude <noreply@anthropic.com>"
```

---

### Task 3: 重写 `bsp_518p_need_multiply_by_10` 函数

**Files:**
- Modify: `app/518p/bsp_518p.c` — 删除第 5-58 行，替换为新实现

- [ ] **Step 1: 删除旧函数，写入新实现**

删除当前第 5-58 行（`static uint8_t bsp_518p_need_multiply_by_10(...)` 函数定义 + 三个局部数组 + 三个循环），替换为：

```c
static uint8_t bsp_518p_need_multiply_by_10(bsp_518p_handle_t *handle,
                                               bsp_518p_common_cmd_t param)
{
    for (const bsp_518p_param_map_entry_t *p = param_map; p->common_cmd != 0xFF; p++)
    {
        if (p->common_cmd == param)
        {
            if (p->mul10 == MUL10_ALWAYS)
                return 1;
            if (p->mul10 == MUL10_V9_ONLY
                && handle->version == BSP_518P_VERSION_V9)
                return 1;
            return 0;
        }
    }
    return 0;  /* 未找到，保守返回不乘10 */
}
```

- [ ] **Step 2: 编译验证**

在 MDK-ARM IDE 中 Build。

Expected: 编译成功，0 errors。

- [ ] **Step 3: 提交**

```bash
git add app/518p/bsp_518p.c
git commit -m "refactor: replace need_multiply_by_10 arrays with table lookup
Co-Authored-By: Claude <noreply@anthropic.com>"
```

---

### Task 4: 重写 `bsp_518p_build_packet` 函数的 switch 部分

**Files:**
- Modify: `app/518p/bsp_518p.c` — 删除第 155-264 行（两个 switch），替换为查表逻辑

- [ ] **Step 1: 删除两个 switch，替换为查表**

定位到 `bsp_518p_build_packet` 函数中第 155-264 行（`if (handle->version == BSP_518P_VERSION_V7)` 及其内部 switch + `else` 及其内部 switch），完整替换为：

```c
    /* 查表：通用参数 → 版本寄存器地址 */
    uint8_t actual_param = 0xFF;
    for (const bsp_518p_param_map_entry_t *p = param_map; p->common_cmd != 0xFF; p++)
    {
        if (p->common_cmd == param)
        {
            actual_param = (handle->version == BSP_518P_VERSION_V7)
                           ? p->v7_addr
                           : p->v9_addr;
            break;
        }
    }

    /* 该版本不支持此参数（或参数代号非法） */
    if (actual_param == 0xFF)
        return BSP_518P_UNSUPPORTED_PARAM;
```

删除的是从：
```c
    if (handle->version == BSP_518P_VERSION_V7)
    {
        switch (param)
        {
            ...
        }
    }
    else
    {
        switch (param)
        {
            ...
        }
    }
```
直到 `tx_buffer[2] = (uint8_t)mode;` 之前。

保留 `tx_buffer[0] = 0x81;` / `tx_buffer[1] = 0x81;` / `uint16_t sum = 0;` / `uint16_t param_value = 0;` / `uint16_t actual_value = 0;` 这些变量声明，只替换 switch 块。

**重组后的 `build_packet` 函数完整结构：**

```c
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
    uint8_t actual_param = 0;

    /* 查表：通用参数 → 版本寄存器地址 */
    actual_param = 0xFF;
    for (const bsp_518p_param_map_entry_t *p = param_map; p->common_cmd != 0xFF; p++)
    {
        if (p->common_cmd == param)
        {
            actual_param = (handle->version == BSP_518P_VERSION_V7)
                           ? p->v7_addr
                           : p->v9_addr;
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
```

- [ ] **Step 2: 编译验证**

在 MDK-ARM IDE 中 Build。

Expected: 编译成功，0 errors。

- [ ] **Step 3: 提交**

```bash
git add app/518p/bsp_518p.c
git commit -m "refactor: replace build_packet switches with table lookup

Replace two large switch statements (V7 34 cases, V9 53 cases) with a
single table lookup loop. Also fixes At_CMD V7 address (0x1D→0x06),
Sc/Scb V9 mul10, and dF mul10.

Co-Authored-By: Claude <noreply@anthropic.com>"
```

---

### Task 5: 最终验证

- [ ] **Step 1: 全量编译**

在 MDK-ARM IDE 中 Rebuild All。

Expected: 0 errors, 0 warnings。

- [ ] **Step 2: 检查 git diff**

```bash
git diff HEAD~4 -- app/518p/bsp_518p.c --stat
```

确认净行数变化大致：~ -160 行删除，~ +150 行新增。

- [ ] **Step 3: 人工复核映射表**

逐一对比 55 个参数在旧 switch 中的 V7/V9 地址与新表中的地址，确认 3 处修正（At V7、dF ×10、Sc ×10）外的所有映射与原代码一致。

- [ ] **Step 4: 提交最终版本**

```bash
git add -A
git commit -m "chore: final review of param_map refactoring
Co-Authored-By: Claude <noreply@anthropic.com>"
```
