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
    "Power": "ON",
    "State": "Running",
    "Direction": "Up",
    "status": "ok"
}
```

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

#### 重置参数

```bash
518p set reset <sensor_type>
```

**参数说明：**

| 参数 | 类型 | 描述 |
|------|------|------|
| sensor_type | int | 温度传感器类型 (0=K型, 1=S型, 21=PT100) 高温烧结炉请选择选择S型温度传感器|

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
    "type": "alarm",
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

**字段说明：**

| 字段 | 类型 | 描述 |
|------|------|------|
| type | string | 固定为 `"alarm"`，标识该报文为报警主动上报 |
| code | int | 故障码数值（0-9），与故障码列表对应 |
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

**注意事项：**
- 故障发生后系统会自动停止加热，需排查原因后复位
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

