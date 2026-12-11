# Shell 命令 JSON 格式说明

## 命令列表

| 命令 | 功能 |
|------|------|
| sysinfo | 系统信息 |
| wind | 风速传感器 |
| led | LED 控制 |
| valve | 电磁阀控制 |
| vacuum | 真空泵控制 |
| current | 电流检测 |
| reboot | 系统重启 |
| max31855 | MAX31855 温度传感器 |
| limit | 限位开关 |
| motor | 直流电机控制 |
| bldcm | 无刷直流电机控制 |
| fan | 鼓风机控制 |
| tempctrl | 管道温度控制 |
| 518p | 518P 温控器控制 |
| time_sync | 设置和查询设备时间 |

---

## 命令详细说明

### 1. sysinfo - 系统信息

```bash
sysinfo
```

**JSON 输出：**

```json
{
    "info": "sysinfo",
    "Software_Version": "SCFV1.0.0",
    "Hardware_Version": "SCF1000-ZK01-V1.0",
    "Serial_Number": "SCF-0507FF35"
}
```

**字段说明：**

| 字段 | 类型 | 描述 |
|------|------|------|
| info | string | 命令标识 |
| Software_Version | string | 软件版本 |
| Hardware_Version | string | 硬件版本 |
| Serial_Number | string | 序列号 |

---

### 2. wind - 风速传感器

> 风速传感器，用于读取鼓风机管道的风速数据。

#### 查询风速

```bash
wind read
```

**JSON 输出：**

```json
{
    "info": "wind",
    "cmd": "read",
    "speed": "12.3m/s",
    "status": "ok"
}
```

#### 查询状态

```bash
wind status
```

**JSON 输出：**

```json
{
    "info": "wind",
    "cmd": "status",
    "status": "ok"
}
```

#### 错误响应 - 缺少参数

```json
{
    "info": "wind",
    "error": "missing command",
    "Usage": "wind <read|status>"
}
```

---

### 3. led - LED 控制

#### 控制 LED

```bash
led on
led off
led toggle
```

**JSON 输出：**

```json
{
    "info": "led",
    "cmd": "on",
    "status": "ok"
}
```

```json
{
    "info": "led",
    "cmd": "off",
    "status": "ok"
}
```

```json
{
    "info": "led",
    "cmd": "toggle",
    "status": "ok"
}
```

#### 错误响应

```json
{
    "info": "led",
    "error": "on"
}
```

---

### 4. valve - 电磁阀控制

> 电磁阀控制，用于控制两个电磁阀的开关状态。
> - PC0: 电磁阀1
> - PC1: 电磁阀2

#### 控制电磁阀

```bash
valve 1 on      # 打开电磁阀1
valve 1 off     # 关闭电磁阀1
valve 1 status  # 查看电磁阀1状态
valve 2 on      # 打开电磁阀2
valve 2 off     # 关闭电磁阀2
valve 2 status  # 查看电磁阀2状态
```

**JSON 输出：**

```json
{
    "info": "solenoid",
    "valve": "1",
    "cmd": "on",
    "status": "ok"
}
```

```json
{
    "info": "solenoid",
    "valve": "1",
    "cmd": "status",
    "state": "on",
    "status": "ok"
}
```

**字段说明：**

| 字段 | 类型 | 描述 |
|------|------|------|
| info | string | 命令标识 |
| valve | string | 电磁阀编号 (1或2) |
| cmd | string | 命令 (on/off/status) |
| state | string | 状态 (on/off) |
| status | string | 操作状态 |

---

### 5. vacuum - 真空泵控制

> 真空泵控制，用于控制真空泵的开关状态。
> - PC7: 真空泵

#### 控制真空泵

```bash
vacuum on      # 打开真空泵
vacuum off     # 关闭真空泵
vacuum status  # 查看真空泵状态
```

**JSON 输出：**

```json
{
    "info": "vacuum",
    "cmd": "on",
    "status": "ok"
}
```

```json
{
    "info": "vacuum",
    "cmd": "status",
    "state": "on",
    "status": "ok"
}
```

**字段说明：**

| 字段 | 类型 | 描述 |
|------|------|------|
| info | string | 命令标识 |
| cmd | string | 命令 (on/off/status) |
| state | string | 状态 (on/off) |
| status | string | 操作状态 |

---

### 6. current - 电流检测

> 电流传感器，用于读取设备总电流和功率等数据。

#### 读取电流

```bash
current read
```

**JSON 输出：**

```json
{
    "info": "current",
    "cmd": "read",
    "current": "1.25A",
    "status": "ok"
}
```

