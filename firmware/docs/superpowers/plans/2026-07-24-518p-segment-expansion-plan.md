# 518P 段参数全量扩展实现计划

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 将当前 3 段固定参数（HTemp/HTime/CTemp/CTime/LTemp/LTime）扩展为完整的 V7 30 段 + V9 50 段寄存器映射，新增 app 层批量写入函数，旧代码通过宏别名零改动兼容。

**Architecture:** 在 `bsp_518p_common_cmd_t` 枚举中用 C01~C50 的 100 个新名称替换旧的 6 个段参数名，`bsp_518p.h` 末尾加 6 个 `#define` 兼容宏。映射表同步更新。`app_518p.c` 新增 `app_518p_cmd_write_segments` 批量写入函数，保留旧 `app_518p_cmd_set_stage_temp` 不动。

**Tech Stack:** C99, Keil MDK-ARM (ARMCC), STM32 HAL

---

### 段寄存器地址公式

```
V7: C_n_temp = 0x1A + (n-1)*2   (n=1..30, 超过=0xFF)
    C_n_time = 0x1B + (n-1)*2   (n=1..30, 超过=0xFF)

V9: C_n_temp = 0x50 + (n-1)*2   (n=1..50, 超过=0xFF)
    C_n_time = 0x51 + (n-1)*2   (n=1..50, 超过=0xFF)
```

V7 范围：C01_TEMP(0x1A) ~ C30_TIME(0x55)，共 60 个寄存器地址
V9 范围：C01_TEMP(0x50) ~ C50_TIME(0xB3)，共 100 个寄存器地址

---

### Task 1: 替换 `bsp_518p_common_cmd_t` 枚举中的段参数

**Files:**
- Modify: `app/518p/bsp_518p.h`

- [ ] **Step 1: 删除旧 6 个段参数，插入 C01~C50**

定位到 `bsp_518p_common_cmd_t` 枚举末尾（约第 199-206 行），将：

```c
    // 温度阶段参数 (两个版本都有但地址不同)
    BSP_518P_HTemp_CMD,
    BSP_518P_HTime_CMD,
    BSP_518P_CTemp_CMD,
    BSP_518P_CTime_CMD,
    BSP_518P_LTemp_CMD,
    BSP_518P_LTime_CMD
} bsp_518p_common_cmd_t;
```

替换为：

```c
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
```

- [ ] **Step 2: 在文件末尾 `#endif` 前加入 6 个兼容宏**

在 `extern bsp_518p_handle_t bsp_518p_handle;` 之后、`#endif` 之前插入：

```c
/* ================================================================
 * 向后兼容宏：旧版本的三段命名映射到 C01/C02/C03
 * ================================================================ */
#define BSP_518P_HTemp_CMD  BSP_518P_C01_TEMP_CMD
#define BSP_518P_HTime_CMD  BSP_518P_C01_TIME_CMD
#define BSP_518P_CTemp_CMD  BSP_518P_C02_TEMP_CMD
#define BSP_518P_CTime_CMD  BSP_518P_C02_TIME_CMD
#define BSP_518P_LTemp_CMD  BSP_518P_C03_TEMP_CMD
#define BSP_518P_LTime_CMD  BSP_518P_C03_TIME_CMD
```

- [ ] **Step 3: 编译验证**

在 MDK-ARM IDE 中 Build，确认 `app_518p.c` 中对 `HTemp_CMD`/`HTime_CMD` 等的引用通过宏正常展开。

Expected: 0 errors, 0 warnings。

---

### Task 2: 更新 `param_map` 映射表

**Files:**
- Modify: `app/518p/bsp_518p.c`

- [ ] **Step 1: 删除旧 6 行段参数，插入 100 行新段参数**

在映射表中找到：

```c
    {BSP_518P_HTemp_CMD,  0x1A, 0x50, MUL10_ALWAYS},
    {BSP_518P_HTime_CMD,  0x1B, 0x51, MUL10_V9_ONLY},
    {BSP_518P_CTemp_CMD,  0x1C, 0x52, MUL10_ALWAYS},
    {BSP_518P_CTime_CMD,  0x1D, 0x53, MUL10_V9_ONLY},
    {BSP_518P_LTemp_CMD,  0x1E, 0x54, MUL10_ALWAYS},
    {BSP_518P_LTime_CMD,  0x1F, 0x55, MUL10_V9_ONLY},
};
```

替换为（100 行，按 n=1..50 每段两行，使用公式计算 V7/V9 地址）：

