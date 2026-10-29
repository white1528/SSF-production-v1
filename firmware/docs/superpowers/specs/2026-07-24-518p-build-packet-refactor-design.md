# 518P BSP: `build_packet` Switch 重构设计

## 概述

将 `bsp_518p_build_packet` 函数中两个巨大的 `switch` 语句（~110行）和
`bsp_518p_need_multiply_by_10` 中的三个独立数组（~50行）合并为一个**静态结构体查找表**，
实现单一数据源，同时修正两个 ×10 策略遗漏。

## 动机

### 当前问题

1. **双重维护负担**：V7 switch（34 case）和 V9 switch（53 case）分列两处，新增参数需同时修改通用枚举 + V7枚举 + V9枚举 + V7 switch + V9 switch + ×10数组，共6个位置
2. **×10策略分散**：`need_multiply_by_10` 用三个独立数组（`v9_time_params`、`temp_params`、`other_params`）做线性扫描，与 switch 中的地址映射无关联，容易遗漏
3. **静默错误**：switch 的 default case 回退到 `STEP_CMD`，非法参数不报错
4. **已发现两个 ×10 遗漏和一个地址错误**：
   - `Scb/Sc_CMD`（0x10）：V9 手册标注"单位同测量值"需要 ×10，但不在任何 ×10 数组中
   - `dF_CMD`（0x05）：V7=dF 需要 ×10，但不在 ×10 数组中
   - `At_CMD` V7 地址:当前代码为 0x1D（=t02），手册确认应为 0x06（=Ctrl）

### 设计目标

- **单一数据源**：新增参数只需在一张表中加一行
- **显式错误**：查表失败返回 `BSP_518P_UNSUPPORTED_PARAM`，不静默回退
- **编译期校验**：`_Static_assert` 确保表项数与枚举数一致
- **行为等价**：除上述三个修正外，不改变任何外部可观察行为

## 方案

采用**结构体查找表**方案（方案1），纯 ANSI C，零编译器兼容性风险。

### 核心数据结构

```c
typedef enum {
    MUL10_NEVER   = 0,  /* 整数/枚举，不乘10 */
    MUL10_ALWAYS  = 1,  /* V7和V9都需要×10 */
    MUL10_V9_ONLY = 2,  /* 仅V9需要×10 */
} mul10_policy_t;

typedef struct {
    bsp_518p_common_cmd_t common_cmd;   /* 版本无关的通用参数代号 */
    uint8_t               v7_addr;      /* V7寄存器地址，0xFF=不支持 */
    uint8_t               v9_addr;      /* V9寄存器地址，0xFF=不支持 */
    mul10_policy_t        mul10;        /* ×10策略 */
} bsp_518p_param_map_entry_t;
```

哨兵值约定：
- `v7_addr` / `v9_addr` 为 `0xFF` 表示该版本不支持此参数（V7/V9有效地址范围 0x00–0x55）
- 表以 `{0xFF, 0xFF, 0xFF, MUL10_NEVER}` 结尾哨兵

### 完整映射表

参数按 `bsp_518p_common_cmd_t` 枚举定义顺序排列，与 `518p_types.h` 对应便于 review。

