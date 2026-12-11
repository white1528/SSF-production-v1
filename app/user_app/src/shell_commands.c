#include "FreeRTOS.h"
#include "task.h"
#include "bsp_heater.h"
/**
 * @file shell_commands.c
 * @brief 用户自定义shell命令
 * @author Your Name
 */

#include "shell.h"
#include "app_518p.h"
#include "safety_monitor.h"
#include "sys_params.h"
#include "flashdb_log.h"
#include "bsp_fan.h"
#include "bsp_max31855.h"
#include "bsp_motor.h"
#include "bsp_limit_switch.h"
#include "bsp_adc_current.h"
#include "bsp_solenoid.h"
#include "bsp_vacuum_pump.h"
#include "pipe_temp_ctrl.h"
#include "device_id.h"
#include "shell_port.h"
#include "cJSON.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>

// 声明鼓风机句柄 (需要在main.c中定义)
extern bsp_fan_handle_t fan_handle;

// 声明直流电机和无刷电机句柄
extern bsp_dc_motor_handle_t dc_motor_handle;
extern bsp_brushless_motor_handle_t brushless_motor_handle;


/**
 * @brief 系统信息命令
 * @param argc 参数数量
 * @param argv 参数数组
 * @return 命令执行结果
 */
static int cmd_sysinfo(int argc, char *argv[])
{
    Shell *shell = shellGetCurrent();

    uint8_t uid[12];
    char sn[32] = "SCF-";

    if (device_id_get_uid(uid))
    {
        device_id_generate_sn(uid, sn);
    }

    cJSON *root = cJSON_CreateObject();
    if (root == NULL)
    {
        shellPrint(shell, "Error: JSON create failed\r\n");
        return -1;
    }

    cJSON_AddStringToObject(root, "info", "sysinfo");
    cJSON_AddStringToObject(root, "Software_Version", "SCFV1.6.0");
    cJSON_AddStringToObject(root, "Hardware_Version", "SCF1000-ZK01-V1.6");
    cJSON_AddStringToObject(root, "Serial_Number", sn);

    char json_buf[256];
    memset(json_buf, 0, sizeof(json_buf));
    cJSON_PrintPreallocated(root, json_buf, sizeof(json_buf), 0);
    shellPrint(shell, "%s\r\n", json_buf);

    cJSON_Delete(root);

    return 0;
}

/**
 * @brief LED控制命令示例
 * @param argc 参数数量
 * @param argv 参数数组
 * @return 命令执行结果
 */
static int cmd_led(int argc, char *argv[])
{
    Shell *shell = shellGetCurrent();

    if (argc < 2)
    {
        cJSON *root = cJSON_CreateObject();
        cJSON_AddStringToObject(root, "info", "led");
        cJSON_AddStringToObject(root, "error", "missing command");
        cJSON_AddStringToObject(root, "Usage", "led <on|off|toggle>");

        char json_buf[256];
        memset(json_buf, 0, sizeof(json_buf));
        cJSON_PrintPreallocated(root, json_buf, sizeof(json_buf), 0);
        shellPrint(shell, "%s\r\n", json_buf);
        cJSON_Delete(root);
        return -1;
    }

    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "info", "led");
    cJSON_AddStringToObject(root, "cmd", argv[1]);

    if (strcmp(argv[1], "on") == 0)
    {
        cJSON_AddStringToObject(root, "status", "ok");
    }
    else if (strcmp(argv[1], "off") == 0)
    {
        cJSON_AddStringToObject(root, "status", "ok");
    }
    else if (strcmp(argv[1], "toggle") == 0)
    {
        cJSON_AddStringToObject(root, "status", "ok");
    }
    else
    {
        cJSON_AddStringToObject(root, "error", argv[1]);
    }

    char json_buf[256];
    memset(json_buf, 0, sizeof(json_buf));
    cJSON_PrintPreallocated(root, json_buf, sizeof(json_buf), 0);
    shellPrint(shell, "%s\r\n", json_buf);
    cJSON_Delete(root);

    return 0;
}

/**
 * @brief 电磁阀控制命令
 * @param argc 参数数量
 * @param argv 参数数组
 * @return 命令执行结果
 * @note PC0 -> 电磁阀1, PC1 -> 电磁阀2
 */
static int cmd_solenoid(int argc, char *argv[])
{
    Shell *shell = shellGetCurrent();

    if (argc < 3)
    {
        cJSON *root = cJSON_CreateObject();
        cJSON_AddStringToObject(root, "info", "solenoid");
        cJSON_AddStringToObject(root, "error", "missing command");
        cJSON_AddStringToObject(root, "Usage", "solenoid <1|2> <on|off|status>");

        char json_buf[256];
        memset(json_buf, 0, sizeof(json_buf));
        cJSON_PrintPreallocated(root, json_buf, sizeof(json_buf), 0);
        shellPrint(shell, "%s\r\n", json_buf);
        cJSON_Delete(root);
        return -1;
    }

    int valve_num = atoi(argv[1]);
    if (valve_num < 1 || valve_num > 2)
    {
        cJSON *root = cJSON_CreateObject();
        cJSON_AddStringToObject(root, "info", "solenoid");
        cJSON_AddStringToObject(root, "error", "invalid valve (1 or 2)");

        char json_buf[256];
        memset(json_buf, 0, sizeof(json_buf));
        cJSON_PrintPreallocated(root, json_buf, sizeof(json_buf), 0);
        shellPrint(shell, "%s\r\n", json_buf);
        cJSON_Delete(root);
        return -1;
    }

    solenoid_valve_t valve = (valve_num == 1) ? SOLENOID_VALVE_1 : SOLENOID_VALVE_2;

    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "info", "solenoid");
    cJSON_AddStringToObject(root, "valve", argv[1]);
    cJSON_AddStringToObject(root, "cmd", argv[2]);

    if (strcmp(argv[2], "on") == 0)
    {
        bsp_solenoid_on(valve);
        cJSON_AddStringToObject(root, "status", "ok");
    }
    else if (strcmp(argv[2], "off") == 0)
    {
        bsp_solenoid_off(valve);
        cJSON_AddStringToObject(root, "status", "ok");
    }
    else if (strcmp(argv[2], "status") == 0)
    {
        bool state = bsp_solenoid_get_state(valve);
        cJSON_AddStringToObject(root, "state", state ? "on" : "off");
        cJSON_AddStringToObject(root, "status", "ok");
    }
    else
    {
        cJSON_AddStringToObject(root, "error", "unknown command");
    }

    char json_buf[256];
    memset(json_buf, 0, sizeof(json_buf));
    cJSON_PrintPreallocated(root, json_buf, sizeof(json_buf), 0);
    shellPrint(shell, "%s\r\n", json_buf);
    cJSON_Delete(root);

    return 0;
}

/**
 * @brief 真空泵控制命令
 * @param argc 参数数量
 * @param argv 参数数组
 * @return 命令执行结果
 * @note PC7 -> 真空泵
 */
static int cmd_vacuum_pump(int argc, char *argv[])
{
    Shell *shell = shellGetCurrent();

    if (argc < 2)
    {
        cJSON *root = cJSON_CreateObject();
        cJSON_AddStringToObject(root, "info", "vacuum");
        cJSON_AddStringToObject(root, "error", "missing command");
        cJSON_AddStringToObject(root, "Usage", "vacuum <on|off|status>");

        char json_buf[256];
        memset(json_buf, 0, sizeof(json_buf));
        cJSON_PrintPreallocated(root, json_buf, sizeof(json_buf), 0);
        shellPrint(shell, "%s\r\n", json_buf);
        cJSON_Delete(root);
        return -1;
    }

    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "info", "vacuum");
    cJSON_AddStringToObject(root, "cmd", argv[1]);

    if (strcmp(argv[1], "on") == 0)
    {
        bsp_vacuum_pump_on();
        cJSON_AddStringToObject(root, "status", "ok");
    }
    else if (strcmp(argv[1], "off") == 0)
    {
        bsp_vacuum_pump_off();
        cJSON_AddStringToObject(root, "status", "ok");
    }
    else if (strcmp(argv[1], "status") == 0)
    {
        bool state = bsp_vacuum_pump_get_state();
        cJSON_AddStringToObject(root, "state", state ? "on" : "off");
        cJSON_AddStringToObject(root, "status", "ok");
    }
    else
    {
        cJSON_AddStringToObject(root, "error", "unknown command");
    }

    char json_buf[256];
    memset(json_buf, 0, sizeof(json_buf));
    cJSON_PrintPreallocated(root, json_buf, sizeof(json_buf), 0);
    shellPrint(shell, "%s\r\n", json_buf);
    cJSON_Delete(root);

    return 0;
}

/**
 * @brief 电流检测命令
 * @param argc 参数数量
 * @param argv 参数数组
 * @return 命令执行结果
 * @note PC4 (ADC1_IN14): 5V = 200A
 */