#### 读取所有数据

```bash
current all
```

**JSON 输出：**

```json
{
    "info": "current",
    "cmd": "all",
    "voltage": "220.123V",
    "current": "1.25A",
    "power": "275.15W",
    "status": "ok"
}
```

**字段说明：**

| 字段 | 类型 | 描述 |
|------|------|------|
| voltage | string | 电压值 |
| current | string | 电流值 |
| power | string | 功率值 |

---

### 7. reboot - 系统重启

```bash
reboot
```

**JSON 输出：**

```json
{
    "info": "reboot",
    "status": "ok"
}
```

---

### 8. max31855 - MAX31855 温度传感器

> MAX31855 热电偶温度传感器，用于读取管道温度数据。

#### 读取温度

```bash
max31855 read
```

**JSON 输出：**

```json
{
    "info": "max31855",
    "cmd": "read",
    "temperature": "25.50°C",
    "status": "ok"
}
```

#### 查询状态

```bash
max31855 status
```

**JSON 输出：**

```json
{
    "info": "max31855",
    "cmd": "status",
    "temperature": "25.50°C",
    "connection": "Thermocouple Connected",
    "result": "ok",
    "status": "ok"
}
```

#### 错误响应

```json
{
    "info": "max31855",
    "cmd": "read",
    "error": "read failed"
}
```

---

### 9. limit - 限位开关

> 限位开关，用于读取设备顶部散热门的开/关状态以及升降台的上限位和下限位状态。

```bash
limit status
```

**JSON 输出：**

```json
{
    "info": "limit",
    "cmd": "status",
    "DC_MOTOR_OFF": "ok",
    "DC_MOTOR_ON": "ok",
    "BRUSHLESS_UP": "ok",
    "BRUSHLESS_DOWN": "ok",
    "status": "ok"
}
```

**字段值：**

- `ok` - 限位开关未触发
- `triggered` - 限位开关已触发

---

### 10. motor / dc_motor - 直流电机控制

> 直流电机，用于控制设备顶部散热门的开启和关闭。

#### 开启电机

```bash
motor on
```

**成功响应：**

```json
{
    "info": "dc_motor",
    "cmd": "on",
    "message": "DC Motor turned on successfully"
}
```

**错误响应 - 限位开关阻止：**

```json
{
    "info": "dc_motor",
    "cmd": "on",
    "error": "DC Motor on blocked by limit switch (PB9)!"
}
```

#### 关闭电机

```bash
motor off
```

**成功响应：**

```json
{
    "info": "dc_motor",
    "cmd": "off",
    "message": "DC Motor turned off successfully"
}
```

**错误响应 - 限位开关阻止：**

```json
{
    "info": "dc_motor",
    "cmd": "off",
    "error": "DC Motor off blocked by limit switch (PB8)!"
}
```

#### 停止电机

```bash
motor stop
```

**JSON 输出：**

```json
{
    "info": "dc_motor",
    "cmd": "stop",
    "message": "DC Motor stopped successfully"
}
```

#### 查询状态

```bash
motor status
```

**JSON 输出：**

```json
{
    "info": "dc_motor",
    "cmd": "status",
    "State": "Running",
    "Command": "Motor is running",
    "status": "ok"
}
```

---

### 11. bldcm - 无刷直流电机控制

> 无刷直流电机，用于控制升降台的上升和下降。

#### 上升

```bash
bldcm up
```

**成功响应：**

```json
{
    "info": "bldcm",
    "cmd": "up",
    "message": "Brushless Motor moved up successfully"
}
```

**错误响应：**

```json
{
    "info": "bldcm",
    "cmd": "up",
    "error": "Brushless motor up blocked by limit switch (PE2)!"
}
```

#### 下降

```bash
bldcm down
```

**成功响应：**

```json
{
    "info": "bldcm",
    "cmd": "down",
    "message": "Brushless Motor moved down successfully"
}
```

#### 停止

```bash
bldcm stop
```

**JSON 输出：**

```json
{
    "info": "bldcm",
    "cmd": "stop",
    "message": "Brushless Motor stopped successfully"
}
```

#### 查询状态

```bash
bldcm status
```

**JSON 输出：**

```json
{
    "info": "bldcm",
    "cmd": "status",
    "speed_mm_s": 20.5,
    "encoder_counts": 312,
    "encoder_edges": 312,
    "invalid_transitions": 0,
    "edges_per_second": 320,
    "counts_per_rev": 156,
    "min_edges_per_second": 31,
    "timeout_ms": 60000,
    "encoder_sign": 1,
    "feedback_fault": 0,
    "position_valid": true,
    "height_mm": 20,
    "Power": "ON",
    "State": "Running",
    "Direction": "Up",
    "status": "ok"
}
```

