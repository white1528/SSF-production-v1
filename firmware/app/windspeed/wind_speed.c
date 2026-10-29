#include "wind_speed.h"
#include "agile_modbus.h"
#include "agile_modbus_rtu.h"
#include "wind_speed_log.h"
#include "wind_speed_port.h"
#include <string.h>
#define WIND_SPEED_UART &huart2
#define WIND_SPEED_SLAVE_ADDRESS 0x01
#define WIND_SPEED_HOLD_REGISTER_ADDRESS 0x00
#define RS_485_GPIO_PORT GPIOA
#define RS_485_PIN GPIO_PIN_1
/* RS485 enable gpio */

uint8_t ctx_send_buff[AGILE_MODBUS_MAX_ADU_LENGTH];
uint8_t ctx_recv_buff[AGILE_MODBUS_MAX_ADU_LENGTH];

static void rs_485_tx_enable(struct WindSpeedDeviceObj* WindSpeedDevice);
static void rs_485_rx_enable(struct WindSpeedDeviceObj* WindSpeedDevice);
static int32_t serial_receive(struct WindSpeedDeviceObj* WindSpeedDevice, uint8_t *buf, uint16_t bufsz);
static int32_t serial_send(struct WindSpeedDeviceObj* WindSpeedDevice, uint8_t *buf, uint16_t bufsz);
static int32_t wind_speed_write_hold_register(struct WindSpeedDeviceObj* WindSpeedDevice, uint8_t reg_address, uint16_t data);
static int32_t wind_speed_write_hold_registers(struct WindSpeedDeviceObj* WindSpeedDevice,  uint8_t reg_address, uint8_t reg_num, uint16_t *datas);
static int32_t wind_speed_read_hold_registers(struct WindSpeedDeviceObj* WindSpeedDevice, uint8_t reg_addr, uint8_t reg_num, uint16_t *recv_data);
static int32_t get_wind_speed(struct WindSpeedDeviceObj *WindSpeedDevice);

wind_speed_device_t wind_speed_device =
{
    .rs_485_en_port        = RS_485_GPIO_PORT,
    .rs_485_en_pin         = RS_485_PIN,
    .serial_handle         = WIND_SPEED_UART,
    .slave_address         = WIND_SPEED_SLAVE_ADDRESS,
    .func_rs_485_tx_enable = rs_485_tx_enable,
    .func_rs_485_rx_enable = rs_485_rx_enable,
    .func_get_wind_speed   = get_wind_speed,
};


void wind_speed_uart2_rx_callback(UART_HandleTypeDef *huart)
{
    if (huart == WIND_SPEED_UART)
    {
        if (wind_speed_device.rx_count < sizeof(wind_speed_device.rx_buffer))
        {
            wind_speed_device.rx_buffer[wind_speed_device.rx_count] = wind_speed_device.serial_ch;
            wind_speed_device.rx_count++;
        }
        wind_speed_device.last_rx_tick = wind_speed_port_get_tick();
        HAL_UART_Receive_IT(WIND_SPEED_UART, &wind_speed_device.serial_ch, 1);
    }
}

void wind_speed_driver_init(void)
{
    wind_speed_device.slave_address = WIND_SPEED_SLAVE_ADDRESS;

    memset(wind_speed_device.rx_buffer, 0, sizeof(wind_speed_device.rx_buffer));
    wind_speed_device.rx_count = 0;
    wind_speed_device.last_rx_tick = wind_speed_port_get_tick();

    /* Register UART2 RX complete callback */
    if (HAL_UART_RegisterCallback(wind_speed_device.serial_handle, HAL_UART_RX_COMPLETE_CB_ID, wind_speed_uart2_rx_callback) != HAL_OK)
    {
        // Callback registration failed
        while(1);
    }

    HAL_UART_Receive_IT(wind_speed_device.serial_handle, &wind_speed_device.serial_ch, 1);
}
static void rs_485_tx_enable(struct WindSpeedDeviceObj* WindSpeedDevice)
{
    struct WindSpeedDeviceObj* obj = WindSpeedDevice;
    if(obj == NULL) return;
    HAL_GPIO_WritePin(obj->rs_485_en_port, obj->rs_485_en_pin, GPIO_PIN_SET);
}