static int cmd_current(int argc, char *argv[])
{
    Shell *shell = shellGetCurrent();

    if (argc < 2)
    {
        cJSON *root = cJSON_CreateObject();
        cJSON_AddStringToObject(root, "info", "current");
        cJSON_AddStringToObject(root, "error", "missing command");
        cJSON_AddStringToObject(root, "Usage", "current <read|all>");

        char json_buf[256];
        memset(json_buf, 0, sizeof(json_buf));
        cJSON_PrintPreallocated(root, json_buf, sizeof(json_buf), 0);
        shellPrint(shell, "%s\r\n", json_buf);
        cJSON_Delete(root);
        return -1;
    }

    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "info", "current");
    cJSON_AddStringToObject(root, "cmd", argv[1]);

    if (strcmp(argv[1], "read") == 0)
    {
        float current = bsp_current_read();
        char current_str[16];
        snprintf(current_str, sizeof(current_str), "%.2fA", current);
        cJSON_AddStringToObject(root, "current", current_str);
        cJSON_AddStringToObject(root, "status", "ok");
    }
    else if (strcmp(argv[1], "all") == 0)
    {
        bsp_current_data_t data;
        bsp_current_read_all(&data);
        float power = 220.0f * data.current;

        char voltage_str[16];
        char current_str[16];
        char power_str[16];
        snprintf(voltage_str, sizeof(voltage_str), "%.3fV", data.voltage);
        snprintf(current_str, sizeof(current_str), "%.2fA", data.current);
        snprintf(power_str, sizeof(power_str), "%.2fW", power);

        cJSON_AddStringToObject(root, "voltage", voltage_str);
        cJSON_AddStringToObject(root, "current", current_str);
        cJSON_AddStringToObject(root, "power", power_str);
        cJSON_AddStringToObject(root, "status", "ok");
    }
    else
    {
        cJSON_AddStringToObject(root, "error", "unknown command");
    }

    char json_buf[512];
    memset(json_buf, 0, sizeof(json_buf));
    cJSON_PrintPreallocated(root, json_buf, sizeof(json_buf), 0);
    shellPrint(shell, "%s\r\n", json_buf);
    cJSON_Delete(root);

    return 0;
}

/**
 * @brief 重启系统命令
 * @param argc 参数数量
 * @param argv 参数数组
 * @return 命令执行结果
 */
static int cmd_reboot(int argc, char *argv[])
{
    Shell *shell = shellGetCurrent();

    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "info", "reboot");
    cJSON_AddStringToObject(root, "status", "ok");

    char json_buf[256];
    memset(json_buf, 0, sizeof(json_buf));
    cJSON_PrintPreallocated(root, json_buf, sizeof(json_buf), 0);
    shellPrint(shell, "%s\r\n", json_buf);
    cJSON_Delete(root);

    vTaskDelay(100);

    NVIC_SystemReset();

    return 0;
}

/**
 * @brief MAX31855温度传感器命令
 * @param argc 参数数量
 * @param argv 参数数组
 * @return 命令执行结果
 */
static int cmd_max31855(int argc, char *argv[])
{
    Shell *shell = shellGetCurrent();

    if (argc < 2)
    {
        cJSON *root = cJSON_CreateObject();
        cJSON_AddStringToObject(root, "info", "max31855");
        cJSON_AddStringToObject(root, "error", "missing command");
        cJSON_AddStringToObject(root, "Usage", "max31855 <read|status>");

        char json_buf[256];
        memset(json_buf, 0, sizeof(json_buf));
        cJSON_PrintPreallocated(root, json_buf, sizeof(json_buf), 0);
        shellPrint(shell, "%s\r\n", json_buf);
        cJSON_Delete(root);
        return -1;
    }

    max31855_temperature_t temperature;
    max31855_result_t result = bsp_max31855_read_temperature(&temperature);

    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "info", "max31855");
    cJSON_AddStringToObject(root, "cmd", argv[1]);

    if (result != MAX31855_OK && result != MAX31855_ERROR_NO_THERMOCOUPLE)
    {
        cJSON_AddStringToObject(root, "error", "read failed");
    }
    else
    {
        char temp_str[16];
        snprintf(temp_str, sizeof(temp_str), "%.2f", temperature.temperature_celsius);
        cJSON_AddStringToObject(root, "temperature", temp_str);

        if (strcmp(argv[1], "read") == 0)
        {
            cJSON_AddStringToObject(root, "status", "ok");
        }
        else if (strcmp(argv[1], "status") == 0)
        {
            const char *conn_str = (temperature.status == MAX31855_STATUS_OK) ?
                                   "Thermocouple Connected" : "No Thermocouple";
            cJSON_AddStringToObject(root, "connection", conn_str);

            if (temperature.fault != 0)
            {
                cJSON_AddStringToObject(root, "result", "fault");
                cJSON_AddStringToObject(root, "status", "ok");
            }
            else
            {
                cJSON_AddStringToObject(root, "result", "ok");
                cJSON_AddStringToObject(root, "status", "ok");
            }
        }
    }

    char json_buf[256];
    memset(json_buf, 0, sizeof(json_buf));
    cJSON_PrintPreallocated(root, json_buf, sizeof(json_buf), 0);
    shellPrint(shell, "%s\r\n", json_buf);
    cJSON_Delete(root);

    return 0;
}

/**
 * @brief 限位开关读取命令
 * @param argc 参数数量
 * @param argv 参数数组
 * @return 命令执行结果
 */
static int cmd_limit(int argc, char *argv[])
{
    Shell *shell = shellGetCurrent();
    limit_switch_state_t states[LIMIT_SWITCH_MAX];

    if (argc < 2)
    {
        cJSON *root = cJSON_CreateObject();
        cJSON_AddStringToObject(root, "info", "limit");
        cJSON_AddStringToObject(root, "error", "missing command");
        cJSON_AddStringToObject(root, "Usage", "limit <read|status>");

        char json_buf[256];
        memset(json_buf, 0, sizeof(json_buf));
        cJSON_PrintPreallocated(root, json_buf, sizeof(json_buf), 0);
        shellPrint(shell, "%s\r\n", json_buf);
        cJSON_Delete(root);
        return -1;
    }

    bsp_limit_switch_read_all(states);

    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "info", "limit");
    cJSON_AddStringToObject(root, "cmd", argv[1]);

    cJSON_AddStringToObject(root, "DC_MOTOR_OFF",
        states[DC_MOTOR_LIMIT_OFF] == LIMIT_SWITCH_TRIGGERED ? "triggered" : "ok");
    cJSON_AddStringToObject(root, "DC_MOTOR_ON",
        states[DC_MOTOR_LIMIT_ON] == LIMIT_SWITCH_TRIGGERED ? "triggered" : "ok");
    cJSON_AddStringToObject(root, "BRUSHLESS_UP",
        states[BRUSHLESS_MOTOR_LIMIT_UP] == LIMIT_SWITCH_TRIGGERED ? "triggered" : "ok");
    cJSON_AddStringToObject(root, "BRUSHLESS_DOWN",
        states[BRUSHLESS_MOTOR_LIMIT_DOWN] == LIMIT_SWITCH_TRIGGERED ? "triggered" : "ok");
    cJSON_AddStringToObject(root, "status", "ok");

    char json_buf[256];
    memset(json_buf, 0, sizeof(json_buf));
    cJSON_PrintPreallocated(root, json_buf, sizeof(json_buf), 0);
    shellPrint(shell, "%s\r\n", json_buf);
    cJSON_Delete(root);

    return 0;
}

/**
 * @brief 直流电机控制命令
 * @param argc 参数数量
 * @param argv 参数数组
 * @return 命令执行结果
 */