**反馈字段说明：**

| 字段 | 类型 | 描述 |
|------|------|------|
| speed_mm_s | number / null | 升降速度大小，单位 mm/s，非负数，四舍五入后固定输出一位小数；无法提供有效速度时为 `null` |
| encoder_counts | number | 相对位置基准的带符号编码器计数，上升计数增加需现场确认相序及符号 |
| encoder_edges | number | 累计有效编码器边沿数 |
| invalid_transitions | number | 累计非法编码器跨态次数 |
| edges_per_second | number | 最近测速窗口内的有效边沿率，取整数，单位边沿/秒 |
| counts_per_rev | number | 输出轴每圈的四倍频计数，固件固定为 `156` |
| min_edges_per_second | number | 低速报警阈值，单位边沿/秒，`0` 表示未启用 |
| timeout_ms | number | 本次连续运行的超时阈值，单位 ms |
| encoder_sign | number | 编码器方向符号，固件固定为 `1` |
| feedback_fault | number | `0` 无故障；`1` 无反馈；`2` 持续低速；`3` 运行超时 |
| position_valid | boolean | 位置是否有效，需已建立位置基准 |
| height_mm | number / null | 相对下限位零点的高度估算，单位 mm；位置无效时为 `null` |

#### 查询升降速度

```bash
bldcm speed
```

**成功响应（数值为示例）：**

```json
{
    "info": "bldcm",
    "cmd": "speed",
    "speed_mm_s": 20.0,
    "status": "ok"
}
```

**速度无效时的响应：**

```json
{
    "info": "bldcm",
    "cmd": "speed",
    "speed_mm_s": null,
    "status": "ok"
}
```

**注意事项：**

- `bldcm status` 查询完整反馈，`bldcm speed` 仅查询速度；两者返回相同定义的速度字段。响应通过发起查询的串口返回，可每 100 ms 轮询。
- 测速约每 100 ms 更新一次，查询返回最近完成的统计窗口平均速度。测速窗口按实际经过时间计算；停机后的首个窗口可能包含停机前运动。若停车后无新边沿且监控任务正常运行，速度通常在约 100～200 ms 内变为 `0.0`，上位机轮询周期会增加显示延迟。
- 按输出轴每转炉膛移动 **10 mm** 换算：`speed_mm_s = 窗口有效边沿数 × 10000 / 窗口毫秒数 / counts_per_rev`。正反向均返回速度大小。
- 上电或启动后尚无完整窗口、清除故障后尚无完整窗口、窗口有非法跨态，或最新结果距今超过 2 秒时，`speed_mm_s=null`。
- 有效窗口内没有边沿时返回 `speed_mm_s=0.0`，该值本身不能证明电机正常；运行故障通过 `feedback_fault` 及第 17 节主动事件判断。
- 固件固定使用输出轴每圈 `156` 个有效边沿、每圈行程 `10 mm`，上电即可测速。最低边沿率为 `0`（低速判断关闭）、连续运行超时为 `60000 ms`、方向符号为 `1`，均由固件定义。
- 测速无需回零。完整状态示例已建立位置基准，累计有效边沿为 312，当前统计窗口为 100 ms、计入 32 个有效边沿，速度四舍五入后为 `20.5 mm/s`。

---

### 12. fan - 鼓风机控制

> 鼓风机，用于对管道进行吹风。

> **注意**：启动风扇前，必须先使用 `fan speed <value>` 设置速度。

#### 启动

```bash
fan start
```

**JSON 输出：**

```json
{
    "info": "fan",
    "cmd": "start",
    "message": "Fan started successfully"
}
```

#### 停止

```bash
fan stop
```

**JSON 输出：**

```json
{
    "info": "fan",
    "cmd": "stop",
    "message": "Fan stopped successfully"
}
```

#### 设置转速

```bash
fan speed 75
```

**JSON 输出：**

```json
{
    "info": "fan",
    "cmd": "speed",
    "value": 75,
    "message": "Fan speed set successfully"
}
```

**错误响应 - 转速超出范围：**

```json
{
    "info": "fan",
    "cmd": "speed",
    "error": "Speed must be 0-100"
}
```

#### 查询状态

```bash
fan status
```

**JSON 输出：**

```json
{
    "info": "fan",
    "cmd": "status",
    "Speed": "75",
    "State": "Running",
    "status": "ok"
}
```

---

### 13. tempctrl - 管道温度控制

