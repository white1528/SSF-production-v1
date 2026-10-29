#ifndef _WIND_SPEED_H_
#define _WIND_SPEED_H_
#include "main.h"

#define WIND_SPEED_RX_BUFFER_SIZE 128

#define WIND_SPEED_FRAME_TIMEOUT_TICK 10  /* 帧间隔超时 tick 数（ms），Modbus RTU 风格 */

typedef struct WindSpeedDeviceObj
{
    uint8_t serial_ch;
    uint8_t slave_address;
    /* 485 enable gpio port */
    GPIO_TypeDef* rs_485_en_port;
    uint16_t rs_485_en_pin;
    /* serial */
    UART_HandleTypeDef* serial_handle;
    void (*func_rs_485_tx_enable)(struct WindSpeedDeviceObj* WindSpeedDevice);
    void (*func_rs_485_rx_enable)(struct WindSpeedDeviceObj* WindSpeedDevice);
    int32_t (*func_get_wind_speed)(struct WindSpeedDeviceObj* WindSpeedDevice);
    /* rx buffer for frame timeout detection */
    uint8_t rx_buffer[WIND_SPEED_RX_BUFFER_SIZE];
    volatile uint16_t rx_count;
    volatile uint32_t last_rx_tick;

}wind_speed_device_t;
void wind_speed_driver_init(void);


extern wind_speed_device_t wind_speed_device;


#endif