```c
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
    /* C31 */ {BSP_518P_C31_TEMP_CMD,  0x56, 0x8C, MUL10_ALWAYS},
    /* C31 */ {BSP_518P_C31_TIME_CMD,  0x57, 0x8D, MUL10_V9_ONLY},
    /* C32 */ {BSP_518P_C32_TEMP_CMD,  0x58, 0x8E, MUL10_ALWAYS},
    /* C32 */ {BSP_518P_C32_TIME_CMD,  0x59, 0x8F, MUL10_V9_ONLY},
    /* C33 */ {BSP_518P_C33_TEMP_CMD,  0x5A, 0x90, MUL10_ALWAYS},
    /* C33 */ {BSP_518P_C33_TIME_CMD,  0x5B, 0x91, MUL10_V9_ONLY},
    /* C34 */ {BSP_518P_C34_TEMP_CMD,  0x5C, 0x92, MUL10_ALWAYS},
    /* C34 */ {BSP_518P_C34_TIME_CMD,  0x5D, 0x93, MUL10_V9_ONLY},
    /* C35 */ {BSP_518P_C35_TEMP_CMD,  0x5E, 0x94, MUL10_ALWAYS},
    /* C35 */ {BSP_518P_C35_TIME_CMD,  0x5F, 0x95, MUL10_V9_ONLY},
    /* C36 */ {BSP_518P_C36_TEMP_CMD,  0x60, 0x96, MUL10_ALWAYS},
    /* C36 */ {BSP_518P_C36_TIME_CMD,  0x61, 0x97, MUL10_V9_ONLY},
    /* C37 */ {BSP_518P_C37_TEMP_CMD,  0x62, 0x98, MUL10_ALWAYS},
    /* C37 */ {BSP_518P_C37_TIME_CMD,  0x63, 0x99, MUL10_V9_ONLY},
    /* C38 */ {BSP_518P_C38_TEMP_CMD,  0x64, 0x9A, MUL10_ALWAYS},
    /* C38 */ {BSP_518P_C38_TIME_CMD,  0x65, 0x9B, MUL10_V9_ONLY},
    /* C39 */ {BSP_518P_C39_TEMP_CMD,  0x66, 0x9C, MUL10_ALWAYS},
    /* C39 */ {BSP_518P_C39_TIME_CMD,  0x67, 0x9D, MUL10_V9_ONLY},
    /* C40 */ {BSP_518P_C40_TEMP_CMD,  0x68, 0x9E, MUL10_ALWAYS},
    /* C40 */ {BSP_518P_C40_TIME_CMD,  0x69, 0x9F, MUL10_V9_ONLY},
    /* C41 */ {BSP_518P_C41_TEMP_CMD,  0x6A, 0xA0, MUL10_ALWAYS},
    /* C41 */ {BSP_518P_C41_TIME_CMD,  0x6B, 0xA1, MUL10_V9_ONLY},
    /* C42 */ {BSP_518P_C42_TEMP_CMD,  0x6C, 0xA2, MUL10_ALWAYS},
    /* C42 */ {BSP_518P_C42_TIME_CMD,  0x6D, 0xA3, MUL10_V9_ONLY},
    /* C43 */ {BSP_518P_C43_TEMP_CMD,  0x6E, 0xA4, MUL10_ALWAYS},
    /* C43 */ {BSP_518P_C43_TIME_CMD,  0x6F, 0xA5, MUL10_V9_ONLY},
    /* C44 */ {BSP_518P_C44_TEMP_CMD,  0x70, 0xA6, MUL10_ALWAYS},
    /* C44 */ {BSP_518P_C44_TIME_CMD,  0x71, 0xA7, MUL10_V9_ONLY},
    /* C45 */ {BSP_518P_C45_TEMP_CMD,  0x72, 0xA8, MUL10_ALWAYS},
    /* C45 */ {BSP_518P_C45_TIME_CMD,  0x73, 0xA9, MUL10_V9_ONLY},
    /* C46 */ {BSP_518P_C46_TEMP_CMD,  0x74, 0xAA, MUL10_ALWAYS},
    /* C46 */ {BSP_518P_C46_TIME_CMD,  0x75, 0xAB, MUL10_V9_ONLY},
    /* C47 */ {BSP_518P_C47_TEMP_CMD,  0x76, 0xAC, MUL10_ALWAYS},
    /* C47 */ {BSP_518P_C47_TIME_CMD,  0x77, 0xAD, MUL10_V9_ONLY},
    /* C48 */ {BSP_518P_C48_TEMP_CMD,  0x78, 0xAE, MUL10_ALWAYS},
    /* C48 */ {BSP_518P_C48_TIME_CMD,  0x79, 0xAF, MUL10_V9_ONLY},
    /* C49 */ {BSP_518P_C49_TEMP_CMD,  0x7A, 0xB0, MUL10_ALWAYS},
    /* C49 */ {BSP_518P_C49_TIME_CMD,  0x7B, 0xB1, MUL10_V9_ONLY},
    /* C50 */ {BSP_518P_C50_TEMP_CMD,  0x7C, 0xB2, MUL10_ALWAYS},
    /* C50 */ {BSP_518P_C50_TIME_CMD,  0x7D, 0xB3, MUL10_V9_ONLY},
};
```