> 管道温度控制器，用于控制管道内的温度。

#### 启动温控

```bash
tempctrl start
```

**JSON 输出：**

```json
{
    "info": "tempctrl",
    "cmd": "start",
    "message": "Temperature control started successfully"
}
```

#### 停止温控

```bash
tempctrl stop
```

**JSON 输出：**

```json
{
    "info": "tempctrl",
    "cmd": "stop",
    "message": "Fan stopped successfully"
}
```

#### 设置目标温度

```bash
tempctrl target 100.0
```

**JSON 输出：**

```json
{
    "info": "tempctrl",
    "cmd": "target",
    "value": 100,
    "message": "Target temperature set successfully"
}
```

#### 设置加热速率

```bash
tempctrl rate 6
```

**JSON 输出：**

```json
{
    "info": "tempctrl",
    "cmd": "rate",
    "message": "Heating rate set successfully"
}
```

#### 查询状态

```bash
tempctrl status
```

**JSON 输出：**

```json
{
    "info": "tempctrl",
    "cmd": "status",
    "Active": "Yes",
    "Current_Temperature": "45.20°C",
    "Final_Target_Temperature": "100.00°C",
    "Current_Target_Temperature": "55.00°C",
    "Heating_Rate": "6.0°C/min",
    "PID_Output": "75.50",
    "Heater_Enabled": "Yes",
    "Heater_Power": "75%",
    "status": "ok"
}
```

**字段说明：**

| 字段 | 类型 | 描述 |
|------|------|------|
| Active | string | 是否激活 |
| Current_Temperature | string | 当前温度 |
| Final_Target_Temperature | string | 最终目标温度 |
| Current_Target_Temperature | string | 当前目标温度 |
| Heating_Rate | string | 加热速率 |
| PID_Output | string | PID 输出 |
| Heater_Enabled | string | 加热器是否启用 |
| Heater_Power | string | 加热器功率 |

---

### 14. 518p - 518P 温控器控制

> 518P 温控器，用于对炉膛进行升温和温度监测。

#### 设置 PID 参数

```bash
518p set pid 10 20 30
```

**JSON 输出：**

```json
{
    "info": "518p",
    "cmd": "set",
    "subcmd": "pid",
    "message": "PID parameters set successfully"
}
```

#### 读取 PID 参数

```bash
518p ask pid
```

**JSON 输出：**

```json
{
    "info": "518p",
    "cmd": "ask",
    "subcmd": "pid",
    "Kp": "10.0",
    "Ki": "20.0",
    "Kd": "30.0"
}
```

#### 读取温度状态

```bash
518p ask temp
```

**JSON 输出：**

```json
{
    "info": "518p",
    "cmd": "ask",
    "subcmd": "temp",
    "PV": "45.20°C",
    "SV": "100.00°C",
    "Control_Status": 1
}
```

#### 停止温控

```bash
518p set stop
```

**JSON 输出：**

```json
{
    "info": "518p",
    "cmd": "set",
    "subcmd": "stop",
    "message": "Temperature control stopped"
}
```

#### 设置阶段温度

```bash
518p set temp 100.0 60 25.0 30 1
```

**JSON 输出：**

```json
{
    "info": "518p",
    "cmd": "set",
    "subcmd": "temp",
    "message": "Stage temperature set successfully"
}
```

**参数说明：**

| 参数 | 类型 | 描述 |
|------|------|------|
| htemp | int | 起始温度 (°C) |
| htime | uint16 | 升温时间 (分钟) |
| ctemp | int | 恒温温度 (°C) |
| ctime | uint16 | 恒温时间 (分钟) |
| mode | uint8 | 模式 (1=开始, 0=停止) |

#### 多段程序控制

> 一次性写入多段温度程序，每段由**目标温度**和**持续时间**组成。
> 系统会自动在末尾追加一段停止段（温度=最后一段温度，时间=-121）。
> 支持两种省略写法。

**格式：**

```bash
518p set program <t1> <m1> [<t2> <m2> ... <tn>] [<mn>]
```

**参数说明：**

| 参数 | 类型 | 描述 |
|------|------|------|
| t1..tn | float | 各段目标温度 (°C)，支持负数 |
| m1..mn | int16 | 各段持续时间 (分钟)，负数表示特殊含义（如 -121=停止） |

**用法 1：完整写法（最后一段有温度和时间）**

温度和时间成对提供，系统自动追加一段停止段。

```bash
518p set program 30 324 1000 250 1250 60 40 242
```