| common_cmd | V7地址 | V9地址 | mul10 | 备注 |
|------------|:------:|:------:|:-----:|------|
| STEP | 0x00 | 0x2E | NEVER | |
| HIAL | 0x01 | 0x01 | ALWAYS | |
| LoAL | 0x02 | 0x02 | ALWAYS | |
| dHAL | 0x03 | 0x03 | ALWAYS | |
| dLAL | 0x04 | 0x04 | ALWAYS | |
| Loc | 0x19 | 0xFF | NEVER | V9不支持 |
| dF | 0x05 | 0x05 | ALWAYS | ← **修正** |
| Ctrl | 0x06 | 0x06 | NEVER | |
| Ctl | 0x0A | 0x0A | ALWAYS | |
| Sn | 0x0B | 0x0B | NEVER | |
| dlP | 0x0C | 0x0C | NEVER | |
| dlL | 0x0D | 0x0D | ALWAYS | |
| dlH | 0x0E | 0x0E | ALWAYS | |
| Sc | 0x10 | 0x10 | V9_ONLY | ← **修正** |
| Opt | 0x11 | 0x11 | NEVER | |
| OPL | 0x12 | 0x12 | NEVER | |
| OPH | 0x13 | 0x13 | NEVER | |
| ALP | 0x0F | 0x0F | NEVER | |
| CF | 0x14 | 0x14 | NEVER | |
| Addr | 0x16 | 0x16 | NEVER | |
| dL | 0x17 | 0x17 | NEVER | |
| Run | 0x18 | 0x15 | NEVER | |
| At | 0x06 | 0x1D | NEVER | ← **修正** V7=Ctrl, V9=At |
| P | 0x08 | 0x07 | V9_ONLY | |
| M5 | 0x07 | 0x08 | NEVER | |
| t | 0x09 | 0x09 | V9_ONLY | |
| IDN | 0x15 | 0x15 | NEVER | |
| STATE | 0x15 | 0x1B | NEVER | |
| HdAL | 0xFF | 0x03 | ALWAYS | V9独有 |
| LdAL | 0xFF | 0x04 | ALWAYS | V9独有 |
| AHYS | 0xFF | 0x05 | ALWAYS | V9独有 |
| AdlS | 0xFF | 0x23 | NEVER | V9独有 |
| nonc | 0xFF | 0x37 | NEVER | V9独有 |
| Srun | 0xFF | 0x1B | NEVER | V9独有 |
| Act | 0xFF | 0x22 | NEVER | V9独有 |
| CHYS | 0xFF | 0x1C | ALWAYS | V9独有 |
| lnP | 0xFF | 0x0B | NEVER | V9独有 |
| dPt | 0xFF | 0x0C | NEVER | V9独有 |
| ScL | 0xFF | 0x0D | ALWAYS | V9独有 |
| ScH | 0xFF | 0x0E | ALWAYS | V9独有 |
| Scb | 0xFF | 0x10 | V9_ONLY | V9独有 |
| FlLt | 0xFF | 0x17 | NEVER | V9独有 |
| Fru | 0xFF | 0x20 | NEVER | V9独有 |
| Aut | 0xFF | 0x24 | NEVER | V9独有 |
| OEF | 0xFF | 0x21 | ALWAYS | V9独有 |
| Et | 0xFF | 0x29 | NEVER | V9独有 |
| AF | 0xFF | 0x14 | NEVER | V9独有 |
| SPL | 0xFF | 0x1E | ALWAYS | V9独有 |
| SPH | 0xFF | 0x1F | ALWAYS | V9独有 |
| Pno | 0xFF | 0x2B | NEVER | V9独有 |
| PonP | 0xFF | 0x2C | NEVER | V9独有 |
| PAF | 0xFF | 0x2D | NEVER | V9独有 |
| I | 0xFF | 0x08 | NEVER | V9独有 |
| D | 0xFF | 0x09 | V9_ONLY | V9独有 |
| HTemp | 0x1A | 0x50 | ALWAYS | |
| HTime | 0x1B | 0x51 | V9_ONLY | |
| CTemp | 0x1C | 0x52 | ALWAYS | |
| CTime | 0x1D | 0x53 | V9_ONLY | |
| LTemp | 0x1E | 0x54 | ALWAYS | |
| LTime | 0x1F | 0x55 | V9_ONLY | |

### 函数改写

#### `bsp_518p_build_packet`

删除 155–264 行（两个 switch，~110行），替换为：

```c
/* 查表：通用参数 → 版本寄存器地址 */
uint8_t actual_param = 0xFF;
for (const bsp_518p_param_map_entry_t *p = param_map; p->common_cmd != 0xFF; p++)
{
    if (p->common_cmd == param)
    {
        actual_param = (handle->version == BSP_518P_VERSION_V7) ? p->v7_addr : p->v9_addr;
        break;
    }
}

/* 该版本不支持此参数（或参数代号非法） */
if (actual_param == 0xFF)
    return BSP_518P_UNSUPPORTED_PARAM;
```

其余部分（帧头 0x81/0x81、mode、param_value 赋值、负数编码、校验和）完全不动。

#### `bsp_518p_need_multiply_by_10`

删除当前三个数组 + 三个循环（第6–58行，~50行），替换为：