地址验证：
- V7: C01_TEMP=0x1A, 每段+2, C30_TEMP=0x1A+58=0x54 ✓, C31_TEMP=0x56 (V7 无 C31~C50，地址会超出有效范围，但 user 说 V7 只有 30 段)
- V9: C01_TEMP=0x50, 每段+2, C50_TEMP=0x50+98=0xB2 ✓, C50_TIME=0xB3 ✓

**注意！** V7 C31~C50 的地址 0x56~0x7D 超出了 V7 手册定义的段参数范围。这些地址在原协议中可能有其他含义。需要后续确认是否标记为 0xFF（V7 不支持 31~50 段）。

- [ ] **Step 2: 更新 `_Static_assert` 中的引用**

将：

```c
typedef char __param_map_assert[(PARAM_MAP_ENTRY_COUNT == (BSP_518P_LTime_CMD + 1)) ? 1 : -1];
```

改为：

```c
typedef char __param_map_assert[(PARAM_MAP_ENTRY_COUNT == (BSP_518P_C50_TIME_CMD + 1)) ? 1 : -1];
```

- [ ] **Step 3: 编译验证**

在 MDK-ARM IDE 中 Build。

Expected: 0 errors, 0 warnings。`_Static_assert` 通过（100 个新枚举 + 原有非段参数 = 映射表条目数一致）。

---

### Task 3: 处理 V7 C31~C50 地址问题

**Files:**
- Modify: `app/518p/bsp_518p.c` 的映射表

- [ ] **Step 1: V7 C31~C50 的地址标为 0xFF（V7 不支持）**

V7 手册中寄存器 0x56 及之后不是段参数。将 Task 2 映射表 C31~C50 的 V7 地址从计算值改为 `0xFF`。

C31~C50 共 20 段 × 2 = 40 行，将 V7 列改为 `0xFF`：

例如：
```c
    /* C31 */ {BSP_518P_C31_TEMP_CMD,  0xFF, 0x8C, MUL10_ALWAYS},
    /* C31 */ {BSP_518P_C31_TIME_CMD,  0xFF, 0x8D, MUL10_V9_ONLY},
    /* C32 */ {BSP_518P_C32_TEMP_CMD,  0xFF, 0x8E, MUL10_ALWAYS},
    /* C32 */ {BSP_518P_C32_TIME_CMD,  0xFF, 0x8F, MUL10_V9_ONLY},
    /* ... */
    /* C50 */ {BSP_518P_C50_TEMP_CMD,  0xFF, 0xB2, MUL10_ALWAYS},
    /* C50 */ {BSP_518P_C50_TIME_CMD,  0xFF, 0xB3, MUL10_V9_ONLY},
```

这样在 V7 设备上调用 C31~C50 会返回 `BSP_518P_UNSUPPORTED_PARAM`。

- [ ] **Step 2: 编译验证**

Expected: 0 errors. 在 V7 设备上故意调用 `bsp_518p_write(handle, BSP_518P_C31_TEMP_CMD, 100.0, 500)` 应返回 `BSP_518P_UNSUPPORTED_PARAM`。

---

### Task 4: 新增 `bsp_518p_write_segment` BSP 层单段写入函数

**Files:**
- Modify: `app/518p/bsp_518p.h`（声明）
- Modify: `app/518p/bsp_518p.c`（实现）

新增一个 BSP 层便利函数，根据段号自动计算 `common_cmd_t` 并写入温度和时间的值。减少 app 层直接遍历枚举的复杂度。