static int cmd_dc_motor(int argc, char *argv[])
{
    Shell *shell = shellGetCurrent();

    if (argc < 2)
    {
        cJSON *root = cJSON_CreateObject();
        cJSON_AddStringToObject(root, "info", "dc_motor");
        cJSON_AddStringToObject(root, "error", "missing command");
        cJSON_AddStringToObject(root, "Usage", "motor <on|off|stop|status>");

        char json_buf[256];
        memset(json_buf, 0, sizeof(json_buf));
        cJSON_PrintPreallocated(root, json_buf, sizeof(json_buf), 0);
        shellPrint(shell, "%s\r\n", json_buf);
        cJSON_Delete(root);
        return -1;
    }

    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "info", "dc_motor");
    cJSON_AddStringToObject(root, "cmd", argv[1]);

    if (strcmp(argv[1], "on") == 0)
    {
        if (!bsp_dc_motor_check_limit(DC_MOTOR_ON))
        {
            cJSON_AddStringToObject(root, "message", "DC Motor on blocked by limit switch (PB9)!");
        }
        else
        {
            motor_result_t result = bsp_dc_motor_control(&dc_motor_handle, DC_MOTOR_ON, 100);
            if (result == MOTOR_OK)
            {
                cJSON_AddStringToObject(root, "message", "DC Motor turned on successfully");
            }
            else
            {
                cJSON_AddStringToObject(root, "error", "Failed to control DC motor");
            }
        }
    }
    else if (strcmp(argv[1], "off") == 0)
    {
        if (!bsp_dc_motor_check_limit(DC_MOTOR_OFF))
        {
            cJSON_AddStringToObject(root, "message", "DC Motor off blocked by limit switch (PB8)!");
        }
        else
        {
            motor_result_t result = bsp_dc_motor_control(&dc_motor_handle, DC_MOTOR_OFF, 100);
            if (result == MOTOR_OK)
            {
                cJSON_AddStringToObject(root, "message", "DC Motor turned off successfully");
            }
            else
            {
                cJSON_AddStringToObject(root, "error", "Failed to control DC motor");
            }
        }
    }
    else if (strcmp(argv[1], "stop") == 0)
    {
        motor_result_t result = bsp_dc_motor_stop(&dc_motor_handle);
        if (result == MOTOR_OK)
        {
            cJSON_AddStringToObject(root, "message", "DC Motor stopped successfully");
        }
        else
        {
            cJSON_AddStringToObject(root, "error", "Failed to stop DC motor");
        }
    }
    else if (strcmp(argv[1], "status") == 0)
    {
        motor_state_t state;
        dc_motor_cmd_t command;
        uint8_t speed;

        motor_result_t result = bsp_dc_motor_get_status(&dc_motor_handle, &state, &command, &speed);
        if (result == MOTOR_OK)
        {
            cJSON_AddStringToObject(root, "State", state == MOTOR_STATE_RUNNING ? "Running" : "Stopped");
            cJSON_AddStringToObject(root, "Command",
                state == MOTOR_STATE_RUNNING ? "Motor is running" : "Motor is stopped");
            cJSON_AddStringToObject(root, "status", "ok");
        }
        else
        {
            cJSON_AddStringToObject(root, "error", "Failed to get DC motor status");
        }
    }
    else
    {
        cJSON_AddStringToObject(root, "error", "unknown command");
    }

    char json_buf[256];
    memset(json_buf, 0, sizeof(json_buf));
    cJSON_PrintPreallocated(root, json_buf, sizeof(json_buf), 0);
    shellPrint(shell, "%s\r\n", json_buf);
    cJSON_Delete(root);

    return 0;
}

/**
 * @brief 鼓风机控制命令
 * @param argc 参数数量
 * @param argv 参数数组
 * @return 命令执行结果
 */
static int cmd_fan(int argc, char *argv[])
{
    Shell *shell = shellGetCurrent();

    if (argc < 2)
    {
        cJSON *root = cJSON_CreateObject();
        cJSON_AddStringToObject(root, "info", "fan");
        cJSON_AddStringToObject(root, "error", "missing command");
        cJSON_AddStringToObject(root, "Usage", "fan <start|stop|speed|status>");

        char json_buf[256];
        memset(json_buf, 0, sizeof(json_buf));
        cJSON_PrintPreallocated(root, json_buf, sizeof(json_buf), 0);
        shellPrint(shell, "%s\r\n", json_buf);
        cJSON_Delete(root);
        return -1;
    }

    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "info", "fan");
    cJSON_AddStringToObject(root, "cmd", argv[1]);

    if (strcmp(argv[1], "start") == 0)
    {
        fan_result_t result = bsp_fan_start(&fan_handle);
        if (result == FAN_OK)
        {
            cJSON_AddStringToObject(root, "message", "Fan started successfully");
        }
        else
        {
            cJSON_AddStringToObject(root, "error", "Failed to start fan");
        }
    }
    else if (strcmp(argv[1], "stop") == 0)
    {
        fan_result_t result = bsp_fan_stop(&fan_handle);
        if (result == FAN_OK)
        {
            cJSON_AddStringToObject(root, "message", "Fan stopped successfully");
        }
        else
        {
            cJSON_AddStringToObject(root, "error", "Failed to stop fan");
        }
    }
    else if (strcmp(argv[1], "speed") == 0)
    {
        if (argc < 3)
        {
            cJSON_AddStringToObject(root, "error", "missing speed value");
            cJSON_AddStringToObject(root, "Usage", "fan speed <0-100>");
        }
        else
        {
            uint8_t speed = (uint8_t)atoi(argv[2]);
            if (speed > 100)
            {
                cJSON_AddStringToObject(root, "error", "Speed must be 0-100");
            }
            else
            {
                fan_result_t result = bsp_fan_set_speed(&fan_handle, speed);
                if (result == FAN_OK)
                {
                    cJSON_AddNumberToObject(root, "value", speed);
                    cJSON_AddStringToObject(root, "message", "Fan speed set successfully");
                }
                else
                {
                    cJSON_AddStringToObject(root, "error", "Failed to set fan speed");
                }
            }
        }
    }
    else if (strcmp(argv[1], "status") == 0)
    {
        fan_status_t status;
        fan_result_t result = bsp_fan_get_status(&fan_handle, &status);
        if (result == FAN_OK)
        {
            char speed_str[16];
            snprintf(speed_str, sizeof(speed_str), "%d", status.speed_percent);
            cJSON_AddStringToObject(root, "Speed", speed_str);
            cJSON_AddStringToObject(root, "State", status.is_running ? "Running" : "Stopped");
        }
        else
        {
            cJSON_AddStringToObject(root, "error", "Failed to get fan status");
        }
    }
    else
    {
        cJSON_AddStringToObject(root, "error", "unknown command");
    }

    char json_buf[256];
    memset(json_buf, 0, sizeof(json_buf));
    cJSON_PrintPreallocated(root, json_buf, sizeof(json_buf), 0);
    shellPrint(shell, "%s\r\n", json_buf);
    cJSON_Delete(root);

    return 0;
}

/**
 * @brief 无刷电机控制命令
 * @param argc 参数数量
 * @param argv 参数数组
 * @return 命令执行结果
 */
/* Shared speed representation for status and the dedicated read command. */
static void lift_add_speed_json(cJSON *root, const bsp_lift_status_t *fb)
{
    if (fb->speed_mm_s >= 0.0)
    {
        char speed[32];
        snprintf(speed, sizeof(speed), "%.1f", fb->speed_mm_s);
        cJSON_AddRawToObject(root, "speed_mm_s", speed);
    }
    else cJSON_AddNullToObject(root, "speed_mm_s");
}

static int cmd_brushless(int argc, char *argv[])
{
    Shell *shell = shellGetCurrent();

    if (argc < 2)
    {
        cJSON *root = cJSON_CreateObject();
        cJSON_AddStringToObject(root, "info", "bldcm");
        cJSON_AddStringToObject(root, "error", "missing command");
        cJSON_AddStringToObject(root, "Usage", "bldcm <up|down|stop|status|speed|clear>");

        char json_buf[768];
        memset(json_buf, 0, sizeof(json_buf));
        cJSON_PrintPreallocated(root, json_buf, sizeof(json_buf), 0);
        shellPrint(shell, "%s\r\n", json_buf);
        cJSON_Delete(root);
        return -1;
    }

    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "info", "bldcm");
    cJSON_AddStringToObject(root, "cmd", argv[1]);

    if (strcmp(argv[1], "up") == 0)
    {
        if (!bsp_brushless_motor_check_limit(MOTOR_DIR_UP))
        {
            cJSON_AddStringToObject(root, "message", "Brushless motor up blocked by limit switch (PE2)!");
        }
        else
        {
            motor_result_t result = bsp_brushless_motor_start(&brushless_motor_handle, MOTOR_DIR_UP);
            if (result == MOTOR_OK)
            {
                cJSON_AddStringToObject(root, "message", "Brushless Motor moved up successfully");
            }
            else
            {
                cJSON_AddStringToObject(root, "error", "Failed to control brushless motor");
            }
        }
    }
    else if (strcmp(argv[1], "down") == 0)
    {
        if (!bsp_brushless_motor_check_limit(MOTOR_DIR_DOWN))
        {
            cJSON_AddStringToObject(root, "message", "Brushless motor down blocked by limit switch (PE3)!");
        }
        else
        {
            motor_result_t result = bsp_brushless_motor_start(&brushless_motor_handle, MOTOR_DIR_DOWN);
            if (result == MOTOR_OK)
            {
                cJSON_AddStringToObject(root, "message", "Brushless Motor moved down successfully");
            }
            else
            {
                cJSON_AddStringToObject(root, "error", "Failed to control brushless motor");
            }
        }
    }
    else if (strcmp(argv[1], "stop") == 0)
    {
        motor_result_t result = bsp_brushless_motor_stop(&brushless_motor_handle);
        if (result == MOTOR_OK)
        {
            cJSON_AddStringToObject(root, "message", "Brushless Motor stopped successfully");
        }
        else
        {
            cJSON_AddStringToObject(root, "error", "Failed to stop brushless motor");
        }
    }
    else if (strcmp(argv[1], "clear") == 0) {
        cJSON_AddStringToObject(root,"status",bsp_lift_clear_fault()?"ok":"rejected");
    }
    else if (strcmp(argv[1], "speed") == 0)
    {
        bsp_lift_status_t fb; bsp_lift_get_status(&fb);
        lift_add_speed_json(root, &fb);
        cJSON_AddStringToObject(root, "status", "ok");
    }
    else if (strcmp(argv[1], "status") == 0)
    {
        motor_state_t state;
        motor_dir_t direction;
        bool power;

        motor_result_t result = bsp_brushless_motor_get_status(&brushless_motor_handle, &state, &direction, &power);
        if (result == MOTOR_OK)
        {
            bsp_lift_status_t fb; bsp_lift_get_status(&fb);
            lift_add_speed_json(root, &fb);
            cJSON_AddNumberToObject(root,"encoder_counts",fb.counts);
            cJSON_AddNumberToObject(root,"encoder_edges",fb.edges);
            cJSON_AddNumberToObject(root,"invalid_transitions",fb.invalid_transitions);
            cJSON_AddNumberToObject(root,"edges_per_second",fb.edges_per_second);
            cJSON_AddNumberToObject(root,"counts_per_rev",fb.counts_per_rev);
            cJSON_AddNumberToObject(root,"min_edges_per_second",fb.min_edges);
            cJSON_AddNumberToObject(root,"timeout_ms",fb.timeout_ms);
            cJSON_AddNumberToObject(root,"encoder_sign",fb.direction_sign);
            cJSON_AddNumberToObject(root,"feedback_fault",fb.fault);
            cJSON_AddBoolToObject(root,"position_valid",fb.homed && fb.counts_per_rev);
            if(fb.homed && fb.counts_per_rev) cJSON_AddNumberToObject(root,"height_mm",(double)fb.counts*10.0/fb.counts_per_rev);
            else cJSON_AddNullToObject(root,"height_mm");
            cJSON_AddStringToObject(root, "Power", power ? "ON" : "OFF");
            cJSON_AddStringToObject(root, "State", state == MOTOR_STATE_RUNNING ? "Running" : "Stopped");
            cJSON_AddStringToObject(root, "Direction",
                direction == MOTOR_DIR_UP ? "Up" : "Down");
            cJSON_AddStringToObject(root, "status", "ok");
        }
        else
        {
            cJSON_AddStringToObject(root, "error", "Failed to get brushless motor status");
        }
    }
    else
    {
        cJSON_AddStringToObject(root, "error", "unknown command");
    }

    char json_buf[768];
    memset(json_buf, 0, sizeof(json_buf));
    cJSON_PrintPreallocated(root, json_buf, sizeof(json_buf), 0);
    shellPrint(shell, "%s\r\n", json_buf);
    cJSON_Delete(root);

    return 0;
}