| 段 | 温度 | 时间 | 说明 |
|:--:|:----:|:----:|------|
| 1 | 30°C | 324 | 升温段（用户输入） |
| 2 | 1000°C | 250 | 升温段（用户输入） |
| 3 | 1250°C | 60 | 恒温段（用户输入） |
| 4 | 40°C | 242 | 降温段（用户输入） |
| 5 | 40°C | **-121** | **停止段（自动追加）** |

**用法 2：省略写法（最后只有一个温度值，无时间）**

多出一个单独的温度值，系统自动用该温度追加停止段。

```bash
518p set program 30 324 1000 250 1250 60 40
```

| 段 | 温度 | 时间 | 说明 |
|:--:|:----:|:----:|------|
| 1 | 30°C | 324 | 升温段（用户输入） |
| 2 | 1000°C | 250 | 升温段（用户输入） |
| 3 | 1250°C | 60 | 恒温段（用户输入） |
| 4 | 40°C | **-121** | **停止段（由最后的 40 自动生成）** |

**JSON 输出（成功）：**

```json
{
    "info": "518p",
    "cmd": "set",
    "subcmd": "program",
    "seg_count": 5,
    "message": "Program segments written successfully"
}
```

**JSON 输出（失败）：**

```json
{
    "info": "518p",
    "cmd": "set",
    "subcmd": "program",
    "error": "segment count out of range (1~50)"
}
```

```json
{
    "info": "518p",
    "cmd": "set",
    "subcmd": "program",
    "error": "518P not initialized"
}
```

```json
{
    "info": "518p",
    "cmd": "set",
    "subcmd": "program",
    "error": "Failed to write program segments"
}
```

**注意事项：**
- 最大支持 50 段（含自动追加的停止段）
- 最少需提供 1 个温度值
- 时间值为 **-121** 表示温控仪停止运行
- 旧版三段控制命令 `518p set temp` 仍然可用

#### 查询当前程序段

```bash
518p ask step
```

**JSON 输出：**

```json
{
    "info": "518p",
    "cmd": "ask",
    "subcmd": "step",
    "step": 3
}
```

**字段说明：**

| 字段 | 类型 | 描述 |
|------|------|------|
| step | int | 当前正在运行的程序段号（从 1 开始） |

#### 自整定

```bash
518p set selftun 100.0
```

**JSON 输出：**

```json
{
    "info": "518p",
    "cmd": "set",
    "subcmd": "selftun",
    "message": "Self-tuning started"
}
```

#### 升温前校验传感器类型

`518p set temp`、`518p set program` 和 `518p set selftun` 在启动前读回 518P 当前的传感器类型，V7 读取 `Sn`，V9 读取 `lnP`。期望值为下位机从 Flash 加载或最近一次保存成功的类型。Flash 可用且没有有效记录时，期望值为 S 型（`1`）。

| `error` | 含义 |
|---------|------|
| `sensor_type_mismatch` | 类型不一致，拒绝本次启动并上报故障码 `10`。响应中的 `expected` 和 `actual` 为整数，分别表示期望值和 518P 回读值。 |
| `sensor_type_read_failed` | 518P 类型读取失败或版本未知，拒绝本次启动。 |
| `sensor_type_storage_unavailable` | Flash 配置存储不可用，拒绝本次启动。 |
| `sensor_type_stop_pending` | 运行中发现传感器类型不符，518P 尚未确认停热，拒绝本次启动。 |

例如，下位机期望 S 型（`1`），518P 当前为 K 型（`0`）时，升温命令响应如下。

```json
{"info":"518p","cmd":"set","subcmd":"temp","error":"sensor_type_mismatch","expected":1,"actual":0}
```

下位机接到升温或自整定启动成功的应答后，每 60 秒复核一次传感器类型。确认 518P 已停止运行后结束本次巡检。回读失败记入运行日志。本次巡检发现类型不一致时，下位机立即请求停热并上报故障码 `10`。停热未确认时，监控任务继续重试，并拒绝新的升温和自整定命令。

#### 重置参数

```bash
518p set reset <sensor_type>
```

**参数说明：**

| 参数 | 类型 | 描述 |
|------|------|------|
| sensor_type | int | 温度传感器类型 (0=K型, 1=S型, 21=PT100) 高温烧结炉请选择选择S型温度传感器|

518P 参数重置成功后，下位机保存传感器类型到 Flash。保存失败时返回 `Parameters reset but failed to save sensor type`。

**JSON 输出：**

```json
{
    "info": "518p",
    "cmd": "set",
    "subcmd": "reset",
    "message": "Parameters reset to defaults"
}
```

---

## 15. 故障码主动上报