```c
/**
 * @brief 写入指定段的温度和时间值
 * @param handle    设备句柄
 * @param seg_idx   段号（1~50），超出当前版本支持范围返回错误
 * @param temp      该段温度设定值（浮点，如 100.0）
 * @param time_val  该段时间值（uint16，如 30 分钟）
 * @param timeout_ms 单次写入超时
 * @return BSP_518P_OK 成功，其他为失败
 */
bsp_518p_result_t bsp_518p_write_segment(bsp_518p_handle_t *handle,
                                          uint8_t seg_idx,
                                          float temp,
                                          uint16_t time_val,
                                          uint32_t timeout_ms);
```

实现逻辑：

```c
bsp_518p_result_t bsp_518p_write_segment(bsp_518p_handle_t *handle,
                                          uint8_t seg_idx,
                                          float temp,
                                          uint16_t time_val,
                                          uint32_t timeout_ms)
{
    if (handle == NULL || seg_idx < 1 || seg_idx > 50)
        return BSP_518P_INVALID_PARAM;

    /* 计算段温度参数索引: C01_TEMP = 枚举基值 + (seg_idx-1)*2 */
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
```

**关键点**：`C01_TEMP_CMD` 和 `C01_TIME_CMD` 在枚举中相邻（`TEMP` 在前，`TIME` 在后，每个差值=1），所以 `*2` 就能算出正确的偏移。不需要查表——枚举值的顺序保证了这一点。

---

### Task 5: 新增 `app_518p_cmd_write_segments` app 层批量写入函数

**Files:**
- Modify: `app/518p/app_518p.h`（声明 + 新增结构体）
- Modify: `app/518p/app_518p.c`（实现）

**Step 1: 在 `app_518p.h` 中新增段数据结构体和函数声明**

在 `app_518p.h` 的 `app_518p_result_t` 枚举之后、函数声明之前插入：

```c
/* 单个程序段定义 */
typedef struct {
    float    temp;      /* 温度设定值（浮点，如 100.0） */
    uint16_t time_val;  /* 时间值（分钟） */
} app_518p_segment_t;

/* 最大段数 */
#define APP_518P_MAX_SEGMENTS  50
```

在函数声明区域（`app_518p_cmd_read_temp` 之后、`#endif` 之前）加入：

```c
app_518p_result_t app_518p_cmd_write_segments(uint8_t seg_count,
                                               const app_518p_segment_t *segs);
```

**Step 2: 在 `app_518p.c` 中实现批量写入函数**

在 `app_518p.c` 末尾（`app_518p_cmd_read_temp` 函数之后）加入：

```c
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

    /* 先确保 STOP 状态，设置 STEP=1 */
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

    /* 逐段写入温度和时间 */
    for (uint8_t i = 0; i < seg_count; i++)
    {
        uint8_t seg_idx = i + 1;  /* 段号从 1 开始 */

        if (bsp_518p_write_segment(&bsp_518p_handle, seg_idx,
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
```

---

### Task 6: 新增 shell 命令 `518p set program`

**Files:**
- Modify: `app/user_app/src/shell_commands.c`

在 `cmd_518p` 函数的 `set` 分支中，`selftun` 处理之后（约第 1227 行 `else` 之前），新增 `program` 子命令：

- [ ] **Step 1: 新增 `program` 子命令处理**

格式：`518p set program <段数> <t1> <time1> <t2> <time2> ...`

```c
            else if (strcmp(argv[2], "program") == 0)
            {
                if (argc < 5)
                {
                    cJSON_AddStringToObject(root, "error", "missing parameters");
                    cJSON_AddStringToObject(root, "Usage",
                        "518p set program <n> <t1> <m1> [... <tn> <mn>]");
                }
                else
                {
                    int count = atoi(argv[3]);
                    int max_seg = 50;
                    int valid = 1;

                    if (count < 1 || count > max_seg)
                    {
                        cJSON_AddStringToObject(root, "error",
                            "segment count out of range (1~50)");
                        valid = 0;
                    }
                    else if (argc < 4 + count * 2)
                    {
                        cJSON_AddStringToObject(root, "error",
                            "not enough parameters for segment count");
                        valid = 0;
                    }

                    if (valid)
                    {
                        app_518p_segment_t seg_array[APP_518P_MAX_SEGMENTS];

                        for (int i = 0; i < count; i++)
                        {
                            seg_array[i].temp     = atof(argv[4 + i * 2]);
                            seg_array[i].time_val = (uint16_t)atoi(argv[4 + i * 2 + 1]);
                        }

                        app_518p_result_t result =
                            app_518p_cmd_write_segments((uint8_t)count, seg_array);

                        if (result == APP_518P_OK)
                        {
                            g_sys.p518p.heating_active = true;
                            cJSON_AddNumberToObject(root, "seg_count", count);
                            cJSON_AddStringToObject(root, "message",
                                "Program segments written successfully");
                        }
                        else if (result == APP_518P_ERR_NOT_INITIALIZED)
                        {
                            cJSON_AddStringToObject(root, "error", "518P not initialized");
                        }
                        else if (result == APP_518P_ERR_MUTEX_TIMEOUT)
                        {
                            cJSON_AddStringToObject(root, "error", "518P mutex timeout");
                        }
                        else
                        {
                            cJSON_AddStringToObject(root, "error",
                                "Failed to write program segments");
                        }
                    }
                }
            }
```