/**
 * @brief 管道温度控制命令
 * @param argc 参数数量
 * @param argv 参数数组
 * @return 命令执行结果
 */
static int cmd_pipe_temp_ctrl(int argc, char *argv[])
{
    Shell *shell = shellGetCurrent();

    if (argc < 2)
    {
        cJSON *root = cJSON_CreateObject();
        cJSON_AddStringToObject(root, "info", "tempctrl");
        cJSON_AddStringToObject(root, "error", "missing command");
        cJSON_AddStringToObject(root, "Usage",
            "tempctrl <start|stop|target|rate|pid|status|getpid>");

        char json_buf[256];
        memset(json_buf, 0, sizeof(json_buf));
        cJSON_PrintPreallocated(root, json_buf, sizeof(json_buf), 0);
        shellPrint(shell, "%s\r\n", json_buf);
        cJSON_Delete(root);
        return -1;
    }

    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "info", "tempctrl");
    cJSON_AddStringToObject(root, "cmd", argv[1]);

    if (strcmp(argv[1], "start") == 0)
    {
        pipe_temp_ctrl_start();
        cJSON_AddStringToObject(root, "status", "ok");
        cJSON_AddStringToObject(root, "message", "Temperature control started");
    }
    else if (strcmp(argv[1], "stop") == 0)
    {
        pipe_temp_ctrl_stop();
        cJSON_AddStringToObject(root, "status", "ok");
        cJSON_AddStringToObject(root, "message", "Temperature control stopped");
    }
    else if (strcmp(argv[1], "target") == 0)
    {
        if (argc < 3)
        {
            cJSON_AddStringToObject(root, "error", "missing temperature value");
            cJSON_AddStringToObject(root, "Usage", "tempctrl target <temperature>");
        }
        else
        {
            float target_temp = atof(argv[2]);
            pipe_temp_ctrl_set_target(target_temp);
            cJSON_AddNumberToObject(root, "value", target_temp);
            cJSON_AddStringToObject(root, "status", "ok");
            cJSON_AddStringToObject(root, "message", "Target temperature set");
        }
    }
    else if (strcmp(argv[1], "rate") == 0)
    {
        if (argc < 3)
        {
            cJSON_AddStringToObject(root, "error", "missing rate value");
            cJSON_AddStringToObject(root, "Usage", "tempctrl rate <0|3|6|9>");
        }
        else
        {
            int rate_value = atoi(argv[2]);
            if (rate_value == 0 || rate_value == 3 ||
                rate_value == 6 || rate_value == 9)
            {
                pipe_temp_ctrl_set_rate((float)rate_value);
                cJSON_AddNumberToObject(root, "value", rate_value);
                cJSON_AddStringToObject(root, "status", "ok");
                cJSON_AddStringToObject(root, "message", "Heating rate set");
            }
            else
            {
                cJSON_AddStringToObject(root, "error",
                    "Invalid heating rate. Use 0, 3, 6, or 9");
            }
        }
    }
    else if (strcmp(argv[1], "pid") == 0)
    {
        if (argc < 5)
        {
            cJSON_AddStringToObject(root, "error", "missing parameters");
            cJSON_AddStringToObject(root, "Usage", "tempctrl pid <kp> <ki> <kd>");
        }
        else
        {
            float kp = atof(argv[2]);
            float ki = atof(argv[3]);
            float kd = atof(argv[4]);
            pipe_temp_ctrl_set_pid(kp, ki, kd);
            cJSON_AddStringToObject(root, "status", "ok");
            char msg[64];
            snprintf(msg, sizeof(msg),
                "Kp=%.2f, Ki=%.2f, Kd=%.2f PID parameters set", kp, ki, kd);
            cJSON_AddStringToObject(root, "message", msg);
        }
    }
    else if (strcmp(argv[1], "getpid") == 0)
    {
        float kp, ki, kd;
        pipe_temp_ctrl_get_pid(&kp, &ki, &kd);
        cJSON_AddNumberToObject(root, "p", kp);
        cJSON_AddNumberToObject(root, "i", ki);
        cJSON_AddNumberToObject(root, "d", kd);
        cJSON_AddStringToObject(root, "status", "ok");
    }
    else if (strcmp(argv[1], "status") == 0)
    {
        pipe_temp_status_t st;
        pipe_temp_ctrl_get_status(&st);

        char buf[32];
        if (st.current_temp <= -998.0f) {
            cJSON_AddStringToObject(root, "Current_Temperature", "N/A");
        } else {
            snprintf(buf, sizeof(buf), "%.2f", st.current_temp);
            cJSON_AddStringToObject(root, "Current_Temperature", buf);
        }
        snprintf(buf, sizeof(buf), "%.2f", st.target_temp);
        cJSON_AddStringToObject(root, "Final_Target_Temperature", buf);
        snprintf(buf, sizeof(buf), "%.2f", st.step_temp);
        cJSON_AddStringToObject(root, "Current_Target_Temperature", buf);
        snprintf(buf, sizeof(buf), "%.1f", st.heating_rate);
        cJSON_AddStringToObject(root, "Heating_Rate", buf);
        snprintf(buf, sizeof(buf), "%.2f", st.pid_output);
        cJSON_AddStringToObject(root, "PID_Output", buf);
        cJSON_AddStringToObject(root, "Heater_Enabled",
            st.heater_enabled ? "Yes" : "No");
        snprintf(buf, sizeof(buf), "%u%%", st.heater_power);
        cJSON_AddStringToObject(root, "Heater_Power", buf);
        cJSON_AddStringToObject(root, "Active",
            st.state == PIPE_CTRL_HEATING ? "Yes" : "No");
        cJSON_AddStringToObject(root, "status", "ok");
    }
    else
    {
        cJSON_AddStringToObject(root, "error", "unknown command");
    }

    char json_buf[512];
    memset(json_buf, 0, sizeof(json_buf));
    cJSON_PrintPreallocated(root, json_buf, sizeof(json_buf), 0);
    shellPrint(shell, "%s\r\n", json_buf);
    cJSON_Delete(root);

    return 0;
}