> 当安全监控模块（safety_monitor）检测到异常时，会主动发送 JSON 报文至上位机，无需上位机轮询。

**JSON 报文格式：**

```json
{
    "info": "alarm",
    "code": 1,
    "name": "518P_OFFLINE",
    "time": "2026-04-22 10:30:05",
    "message": "518P communication timeout, heater stopped"
}
```

**触发时机：**

| 故障码 | 触发条件 |
|--------|----------|
| 518P_OFFLINE | 518P communication timeout, heater stopped |
| 518P_SENSOR_ERR | 518P temperature sensor abnormal (out of range) |
| WIND_SPEED_LOW | Wind speed too low during heating, heater stopped |
| WIND_SENSOR_OFFLINE | Wind sensor offline timeout, heater stopped |
| LIMIT_SWITCH_ON | Door opened (ON limit) during heating, heater stopped |
| LIMIT_SWITCH_OFF | Door opened (OFF limit) during heating, heater stopped |
| LIMIT_SWITCH_BLDC_UP | Upper limit triggered during heating, heater stopped |
| LIMIT_SWITCH_BLDC_DOWN | Lower limit triggered during heating, heater stopped |
| LIMIT_SWITCH_STUCK | Both BLDC limit switches triggered simultaneously, possible switch fault |
| 518P_SENSOR_TYPE_MISMATCH | 升温或自整定启动前，或运行中巡检发现 518P 传感器类型与下位机期望值不一致 |

**字段说明：**

| 字段 | 类型 | 描述 |
|------|------|------|
| info | string | 固定为 `"alarm"`，结合数字字段 `code` 识别系统主动报警 |
| code | int | 故障码数值（0–10），与故障码列表对应 |
| name | string | 故障名称英文标识 |
| time | string | 故障发生时间，格式 `YYYY-MM-DD HH:MM:SS` |
| message | string | 故障描述信息（英文），描述触发原因 |

**故障码列表：**

| 数值 | 名称 | 含义 |
|------|------|------|
| 0 | NONE | 无故障 |
| 1 | 518P_OFFLINE | 518P 掉线 |
| 2 | 518P_SENSOR_ERR | 518P 温度传感器异常 |
| 3 | WIND_SPEED_LOW | 加热时风速过低 |
| 4 | WIND_SENSOR_OFFLINE | 风速计掉线 |
| 5 | LIMIT_SWITCH_ON | 加热时门打开（ON限位触发） |
| 6 | LIMIT_SWITCH_OFF | 加热时门打开（OFF限位触发） |
| 7 | LIMIT_SWITCH_BLDC_UP | 加热时上行程开关触发 |
| 8 | LIMIT_SWITCH_BLDC_DOWN | 加热时下行程开关触发 |
| 9 | LIMIT_SWITCH_STUCK | 限位开关故障（上下限位同时触发） |
| 10 | 518P_SENSOR_TYPE_MISMATCH | 518P 温度传感器类型不一致 |

**传感器类型不一致报警示例：**

```json
{"info":"alarm","code":10,"name":"518P_SENSOR_TYPE_MISMATCH","time":"2026-12-09 10:30:05","message":"518P sensor type mismatch: expected 1, actual 0"}
```

每次因类型不一致拒绝启动，或在运行中首次检出类型不一致时，下位机分别向 Linux 通信串口（UART4）和调试串口（UART5）排队发送一次报警，帧尾为 `\r\n`。运行中停热重试期间沿用该次报警。主动报警通过 `info="alarm"` 和数字字段 `code` 识别，`alarm status` 和 `alarm reset` 的响应通过各自的 `cmd` 字段识别。`alarm status` 可查询 `fault_code`，排查并统一传感器类型后可用 `alarm reset` 清除报警，再发送升温命令触发重新校验。

**注意事项：**
- 运行期间触发的加热联锁故障会停止加热。故障码 `10` 在启动前触发时拒绝本次启动，在运行中触发时请求停热。
- 故障发生和清除时均会写入 FlashDB 日志，供历史查询

---

## 16. 限位紧急停止事件主动上报

> 当限位监控任务检测到电机运行方向与限位触发方向一致时，会紧急停止对应电机，并主动发送 JSON 报文至上位机。报文格式与 shell 命令中限位阻挡响应格式一致。

**JSON 报文格式（每条报文以 `letter:/$` 结尾）：**

```json
{"info":"dc_motor","cmd":"off","message":"DC Motor off blocked by limit switch (PB8)!"}letter:/$
```

```json
{"info":"dc_motor","cmd":"on","message":"DC Motor on blocked by limit switch (PB9)!"}letter:/$
```