- [ ] **Step 2: 更新 Usage 字符串**

将第 1080 行的 Usage 更新：

```c
cJSON_AddStringToObject(root, "Usage",
    "518p set <pid|stop|temp|reset|selftun|program>");
```

- [ ] **Step 3: 编译验证**

Expected: 0 errors, 0 warnings。

---

### 调用示例

```
518p set program 3 100.0 30 150.0 60 180.0 20
```

含义：写 3 段，C01=100.0°C/30分钟、C02=150.0°C/60分钟、C03=180.0°C/20分钟。

成功返回：
```json
{"info":"518p","cmd":"set","subcmd":"program","seg_count":3,"message":"Program segments written successfully"}
```

### Task 7: 最终验证

**Files:**
- 全部已修改文件

- [ ] **Step 1: 全量编译**

在 MDK-ARM IDE 中 Rebuild All。Expected: 0 errors, 0 warnings。

- [ ] **Step 2: 验证宏展开正确**

在编译时添加 `--cpp11` 或检查预处理输出，确认 `app_518p.c` 中的 `BSP_518P_HTemp_CMD` 被正确展开为 `BSP_518P_C01_TEMP_CMD`。

Expected: 无 "undefined identifier" 错误。

- [ ] **Step 3: 逻辑验证**

在 V9 518P 设备上：
1. 调用 `bsp_518p_write(handle, BSP_518P_C05_TEMP_CMD, 150.0, 500)` — 第 5 段温度设为 150.0 → 应成功写入寄存器 0x58 (= C05)
2. 调用 `bsp_518p_write(handle, BSP_518P_C05_TIME_CMD, 30.0, 500)` — 第 5 段时间 30 分钟 → 应成功写入寄存器 0x59 → ×10 后为 300
3. 调用 `bsp_518p_read(handle, BSP_518P_C05_TEMP_CMD, &val, 500)` → val 应为 1500 (150.0 × 10)

在 V7 518P 设备上：
1. 调用 `bsp_518p_write(handle, BSP_518P_C31_TEMP_CMD, 100.0, 500)` → 应返回 `BSP_518P_UNSUPPORTED_PARAM`
2. 调用旧的 `app_518p_cmd_set_stage_temp(100, 30, 150, 30, 0)` → 应正常工作（宏别名 → C01/C02/C03）

- [ ] **Step 4: 确认旧代码兼容**

在 MDK-ARM IDE 中 Rebuild All，`app_518p.c` 中所有 `HTemp_CMD`/`HTime_CMD`/`CTemp_CMD`/`CTime_CMD`/`LTemp_CMD`/`LTime_CMD` 引用应无编译错误。

---

### 影响范围总结

| 文件 | 改动 |
|------|------|
| `app/518p/bsp_518p.h` | 删除旧 6 个段枚举，新增 100 个 C01~C50 枚举；末尾加 6 个兼容宏；新增 `bsp_518p_write_segment` 声明 |
| `app/518p/bsp_518p.c` | 映射表删除 6 行 + 新增 100 行；V7 C31~C50 地址为 0xFF；更新 `_Static_assert` 引用；新增 `bsp_518p_write_segment` 实现 |
| `app/518p/app_518p.h` | 新增 `app_518p_segment_t` 结构体、`APP_518P_MAX_SEGMENTS` 宏、`app_518p_cmd_write_segments` 声明 |
| `app/518p/app_518p.c` | 新增 `app_518p_cmd_write_segments` 实现；旧 `app_518p_cmd_set_stage_temp` 和 `app_518p_cmd_self_tuning` **零改动**（宏自动兼容） |
| `app/user_app/src/shell_commands.c` | 新增 `518p set program` 子命令，支持 JSON 格式多段批量写入 |

净效果：+100 枚举值，+94 行映射表条目，零行为变化（对已有代码而言）。