static bool check_518p_sensor_type(cJSON *root)
{
    uint16_t expected, actual;
    switch (safety_518p_check_sensor_type(&expected, &actual))
    {
        case SENSOR_TYPE_MATCH:
            return true;
        case SENSOR_TYPE_MISMATCH:
            cJSON_AddStringToObject(root, "error", "sensor_type_mismatch");
            cJSON_AddNumberToObject(root, "expected", expected);
            cJSON_AddNumberToObject(root, "actual", actual);
            break;
        case SENSOR_TYPE_STORAGE_UNAVAILABLE:
            cJSON_AddStringToObject(root, "error", "sensor_type_storage_unavailable");
            break;
        case SENSOR_TYPE_READ_FAILED:
            cJSON_AddStringToObject(root, "error", "sensor_type_read_failed");
            break;
        case SENSOR_TYPE_STOP_PENDING:
            cJSON_AddStringToObject(root, "error", "sensor_type_stop_pending");
            break;
    }
    return false;
}

static bool check_518p_heating_status(cJSON *root)
{
    sys_518p_status_t status = sys_get_518p_status();
    if (status == SYS_518P_STATUS_FAULT)
        cJSON_AddStringToObject(root, "error", "518p_fault");
    else if (status == SYS_518P_STATUS_SENSOR_ERR)
        cJSON_AddStringToObject(root, "error", "Temperature sensor abnormal, heating rejected");
    else
        return true;
    return false;
}