```json
{"info":"bldcm","cmd":"up","message":"Brushless motor up blocked by limit switch (PE2)!"}letter:/$
```

为兼容 Linux 解析，报文中 PE2 表示上限位、PE3 表示下限位；正式版实际输入分别为 PE15、PE14。命令拒绝回复与主动通知使用相同标号。


```json
{"info":"bldcm","cmd":"down","message":"Brushless motor down blocked by limit switch (PE3)!"}letter:/$
```

**字段说明：**

| 字段 | 类型 | 描述 |
|------|------|------|
| info | string | 电机标识：`"dc_motor"` 或 `"bldcm"` |
| cmd | string | 电机运行方向：`"on"` / `"off"`（直流电机），`"up"` / `"down"`（无刷电机） |
| message | string | 事件描述信息（英文） |

**触发条件：**

| info | cmd | 触发条件 |
|------|-----|----------|
| dc_motor | off | 直流电机关门方向运行时 OFF 限位(PB8)触发 |
| dc_motor | on | 直流电机开门方向运行时 ON 限位(PB9)触发 |
| bldcm | up | 无刷电机上升方向运行时上限位(PE2)触发 |
| bldcm | down | 无刷电机下降方向运行时下限位(PE3)触发 |

**注意事项：**
- 该 JSON 格式与 shell 命令被限位阻挡时的响应格式完全相同
- 该事件为正常的限位保护动作，不影响报警状态（`alarm_active`）
- 若在加热状态下触发限位，会额外触发加热连锁报警（参见第 15 节故障码）

---

## 17. 升降电机反馈故障停机事件主动上报

> 当升降电机运行过程中检测到无编码器反馈、持续低速或运行超时时，会先停止电机并锁存故障，再主动向 Linux 通信串口（UART4）和调试串口（UART5）各发送一次 JSON 报文。

**JSON 报文格式（每条报文以 `letter:/$` 结尾）：**

无编码器反馈：

```json
{"info":"bldcm","cmd":"fault","feedback_fault":1,"message":"Lift stopped: no encoder feedback"}letter:/$
```

持续低速：

```json
{"info":"bldcm","cmd":"fault","feedback_fault":2,"message":"Lift stopped: encoder speed below threshold"}letter:/$
```

运行超时：

```json
{"info":"bldcm","cmd":"fault","feedback_fault":3,"message":"Lift stopped: travel timeout"}letter:/$
```

**字段说明：**

| 字段 | 类型 | 描述 |
|------|------|------|
| info | string | 电机标识，固定为 `"bldcm"` |
| cmd | string | 事件类型，固定为 `"fault"`，表示升降电机故障停机 |
| feedback_fault | number | `1` 无反馈，`2` 持续低速，`3` 运行超时 |
| message | string | 英文故障描述 |

上位机按 `feedback_fault` 显示以下文案：

| 故障码 | 显示文案 |
|--------|----------|
| 1 | 设备异常，炉膛升降电机无编码反馈 |
| 2 | 设备异常，炉膛升降电机持续低速，已停机 |

**触发条件：**

| message | 触发条件 |
|---------|----------|
| Lift stopped: no encoder feedback | 启动后约 1.5 秒首次检查，若从启动至此没有有效编码器边沿则触发；此后每约 1 秒检查，统计窗口内没有有效边沿则触发 |
| Lift stopped: encoder speed below threshold | 约 1.5 秒启动宽限期结束后，连续两个约 500 ms 窗口的有效边沿率均低于 31 边沿/秒（约 2 mm/s），且两个窗口合计至少有一个有效边沿时触发。首两个窗口均满足时，约在启动后 2.5 秒触发 |
| Lift stopped: travel timeout | 本次连续运行达到配置时限且仍在运行，默认 60000 ms（60 秒）。重复启动和直接换向均沿用本次计时，停止后再次启动重新计时 |

**注意事项：**

- 该报文为主动事件通知，不需要上位机发送查询命令；同一次故障只主动上报一次。
- 停机动作先于串口通知执行。故障锁存后拒绝新的上升、下降命令，停止命令仍可使用。
- 可通过 `bldcm status` 查询同一 `feedback_fault` 字段，`0` 表示无故障。
- 排查故障后，在电机停止状态下执行 `bldcm clear` 清除故障；清除不会自动启动电机，需重新发送升降命令。
- 无反馈可能由电机未转、驱动异常或编码器接线异常等原因造成，不能仅凭该报文认定机械堵转。
- 此事件锁存的是升降电机反馈故障，不设置系统 `alarm_active`，也不通过此路径写入 FlashDB 故障日志或停止加热。
- 正常上下限位停车继续按第 16 节上报；低速阈值及运行超时时限需经实机验证。