static void rs_485_rx_enable(struct WindSpeedDeviceObj* WindSpeedDevice)
{
    struct WindSpeedDeviceObj* obj = WindSpeedDevice;
    if(obj == NULL) return;
    HAL_GPIO_WritePin(obj->rs_485_en_port, obj->rs_485_en_pin, GPIO_PIN_RESET);
}

static int32_t serial_receive(struct WindSpeedDeviceObj* WindSpeedDevice, uint8_t *buf, uint16_t bufsz)
{
    uint32_t start_tick = wind_speed_port_get_tick();
    struct WindSpeedDeviceObj* obj = WindSpeedDevice;

    while ((wind_speed_port_get_tick() - start_tick) < 200)
    {
        wind_speed_port_enter_critical();
        volatile uint16_t rx_count = obj->rx_count;
        volatile uint32_t last_rx_tick = obj->last_rx_tick;
        wind_speed_port_exit_critical();

        if (rx_count > 0 && (wind_speed_port_get_tick() - last_rx_tick) > WIND_SPEED_FRAME_TIMEOUT_TICK)
        {
            wind_speed_port_delay_task_ms(5);
            wind_speed_port_enter_critical();
            uint16_t count = obj->rx_count;
            wind_speed_port_exit_critical();

            if (count > bufsz)
            {
                count = bufsz;
            }
            memcpy(buf, obj->rx_buffer, count);

            wind_speed_port_enter_critical();
            obj->rx_count = 0;
            memset(obj->rx_buffer, 0, sizeof(obj->rx_buffer));
            obj->last_rx_tick = wind_speed_port_get_tick();
            wind_speed_port_exit_critical();

            HAL_UART_Receive_IT(obj->serial_handle, &obj->serial_ch, 1);
            return count;
        }

        wind_speed_port_delay_task_ms(5);
    }

    wind_speed_port_enter_critical();
    obj->rx_count = 0;
    memset(obj->rx_buffer, 0, sizeof(obj->rx_buffer));
    obj->last_rx_tick = wind_speed_port_get_tick();
    wind_speed_port_exit_critical();

    HAL_UART_Receive_IT(obj->serial_handle, &obj->serial_ch, 1);
    return -1;
}

static int32_t serial_send(struct WindSpeedDeviceObj* WindSpeedDevice, uint8_t *buf, uint16_t bufsz)
{
    struct WindSpeedDeviceObj* obj = WindSpeedDevice;
    if(obj == NULL) return -1;
    obj->func_rs_485_tx_enable(obj);
    wind_speed_port_delay_ms(10);
    if (HAL_UART_Transmit(obj->serial_handle, buf, bufsz, 1000) == HAL_OK)
    {
        obj->func_rs_485_rx_enable(obj);
        return 0;
    }
    else
    {
        obj->func_rs_485_rx_enable(obj);
        return -1;
    }
}

static int32_t wind_speed_write_hold_register(struct WindSpeedDeviceObj* WindSpeedDevice, uint8_t reg_address, uint16_t data)
{
    struct WindSpeedDeviceObj* obj = WindSpeedDevice;
    agile_modbus_rtu_t ctx_rtu;
    agile_modbus_t *ctx = &ctx_rtu._ctx;
    agile_modbus_rtu_init(&ctx_rtu, ctx_send_buff, sizeof(ctx_send_buff), ctx_recv_buff, sizeof(ctx_recv_buff));
    agile_modbus_set_slave(ctx, obj->slave_address);

    wind_speed_port_delay_ms(5);
    int send_len = agile_modbus_serialize_write_register(ctx, reg_address, data);
    int ret = serial_send(obj, ctx->read_buf, ctx->read_bufsz);
    if (ret < 0)
    {
        WIND_SPEED_LOG_E("wind speed serial send failed");
        return -1;
    }
    int recv_len = serial_receive(obj, ctx->read_buf, ctx->read_bufsz);
    if (recv_len < 0)
    {
        WIND_SPEED_LOG_E("wind speed serial receive timeout");
        return -1;
    }
    int rc = agile_modbus_deserialize_write_register(ctx, recv_len);
    if (rc < 0)
    {
        WIND_SPEED_LOG_E("wind speed serial deserialize failed");
        return -1;
    }

    return 0;
}