/** @brief 518P 控制器命令 */
static int cmd_518p(int argc, char *argv[])
{
    Shell *shell = shellGetCurrent();

    if (argc < 2)
    {
        cJSON *root = cJSON_CreateObject();
        cJSON_AddStringToObject(root, "info", "518p");
        cJSON_AddStringToObject(root, "error", "missing command");
        cJSON_AddStringToObject(root, "Usage", "518p <set|ask> <subcommand>");

        char json_buf[256];
        memset(json_buf, 0, sizeof(json_buf));
        cJSON_PrintPreallocated(root, json_buf, sizeof(json_buf), 0);
        shellPrint(shell, "%s\r\n", json_buf);
        cJSON_Delete(root);
        return -1;
    }

    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "info", "518p");
    cJSON_AddStringToObject(root, "cmd", argv[1]);

    bool locked = safety_518p_lock();
    if (!locked)
    {
        cJSON_AddStringToObject(root, "error", "518P busy");
    }
    else if (argc >= 3 && strcmp(argv[1], "set") == 0 && strcmp(argv[2], "stop") != 0 &&
             !safety_518p_sensor_restore_done())
    {
        cJSON_AddStringToObject(root, "error", "518P sensor type restore pending");
    }
    else if (strcmp(argv[1], "set") == 0)
    {
        if (argc < 3)
        {
            cJSON_AddStringToObject(root, "error", "missing subcommand");
            cJSON_AddStringToObject(root, "Usage", "518p set <pid|stop|temp|reset|selftun|program>");
        }
        else
        {
            cJSON_AddStringToObject(root, "subcmd", argv[2]);

            if (strcmp(argv[2], "pid") == 0)
            {
                if (argc < 6)
                {
                    cJSON_AddStringToObject(root, "error", "missing parameters");
                    cJSON_AddStringToObject(root, "Usage", "518p set pid <kp> <ki> <kd>");
                }
                else
                {
                    float kp = atof(argv[3]);
                    float ki = atof(argv[4]);
                    float kd = atof(argv[5]);

                    app_518p_result_t result = app_518p_cmd_write_pid(kp, ki, kd);
                    if (result == APP_518P_OK)
                    {
                        cJSON_AddStringToObject(root, "message", "PID parameters set successfully");
                    }
                    else if (result == APP_518P_ERR_PROTECTION_TRIGGERED)
                    {
                        cJSON_AddStringToObject(root, "error", "Temperature protection triggered! Cannot set PID.");
                    }
                    else
                    {
                        cJSON_AddStringToObject(root, "error", "Failed to set PID parameters");
                    }
                }
            }
            else if (strcmp(argv[2], "stop") == 0)
            {
                if (safety_518p_stop_locked())
                {
                    cJSON_AddStringToObject(root, "message", "Temperature control stopped");
                }
                else
                {
                    cJSON_AddStringToObject(root, "error", "Failed to stop temperature control");
                }
            }
            else if (strcmp(argv[2], "temp") == 0)
            {
                if (argc < 8)
                {
                    cJSON_AddStringToObject(root, "error", "missing parameters");
                    cJSON_AddStringToObject(root, "Usage", "518p set temp <htemp> <htime> <ctemp> <ctime> <mode>");
                }
                else if (check_518p_sensor_type(root) && check_518p_heating_status(root))
                {
                    float htemp = atof(argv[3]);
                    uint16_t htime = (uint16_t)atoi(argv[4]);
                    float ctemp = atof(argv[5]);
                    uint16_t ctime = (uint16_t)atoi(argv[6]);
                    uint8_t mode = (uint8_t)atoi(argv[7]);

                    app_518p_result_t result = app_518p_cmd_set_stage_temp(htemp, htime, ctemp, ctime, mode);
                    if (result == APP_518P_OK)
                    {
                        safety_518p_track_start(false);
                        cJSON_AddStringToObject(root, "message", "Stage temperature set successfully");
                    }
                    else if (result == APP_518P_ERR_PROTECTION_TRIGGERED)
                    {
                        cJSON_AddStringToObject(root, "error", "Temperature protection triggered! Cannot set temperature.");
                    }
                    else
                    {
                        cJSON_AddStringToObject(root, "error", "Failed to set stage temperature");
                    }
                }
            }
            else if (strcmp(argv[2], "reset") == 0)
            {
                if (argc < 4)
                {
                    cJSON_AddStringToObject(root, "error", "missing sensor type parameter");
                    cJSON_AddStringToObject(root, "Usage", "518p set reset <sensor_type>");
                }
                else
                {
                    char *end;
                    long sensor_type = strtol(argv[3], &end, 10);
                    if (end == argv[3] || *end != '\0' || !safety_518p_sensor_type_valid(sensor_type))
                    {
                        cJSON_AddStringToObject(root, "error", "Invalid sensor type");
                    }
                    else if (app_518p_cmd_reset_params((uint16_t)sensor_type) != APP_518P_OK)
                    {
                        cJSON_AddStringToObject(root, "error", "Failed to reset parameters");
                    }
                    else if (!safety_518p_save_sensor_type((uint16_t)sensor_type))
                    {
                        cJSON_AddStringToObject(root, "error", "Parameters reset but failed to save sensor type");
                    }
                    else
                    {
                        cJSON_AddStringToObject(root, "message", "Parameters reset to defaults");
                    }
                }
            }
            else if (strcmp(argv[2], "selftun") == 0)
            {
                if (argc < 4)
                {
                    cJSON_AddStringToObject(root, "error", "missing temperature parameter");
                    cJSON_AddStringToObject(root, "Usage", "518p set selftun <temperature>");
                }
                else if (check_518p_sensor_type(root) && check_518p_heating_status(root))
                {
                    float temp = atof(argv[3]);
                    app_518p_result_t result = app_518p_cmd_self_tuning(temp);
                    if (result == APP_518P_OK)
                    {
                        safety_518p_track_start(true);
                        cJSON_AddStringToObject(root, "message", "Self-tuning started");
                    }
                    else if (result == APP_518P_ERR_PROTECTION_TRIGGERED)
                    {
                        cJSON_AddStringToObject(root, "error", "Temperature protection triggered! Cannot start self-tuning.");
                    }
                    else
                    {
                        cJSON_AddStringToObject(root, "error", "Failed to start self-tuning");
                    }
                }
            }
            else if (strcmp(argv[2], "program") == 0)
            {
                int val_count = argc - 3;
                if (val_count < 1)
                {
                    cJSON_AddStringToObject(root, "error", "missing parameters");
                    cJSON_AddStringToObject(root, "Usage",
                        "518p set program <t1> <m1> [<t2> <m2> ... <tn>]");
                }
                else
                {
                    int pair_count = val_count / 2;   /* 完整温度+时间对 */
                    int has_extra  = val_count % 2;   /* 最后一个单独温度 */
                    int total_segs = pair_count + 1;  /* 总是追加一段停止段 */

                    if (total_segs > APP_518P_MAX_SEGMENTS)
                    {
                        cJSON_AddStringToObject(root, "error",
                            "segment count out of range (1~50)");
                    }
                    else if (check_518p_sensor_type(root))
                    {
                        app_518p_segment_t seg_array[APP_518P_MAX_SEGMENTS];

                        /* 解析完整对 */
                        for (int i = 0; i < pair_count; i++)
                        {
                            seg_array[i].temp     = atof(argv[3 + i * 2]);
                            seg_array[i].time_val = (int16_t)atoi(argv[3 + i * 2 + 1]);
                        }

                        /* 确定停止段的目标温度 */
                        float stop_temp;
                        if (has_extra)
                            stop_temp = atof(argv[argc - 1]);      /* 单独温度值 */
                        else
                            stop_temp = seg_array[pair_count - 1].temp; /* 最后一段温度 */

                        /* 追加停止段 */
                        seg_array[pair_count].temp     = stop_temp;
                        seg_array[pair_count].time_val = -121;

                        app_518p_result_t result =
                            app_518p_cmd_write_segments((uint8_t)total_segs, seg_array);

                        if (result == APP_518P_OK)
                        {
                            safety_518p_track_start(false);
                            cJSON_AddNumberToObject(root, "seg_count", total_segs);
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
            else
            {
                cJSON_AddStringToObject(root, "error", "unknown subcommand");
            }
        }
    }
    else if (strcmp(argv[1], "ask") == 0)
    {
        if (argc < 3)
        {
            cJSON_AddStringToObject(root, "error", "missing subcommand");
            cJSON_AddStringToObject(root, "Usage", "518p ask <pid|temp|step>");
        }
        else
        {
            cJSON_AddStringToObject(root, "subcmd", argv[2]);

            if (strcmp(argv[2], "pid") == 0)
            {
                float kp = 0.0f, ki = 0.0f, kd = 0.0f;
                app_518p_result_t result = app_518p_cmd_read_pid(&kp, &ki, &kd);
                if (result == APP_518P_OK)
                {
                    char kp_str[16], ki_str[16], kd_str[16];
                    snprintf(kp_str, sizeof(kp_str), "%.1f", kp);
                    snprintf(ki_str, sizeof(ki_str), "%.1f", ki);
                    snprintf(kd_str, sizeof(kd_str), "%.1f", kd);
                    cJSON_AddStringToObject(root, "Kp", kp_str);
                    cJSON_AddStringToObject(root, "Ki", ki_str);
                    cJSON_AddStringToObject(root, "Kd", kd_str);
                }
                else
                {
                    cJSON_AddStringToObject(root, "error", "Failed to read PID parameters");
                }
            }
            else if (strcmp(argv[2], "temp") == 0 || strcmp(argv[2], "status") == 0)
            {
                float pv = 0.0f, sv = 0.0f;
                uint8_t ctrl = 0;
                sys_get_518p_last_read(&pv, &sv, &ctrl);
                char pv_str[16];
                char sv_str[16];
                snprintf(pv_str, sizeof(pv_str), "%.2f", pv);
                snprintf(sv_str, sizeof(sv_str), "%.2f", sv);
                cJSON_AddStringToObject(root, "PV", pv_str);
                cJSON_AddStringToObject(root, "SV", sv_str);
                cJSON_AddNumberToObject(root, "Control_Status", ctrl);
            }
            else if (strcmp(argv[2], "step") == 0)
            {
                uint8_t step = 0;
                app_518p_result_t result = app_518p_cmd_read_step(&step);
                if (result == APP_518P_OK)
                {
                    cJSON_AddNumberToObject(root, "step", step);
                }
                else
                {
                    cJSON_AddStringToObject(root, "error", "Failed to read current step");
                }
            }
            else
            {
                cJSON_AddStringToObject(root, "error", "unknown subcommand");
            }
        }
    }
    else
    {
        cJSON_AddStringToObject(root, "error", "unknown command");
    }

    if (locked)
        safety_518p_unlock();

    char json_buf[512];
    memset(json_buf, 0, sizeof(json_buf));
    cJSON_PrintPreallocated(root, json_buf, sizeof(json_buf), 0);
    shellPrint(shell, "%s\r\n", json_buf);
    cJSON_Delete(root);

    return 0;
}

/* ==================== 系统时间校时命令 ==================== */

static bool parse_u32_arg(const char *arg, uint32_t *out);

/**
 * @brief 时间同步命令
 *        无参数时查询时间，有五个参数时按年月日时分校时。
 * @param argc 参数数量
 * @param argv 参数数组
 * @return 命令执行结果
 */
static int cmd_time_sync(int argc, char *argv[])
{
    static const char usage[] = "time_sync <year> <month> <day> <hour> <minute>";
    Shell *shell = shellGetCurrent();

    if (argc < 2)
    {
        /* 无参数时显示当前时间 */
        char time_buf[64];
        sys_time_get_string(time_buf, sizeof(time_buf));

        cJSON *root = cJSON_CreateObject();
        cJSON_AddStringToObject(root, "info", "time_sync");
        cJSON_AddStringToObject(root, "current_time", time_buf);
        cJSON_AddStringToObject(root, "synced", g_sys.time.synced ? "yes" : "no");
        cJSON_AddStringToObject(root, "Usage", usage);

        char json_buf[256];
        memset(json_buf, 0, sizeof(json_buf));
        cJSON_PrintPreallocated(root, json_buf, sizeof(json_buf), 0);
        shellPrint(shell, "%s\r\n", json_buf);
        cJSON_Delete(root);
        return 0;
    }

    bool legacy_json = argc == 2 && argv[1][0] == '{';
    uint32_t year, month, day, hour, minute;
    bool ok = legacy_json ? sys_time_sync_from_json(argv[1]) :
        (argc == 6 && parse_u32_arg(argv[1], &year) && parse_u32_arg(argv[2], &month) &&
         parse_u32_arg(argv[3], &day) && parse_u32_arg(argv[4], &hour) &&
         parse_u32_arg(argv[5], &minute) && sys_time_set(year, month, day, hour, minute));

    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "info", "time_sync");
    cJSON_AddStringToObject(root, "cmd", "sync");

    if (ok) {
        char time_buf[64];
        sys_time_get_string(time_buf, sizeof(time_buf));
        cJSON_AddStringToObject(root, "status", "ok");
        cJSON_AddStringToObject(root, "time", time_buf);
    } else {
        cJSON_AddStringToObject(root, "error", legacy_json ? "invalid JSON format" : "invalid time arguments");
        cJSON_AddStringToObject(root, "Usage", usage);
    }

    char json_buf[256];
    memset(json_buf, 0, sizeof(json_buf));
    cJSON_PrintPreallocated(root, json_buf, sizeof(json_buf), 0);
    shellPrint(shell, "%s\r\n", json_buf);
    cJSON_Delete(root);

    return ok ? 0 : -1;
}

/* ==================== 报警复位/查询命令 ==================== */

/**
 * @brief 报警命令
 * @param argc 参数数量
 * @param argv 参数数组
 * @return 命令执行结果
 * @note 用法: alarm <status|reset>
 *        - alarm status: 查询当前报警状态
 *        - alarm reset:  复位报警，清除故障码
 */
static int cmd_alarm(int argc, char *argv[])
{
    Shell *shell = shellGetCurrent();

    if (argc < 2)
    {
        cJSON *root = cJSON_CreateObject();
        cJSON_AddStringToObject(root, "info", "alarm");
        cJSON_AddStringToObject(root, "error", "missing command");
        cJSON_AddStringToObject(root, "Usage", "alarm <status|reset>");

        char json_buf[256];
        memset(json_buf, 0, sizeof(json_buf));
        cJSON_PrintPreallocated(root, json_buf, sizeof(json_buf), 0);
        shellPrint(shell, "%s\r\n", json_buf);
        cJSON_Delete(root);
        return -1;
    }

    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "info", "alarm");
    cJSON_AddStringToObject(root, "cmd", argv[1]);

    if (strcmp(argv[1], "status") == 0)
    {
        fault_code_t code = safety_get_fault_code();
        bool active = safety_is_alarm_active();

        cJSON_AddStringToObject(root, "status", active ? "active" : "normal");

        const char *code_str;
        switch (code) {
            case FAULT_CODE_NONE:                  code_str = "NONE";                  break;
            case FAULT_CODE_518P_OFFLINE:          code_str = "518P_OFFLINE";          break;
            case FAULT_CODE_518P_SENSOR_ERR:       code_str = "518P_SENSOR_ERR";       break;
            case FAULT_CODE_WIND_SPEED_LOW:         code_str = "WIND_SPEED_LOW";         break;
            case FAULT_CODE_WIND_SENSOR_OFFLINE:    code_str = "WIND_SENSOR_OFFLINE";    break;
            case FAULT_CODE_LIMIT_SWITCH_ON:        code_str = "LIMIT_SWITCH_ON";        break;
            case FAULT_CODE_LIMIT_SWITCH_OFF:       code_str = "LIMIT_SWITCH_OFF";       break;
            case FAULT_CODE_LIMIT_SWITCH_BLDC_UP:   code_str = "LIMIT_SWITCH_BLDC_UP";   break;
            case FAULT_CODE_LIMIT_SWITCH_BLDC_DOWN: code_str = "LIMIT_SWITCH_BLDC_DOWN"; break;
            case FAULT_CODE_518P_SENSOR_TYPE_MISMATCH: code_str = "518P_SENSOR_TYPE_MISMATCH"; break;
            default:                                code_str = "UNKNOWN";               break;
        }
        cJSON_AddStringToObject(root, "fault_code", code_str);
    }
    else if (strcmp(argv[1], "reset") == 0)
    {
        safety_alarm_reset();
        cJSON_AddStringToObject(root, "status", "ok");
        cJSON_AddStringToObject(root, "message", "Alarm reset successful");
    }
    else
    {
        cJSON_AddStringToObject(root, "error", "unknown command");
    }

    char json_buf[256];
    memset(json_buf, 0, sizeof(json_buf));
    cJSON_PrintPreallocated(root, json_buf, sizeof(json_buf), 0);
    shellPrint(shell, "%s\r\n", json_buf);
    cJSON_Delete(root);

    return 0;
}

/* One buffer per Shell task; run and fault replies on a port are sequential. */
static union {
    run_log_entry_t run[LOG_QUERY_MAX_COUNT];
    fault_log_entry_t fault[LOG_QUERY_MAX_COUNT];
} log_result[2];
#define LOG_UART_CHUNK_SIZE     256

/**
 * @brief 严格解析非负 32 位无符号十进制整数参数
 */
static bool parse_u32_arg(const char *arg, uint32_t *out)
{
    if (arg == NULL || *arg == '\0' || *arg == '-' || *arg == '+') {
        return false;
    }
    char *end = NULL;
    unsigned long val = strtoul(arg, &end, 10);
    if (end == arg || *end != '\0' || val > 0xFFFFFFFFUL) {
        return false;
    }
    *out = (uint32_t)val;
    return true;
}

/**
 * @brief 分块向当前 Shell 串口输出字符串，避免受 512B shellPrint 截断及单次 UART 超时限制
 */
static bool shell_write_chunked(Shell *shell, const char *data)
{
    if (shell == NULL || shell->write == NULL || data == NULL) {
        return false;
    }
    size_t len = strlen(data);
    size_t offset = 0;
    while (offset < len) {
        size_t chunk = len - offset;
        if (chunk > LOG_UART_CHUNK_SIZE) {
            chunk = LOG_UART_CHUNK_SIZE;
        }
        if (shell->write((char *)(data + offset), (unsigned short)chunk) != (int)chunk) return false;
        offset += chunk;
    }
    return true;
}

/**
 * @brief 将字符串按 JSON 规范转义，防止消息中的引号或控制字符破坏 JSON
 */
static void json_escape_str(const char *src, char *dst, size_t dst_size)
{
    if (dst == NULL || dst_size == 0) {
        return;
    }
    if (src == NULL) {
        dst[0] = '\0';
        return;
    }

    size_t j = 0;
    for (size_t i = 0; src[i] != '\0' && j + 2 < dst_size; i++) {
        unsigned char c = (unsigned char)src[i];
        if (c == '"' || c == '\\') {
            if (j + 2 >= dst_size) break;
            dst[j++] = '\\';
            dst[j++] = (char)c;
        } else if (c == '\r') {
            if (j + 2 >= dst_size) break;
            dst[j++] = '\\';
            dst[j++] = 'r';
        } else if (c == '\n') {
            if (j + 2 >= dst_size) break;
            dst[j++] = '\\';
            dst[j++] = 'n';
        } else if (c == '\t') {
            if (j + 2 >= dst_size) break;
            dst[j++] = '\\';
            dst[j++] = 't';
        } else if (c < 0x20) {
            continue;
        } else {
            dst[j++] = (char)c;
        }
    }
    dst[j] = '\0';
}

/* 运行日志查询命令：run_log [start_ts] [end_ts] [limit] */
static int cmd_run_log(int argc, char *argv[])
{
    Shell *shell = shellGetCurrent();
    uint32_t start_ts = 0;
    uint32_t end_ts = 0;
    uint32_t limit = LOG_QUERY_MAX_COUNT;

    if (argc > 4 ||
        (argc >= 2 && !parse_u32_arg(argv[1], &start_ts)) ||
        (argc >= 3 && !parse_u32_arg(argv[2], &end_ts)) ||
        (argc >= 4 && (!parse_u32_arg(argv[3], &limit) || limit == 0))) {
        shell_write_chunked(shell,
            "{\"info\":\"run_log\",\"error\":\"invalid parameter\","
            "\"Usage\":\"run_log [start_ts] [end_ts] [limit]\"}\r\n");
        return -1;
    }
    if (limit > LOG_QUERY_MAX_COUNT) {
        limit = LOG_QUERY_MAX_COUNT;
    }

    char line_buf[320];
    char time_buf[32];
    char esc_msg[128];
    run_log_entry_t *batch = log_result[ssf_shell_uart() == 5].run;

    uint32_t total;
    int count = run_log_snapshot(start_ts, end_ts, batch, (int)limit, &total);
    snprintf(line_buf, sizeof(line_buf),
             "{\"type\":\"run_log\",\"total\":%lu,\"logs\":[",
             (unsigned long)total);
    if (!shell_write_chunked(shell, line_buf)) return -1;

    int emitted = 0;
    for (int i = 0; i < count; ++i) {
        sys_time_tostring(batch[i].timestamp, time_buf, sizeof(time_buf));
        json_escape_str(batch[i].message, esc_msg, sizeof(esc_msg));
        float pv = (batch[i].pv == batch[i].pv) ? batch[i].pv : 0.0f;
        float sv = (batch[i].sv == batch[i].sv) ? batch[i].sv : 0.0f;
        snprintf(line_buf, sizeof(line_buf),
                 "%s{\"timestamp\":%lu,\"time\":\"%s\",\"level\":%u,"
                 "\"event_code\":%u,\"message\":\"%s\",\"pv\":%.2f,"
                 "\"sv\":%.2f,\"heating_active\":%u,\"limit_up\":%u}",
                 (emitted > 0) ? "," : "",
                 (unsigned long)batch[i].timestamp,
                 time_buf,
                 (unsigned int)batch[i].level,
                 (unsigned int)batch[i].event_code,
                 esc_msg,
                 (double)pv,
                 (double)sv,
                 (unsigned int)batch[i].heating_active,
                 (unsigned int)batch[i].limit_up);
        if (!shell_write_chunked(shell, line_buf)) return -1;
        emitted++;
    }

    snprintf(line_buf, sizeof(line_buf), "],\"count\":%d}\r\n", emitted);
    if (!shell_write_chunked(shell, line_buf)) return -1;
    return 0;
}

/* 故障日志查询命令：fault_log [start_ts] [end_ts] [limit] */
static int cmd_fault_log(int argc, char *argv[])
{
    Shell *shell = shellGetCurrent();
    uint32_t start_ts = 0;
    uint32_t end_ts = 0;
    uint32_t limit = LOG_QUERY_MAX_COUNT;

    if (argc > 4 ||
        (argc >= 2 && !parse_u32_arg(argv[1], &start_ts)) ||
        (argc >= 3 && !parse_u32_arg(argv[2], &end_ts)) ||
        (argc >= 4 && (!parse_u32_arg(argv[3], &limit) || limit == 0))) {
        shell_write_chunked(shell,
            "{\"info\":\"fault_log\",\"error\":\"invalid parameter\","
            "\"Usage\":\"fault_log [start_ts] [end_ts] [limit]\"}\r\n");
        return -1;
    }
    if (limit > LOG_QUERY_MAX_COUNT) {
        limit = LOG_QUERY_MAX_COUNT;
    }

    char line_buf[320];
    char time_buf[32];
    char clear_time_buf[32];
    char esc_msg[128];
    fault_log_entry_t *batch = log_result[ssf_shell_uart() == 5].fault;

    uint32_t total;
    int count = fault_log_snapshot(start_ts, end_ts, batch, (int)limit, &total);
    snprintf(line_buf, sizeof(line_buf),
             "{\"type\":\"fault_log\",\"total\":%lu,\"logs\":[",
             (unsigned long)total);
    if (!shell_write_chunked(shell, line_buf)) return -1;

    int emitted = 0;
    for (int i = 0; i < count; ++i) {
        sys_time_tostring(batch[i].timestamp, time_buf, sizeof(time_buf));
        json_escape_str(batch[i].message, esc_msg, sizeof(esc_msg));
        if (batch[i].cleared) {
            sys_time_tostring(batch[i].clear_timestamp, clear_time_buf, sizeof(clear_time_buf));
            snprintf(line_buf, sizeof(line_buf),
                     "%s{\"timestamp\":%lu,\"time\":\"%s\",\"fault_code\":%u,"
                     "\"message\":\"%s\",\"cleared\":%u,\"clear_timestamp\":%lu,"
                     "\"clear_time\":\"%s\"}",
                     (emitted > 0) ? "," : "",
                     (unsigned long)batch[i].timestamp,
                     time_buf,
                     (unsigned int)batch[i].fault_code,
                     esc_msg,
                     (unsigned int)batch[i].cleared,
                     (unsigned long)batch[i].clear_timestamp,
                     clear_time_buf);
        } else {
            snprintf(line_buf, sizeof(line_buf),
                     "%s{\"timestamp\":%lu,\"time\":\"%s\",\"fault_code\":%u,"
                     "\"message\":\"%s\",\"cleared\":%u,\"clear_timestamp\":%lu}",
                     (emitted > 0) ? "," : "",
                     (unsigned long)batch[i].timestamp,
                     time_buf,
                     (unsigned int)batch[i].fault_code,
                     esc_msg,
                     (unsigned int)batch[i].cleared,
                     (unsigned long)batch[i].clear_timestamp);
        }
        if (!shell_write_chunked(shell, line_buf)) return -1;
        emitted++;
    }

    snprintf(line_buf, sizeof(line_buf), "],\"count\":%d}\r\n", emitted);
    if (!shell_write_chunked(shell, line_buf)) return -1;
    return 0;
}


/* A failed preparation stays locked off until an explicit reset. */
volatile unsigned int ssf_upgrade_busy = 0;
volatile unsigned int ssf_commands_active = 0;
extern bsp_heater_handle_t heater_handle;

static int ssf_stop_local_outputs(void)
{
    int failed = 0;
    pipe_temp_ctrl_stop();
    if (bsp_dc_motor_stop(&dc_motor_handle) != MOTOR_OK) failed = 1;
    if (bsp_brushless_motor_stop(&brushless_motor_handle) != MOTOR_OK) failed = 1;
    if (bsp_fan_stop(&fan_handle) != FAN_OK) failed = 1;
    {
        GPIO_InitTypeDef off = {0};
        off.Mode = GPIO_MODE_OUTPUT_PP; off.Speed = GPIO_SPEED_FREQ_LOW;
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_RESET);
        off.Pin = GPIO_PIN_1; HAL_GPIO_Init(GPIOB, &off);
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8, GPIO_PIN_RESET);
        off.Pin = GPIO_PIN_8; HAL_GPIO_Init(GPIOC, &off);
    }
    bsp_vacuum_pump_off();
    for (int i = 0; i < SOLENOID_MAX; ++i) bsp_solenoid_off((solenoid_valve_t)i);
    return failed;
}