---

## 18. time_sync - 设备时间同步

上位机通过 UART4 发送校时命令，串口参数为 `115200 8N1`。UART5 调试串口使用相同参数和命令格式。每条请求发送一行 ASCII 文本，末尾发送一个回车字节 `0x0D`。下位机在请求串口返回一行 JSON，帧尾为 `\r\n`。

### 设置设备时间

发送 `time_sync <year> <month> <day> <hour> <minute>`。各参数用空格分隔，下面一行发送后追加 `0x0D`。

```text
time_sync 2026 12 11 14 30
```

| 参数 | 类型 | 含义 |
|------|------|------|
| `year` | 整数 | 四位年份，`1970`～`2105` |
| `month` | 整数 | 月份，`1`～`12` |
| `day` | 整数 | 当月日期，按实际日历填写 |
| `hour` | 整数 | 小时，24 小时制，`0`～`23` |
| `minute` | 整数 | 分钟，`0`～`59` |

每次设置成功时，**秒数自动清零为 `00`**，随后由下位机每秒递增。请求使用上位机本地日期和时间，协议没有时区字段。成功响应示例中的 `time` 格式为 `YYYY/MM/DD HH:MM:SS`。

```json
{"info":"time_sync","cmd":"sync","status":"ok","time":"2026/12/11 14:30:00"}
```

参数数量、格式或日期时间无效时，返回 `info: "time_sync"`、`cmd: "sync"`、`error: "invalid time arguments"` 和 `Usage`。旧版 JSON 设置请求仍可使用。

### 查询设备时间

发送下面一行，末尾追加 `0x0D`。

```text
time_sync
```

```json
{"info":"time_sync","current_time":"2026/12/11 14:30:25","synced":"yes","Usage":"time_sync <year> <month> <day> <hour> <minute>"}
```

`synced` 为字符串。`"yes"` 表示本次开机后已成功校时，`"no"` 表示本次开机后尚未校时。设备重启后恢复为 `"no"`。

### 上位机发送周期

- 串口首次连接、重新连接或发现设备重启后，在下一个整分钟下发一次设置命令。查询返回 `"synced":"no"` 时也按此处理。
- 首次设置成功后，上位机在**每分钟的 `00` 秒**下发一次设置命令，参数取发送时的本地时间。比如 14:30:00 发送 `time_sync 2026 12 11 14 30`，14:31:00 发送 `time_sync 2026 12 11 14 31`。
- 校时周期由上位机计时。下位机收到设置或查询才返回时间，查询可按需发送。
- 每分钟校时可缩短下位机连续独立计时的时间。校时误差仍受上位机时间准确度、发送与处理延迟以及下位机软件定时器秒节拍影响。

---

## 通用错误响应格式

### 缺少参数

```json
{
    "info": "<command>",
    "error": "missing command",
    "Usage": "<command> <subcommand> [args]"
}
```

### 未知命令

```json
{
    "info": "<command>",
    "error": "unknown command"
}
```

### 未知子命令

```json
{
    "info": "<command>",
    "error": "unknown subcommand"
}
```

### 操作失败

```json
{
    "info": "<command>",
    "error": "<具体错误信息>"
}
```

---

## 修订历史

| 日期 | 修订内容 |
|------|----------|
| 2026/12/11 | 第 18 节补充 `time_sync` 设置、查询、串口帧格式和秒数清零行为。新增空格分隔的设置格式，上位机在每分钟 `00` 秒校时。 |
| 2026/12/11 | 第 15 节系统主动报警的标识字段由 `type` 更名为 `info`，值为 `"alarm"`。上位机需按 `info` 和数字字段 `code` 识别主动报警。 |
| 2026/12/09 | 增加升温和自整定期间的 60 秒传感器类型巡检、类型不一致停热及停热待确认响应。 |
| 2026/12/09 | 更新 518P 升温和自整定前的传感器类型校验。新增故障码 `10`、主动报警及拒绝启动响应。 |
| 2026/12/08 | 第 17 节在炉膛升降故障主动报文中新增数字字段 `feedback_fault`，并补充故障码 1、2 的上位机显示文案。 |
| 2026/12/08 | 第 11、17 节更新低速保护参数。启动宽限期为 1.5 秒，随后连续两个约 500 ms 窗口的有效边沿率低于 31 边沿/秒（约 2 mm/s），且两个窗口合计有有效边沿时，停机并上报故障码 2。 |