static int32_t wind_speed_write_hold_registers(struct WindSpeedDeviceObj* WindSpeedDevice,  uint8_t reg_address, uint8_t reg_num, uint16_t *datas)
{
    struct WindSpeedDeviceObj* obj = WindSpeedDevice;
    agile_modbus_rtu_t ctx_rtu;
    agile_modbus_t *ctx = &ctx_rtu._ctx;
    agile_modbus_rtu_init(&ctx_rtu, ctx_send_buff, sizeof(ctx_send_buff), ctx_recv_buff, sizeof(ctx_recv_buff));
    agile_modbus_set_slave(ctx, obj->slave_address);

    wind_speed_port_delay_ms(5);
    int send_len = agile_modbus_serialize_write_registers(ctx, reg_address, reg_num, datas);
    if (send_len < 0)
    {
        WIND_SPEED_LOG_E("wind_speed_write_hold_registers: agile_modbus_serialize_write_registers error");
        return -1;
    }
    int ret = serial_send(obj, ctx->send_buf, send_len);
    if (ret < 0)
    {
        WIND_SPEED_LOG_E("wind_speed_write_hold_registers: serial_send error");
        return -1;
    }
    int recv_len = serial_receive(obj, ctx->read_buf, ctx->read_bufsz);
    if (recv_len < 0)
    {
        WIND_SPEED_LOG_E("wind_speed_write_hold_registers: serial_receive error");
        return -1;
    }
    int rc = agile_modbus_deserialize_write_registers(ctx, recv_len);
    if (rc < 0)
    {
        WIND_SPEED_LOG_E("wind_speed_write_hold_registers: agile_modbus_deserialize_write_registers error");
        return -1;
    }

    return 0;
}

static int32_t wind_speed_read_hold_registers(struct WindSpeedDeviceObj* WindSpeedDevice, uint8_t reg_addr, uint8_t reg_num, uint16_t *recv_data)
{
    struct WindSpeedDeviceObj* obj = WindSpeedDevice;
    agile_modbus_rtu_t ctx_rtu;
    agile_modbus_t *ctx = &ctx_rtu._ctx;
    agile_modbus_rtu_init(&ctx_rtu, ctx_send_buff, sizeof(ctx_send_buff), ctx_recv_buff, sizeof(ctx_recv_buff));
    agile_modbus_set_slave(ctx, obj->slave_address);

    wind_speed_port_delay_ms(5);
    int send_len = agile_modbus_serialize_read_registers(ctx, reg_addr, reg_num);
    if (send_len < 0)
    {
        WIND_SPEED_LOG_E("wind_speed_read_hold_registers: agile_modbus_serialize_read_registers error");
        return -1;
    }
    int ret = serial_send(obj, ctx->send_buf, send_len);
    if (ret < 0)
    {
        WIND_SPEED_LOG_E("wind_speed_read_hold_registers: serial_send error");
        return -1;
    }
    int recv_len = serial_receive(obj, ctx->read_buf, ctx->read_bufsz);

    if (recv_len < 0)
    {
        WIND_SPEED_LOG_E("wind_speed_read_hold_registers: serial_receive timeout");
        return -1;
    }
    int rc = agile_modbus_deserialize_read_registers(ctx, recv_len, recv_data);
    if (rc < 0)
    {
        WIND_SPEED_LOG_E("wind_speed_read_hold_registers: agile_modbus_deserialize_read_registers error");
        return -1;
    }
    return 0;
}

static int32_t get_wind_speed(struct WindSpeedDeviceObj* WindSpeedDevice)
{
    struct WindSpeedDeviceObj* obj = WindSpeedDevice;
    if(obj == NULL) return -1;
    uint16_t recv_data;
    int ret = wind_speed_read_hold_registers(obj,  WIND_SPEED_HOLD_REGISTER_ADDRESS, 1, &recv_data);
    if(ret < 0)
    {
        return -1;
    }
    return recv_data / 100.0f;
}