```c
static uint8_t bsp_518p_need_multiply_by_10(bsp_518p_handle_t *handle,
                                               bsp_518p_common_cmd_t param)
{
    for (const bsp_518p_param_map_entry_t *p = param_map; p->common_cmd != 0xFF; p++)
    {
        if (p->common_cmd == param)
        {
            if (p->mul10 == MUL10_ALWAYS)   return 1;
            if (p->mul10 == MUL10_V9_ONLY
                && handle->version == BSP_518P_VERSION_V9) return 1;
            return 0;
        }
    }
    return 0;  /* 未找到，保守返回不乘10 */
}
```

### 编译期校验

```c
/* 编译期断言：映射表条目数 == 通用参数枚举总数 */
#define PARAM_MAP_ENTRY_COUNT \
    (sizeof(param_map) / sizeof(param_map[0]) - 1)  /* -1 去掉哨兵 */
_Static_assert(PARAM_MAP_ENTRY_COUNT == (BSP_518P_LTime_CMD + 1),
    "param_map entry count must match bsp_518p_common_cmd_t enum count");
```

如果有人新增了 `common_cmd_t` 枚举值但忘记在映射表中加对应行，编译器直接报错。

## 错误码新增

```c
typedef enum {
    BSP_518P_OK = 0,
    BSP_518P_ERROR,
    BSP_518P_TIMEOUT,
    BSP_518P_INVALID_PARAM,         /* NULL指针等参数错误 */
    BSP_518P_UNSUPPORTED_PARAM,     /* 新增：参数合法但当前版本不支持 */
    BSP_518P_CHECKSUM_ERROR
} bsp_518p_result_t;
```

## 影响范围

| 文件 | 改动 | 行数变化 |
|------|------|:------:|
| `app/518p/bsp_518p.h` | 新增 `BSP_518P_UNSUPPORTED_PARAM` 错误码 | +1 |
| `app/518p/bsp_518p.c` | 新增 `mul10_policy_t` + `param_map_entry_t` + 映射表 + `_Static_assert` | ~60行 |
| | 重写 `build_packet`（删两个 switch，加查表循环） | -110 +15 |
| | 重写 `need_multiply_by_10`（删三个数组+循环，加查表循环） | -50 +15 |
| `app/518p/518p_types.h` | 无改动 | 0 |
| `app/518p/app_518p.c` | 无改动（接口不变） | 0 |

**净效果**：删 ~160 行，加 ~90 行，净减少 ~70 行代码。

## 行为修正

| # | 修正 | 影响 |
|---|------|------|
| ① | `Sc/Scb_CMD`（0x10）V9 下增加 ×10 | 修正遗漏，目前 `app_518p.c` 只写 `Scb=0.0` 未触发 |
| ② | `dF_CMD`（0x05）增加始终 ×10 | 修正遗漏，目前上层只用 `AHYS_CMD` 未触发 |
| ③ | `At_CMD` V7 地址从 0x1D → 0x06 | V7 手册 0x1D=t02，Ctrl 才是自整定寄存器。V7 中 At 和 Ctrl 都映射到 0x06 |
| ④ | 非法参数返回 `UNSUPPORTED_PARAM` | 原来静默写入 STEP_CMD，现在显式报错 |

## 测试策略

1. **编译期**：`_Static_assert` 确保映射表完整
2. **运行时**：对接 V9 518P 设备，运行 `app_518p_cmd_reset_params`（覆盖 ~30 个参数写入），确认全部 OK
3. **运行时**：对接 V7 518P 设备，同上
4. **异常路径**：故意用 V7 设备调用 V9 专属参数（如 `AHYS_CMD`），确认返回 `BSP_518P_UNSUPPORTED_PARAM`
5. **人工复核**：将新旧映射关系 diff 比对，逐一确认 55 个参数 × 2 版本 = 110 个地址映射

## 参考

- 宇电单回路测量控制仪表通讯协议说明 V9.3（2024-11-19）
- AI Bus 通讯协议说明 V7.0（2014-10-14）
- 项目代码：`app/518p/bsp_518p.c`、`app/518p/bsp_518p.h`、`app/518p/518p_types.h`