static int cmd_upgrade(int argc, char **argv)
{
    Shell *shell = shellGetCurrent();
    unsigned int channel = ssf_shell_uart();
    TickType_t start;
    int failed = 0;
    (void)argc; (void)argv;
    if (channel != 4 && channel != 5) return -1;
    taskENTER_CRITICAL();
    if (ssf_upgrade_busy) { taskEXIT_CRITICAL(); return -1; }
    ssf_upgrade_busy = 1;
    taskEXIT_CRITICAL();
    failed |= ssf_stop_local_outputs(); /* Stop local outputs immediately. */
    start = xTaskGetTickCount();
    /* Drain commands accepted before the lock; prohibit further commands. */
    while (ssf_commands_active > 1 &&
           (xTaskGetTickCount() - start) < pdMS_TO_TICKS(5000)) vTaskDelay(1);
    if (ssf_commands_active > 1) failed = 1;
    failed |= ssf_stop_local_outputs();
    if (!safety_518p_stop()) failed = 1;
    if (failed) {
        shellPrint(shell, "{\"info\":\"upgrade\",\"status\":\"rejected\",\"reason\":\"stop_failed\"}\r\n");
        return -1; /* No boot marker and no reset on any stop failure. */
    }
    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_RCC_BKP_CLK_ENABLE();
    HAL_PWR_EnableBkUpAccess();
    BKP->DR3 = 2; /* Hardware variant retained for boot safe outputs. */
    BKP->DR2 = channel;
    BKP->DR1 = 0x5346;
    __DSB();
    shellPrint(shell, "{\"info\":\"upgrade\",\"status\":\"ready\"}\r\n");
    vTaskDelay(pdMS_TO_TICKS(200));
    NVIC_SystemReset();
    return 0;
}


/* ==================== 命令导出 ==================== */

SHELL_EXPORT_CMD(
    SHELL_CMD_PERMISSION(0) | SHELL_CMD_TYPE(SHELL_TYPE_CMD_MAIN) | SHELL_CMD_DISABLE_RETURN,
    sysinfo, cmd_sysinfo, Show system information);


// MAX31855温度传感器命令
SHELL_EXPORT_CMD(
    SHELL_CMD_PERMISSION(0) | SHELL_CMD_TYPE(SHELL_TYPE_CMD_MAIN) | SHELL_CMD_DISABLE_RETURN,
    max31855, cmd_max31855, MAX31855 temperature sensor control);

// 电机控制命令
SHELL_EXPORT_CMD(
    SHELL_CMD_PERMISSION(0) | SHELL_CMD_TYPE(SHELL_TYPE_CMD_MAIN) | SHELL_CMD_DISABLE_RETURN,
    motor, cmd_dc_motor, DC Motor control);

// 限位开关命令
SHELL_EXPORT_CMD(
    SHELL_CMD_PERMISSION(0) | SHELL_CMD_TYPE(SHELL_TYPE_CMD_MAIN) | SHELL_CMD_DISABLE_RETURN,
    limit, cmd_limit, Limit switch control);

// 无刷电机控制命令
SHELL_EXPORT_CMD(
    SHELL_CMD_PERMISSION(0) | SHELL_CMD_TYPE(SHELL_TYPE_CMD_MAIN) | SHELL_CMD_DISABLE_RETURN,
    bldcm, cmd_brushless, Brushless Motor control);

// 鼓风机控制命令
SHELL_EXPORT_CMD(
    SHELL_CMD_PERMISSION(0) | SHELL_CMD_TYPE(SHELL_TYPE_CMD_MAIN) | SHELL_CMD_DISABLE_RETURN,
    fan, cmd_fan, Fan control);

// 温度控制命令
SHELL_EXPORT_CMD(
    SHELL_CMD_PERMISSION(0) | SHELL_CMD_TYPE(SHELL_TYPE_CMD_MAIN) | SHELL_CMD_DISABLE_RETURN,
    tempctrl, cmd_pipe_temp_ctrl, Temperature control);

// 硬件控制命令
SHELL_EXPORT_CMD(
    SHELL_CMD_PERMISSION(0) | SHELL_CMD_TYPE(SHELL_TYPE_CMD_MAIN) | SHELL_CMD_DISABLE_RETURN,
    led, cmd_led, LED control);

// 电磁阀控制命令
SHELL_EXPORT_CMD(
    SHELL_CMD_PERMISSION(0) | SHELL_CMD_TYPE(SHELL_TYPE_CMD_MAIN) | SHELL_CMD_DISABLE_RETURN,
    valve, cmd_solenoid, Solenoid valve control);

// 真空泵控制命令
SHELL_EXPORT_CMD(
    SHELL_CMD_PERMISSION(0) | SHELL_CMD_TYPE(SHELL_TYPE_CMD_MAIN) | SHELL_CMD_DISABLE_RETURN,
    vacuum, cmd_vacuum_pump, Vacuum pump control);

// 电流检测命令
SHELL_EXPORT_CMD(
    SHELL_CMD_PERMISSION(0) | SHELL_CMD_TYPE(SHELL_TYPE_CMD_MAIN) | SHELL_CMD_DISABLE_RETURN,
    current, cmd_current, Current detection);

// 系统管理命令
SHELL_EXPORT_CMD(
    SHELL_CMD_PERMISSION(0) | SHELL_CMD_TYPE(SHELL_TYPE_CMD_MAIN) | SHELL_CMD_DISABLE_RETURN,
    reboot, cmd_reboot, Reboot system);

// 518P控制器命令
SHELL_EXPORT_CMD(
    SHELL_CMD_PERMISSION(0) | SHELL_CMD_TYPE(SHELL_TYPE_CMD_MAIN) | SHELL_CMD_DISABLE_RETURN,
    518p, cmd_518p, 518P temperature controller control);

// 时间校时命令
SHELL_EXPORT_CMD(
    SHELL_CMD_PERMISSION(0) | SHELL_CMD_TYPE(SHELL_TYPE_CMD_MAIN) | SHELL_CMD_DISABLE_RETURN,
    time_sync, cmd_time_sync, System time synchronization);

// 报警管理命令
SHELL_EXPORT_CMD(
    SHELL_CMD_PERMISSION(0) | SHELL_CMD_TYPE(SHELL_TYPE_CMD_MAIN) | SHELL_CMD_DISABLE_RETURN,
    alarm, cmd_alarm, Alarm status query and reset);
    
SHELL_EXPORT_CMD(
    SHELL_CMD_PERMISSION(0) | SHELL_CMD_TYPE(SHELL_TYPE_CMD_MAIN) | SHELL_CMD_DISABLE_RETURN,
    run_log, cmd_run_log, Query run log [start_ts] [end_ts]);

SHELL_EXPORT_CMD(
    SHELL_CMD_PERMISSION(0) | SHELL_CMD_TYPE(SHELL_TYPE_CMD_MAIN) | SHELL_CMD_DISABLE_RETURN,
    fault_log, cmd_fault_log, Query fault log [start_ts] [end_ts]);



SHELL_EXPORT_CMD(SHELL_CMD_PERMISSION(0)|SHELL_CMD_TYPE(SHELL_TYPE_CMD_MAIN),
                 upgrade, cmd_upgrade, Stop outputs and enter YMODEM bootloader);
