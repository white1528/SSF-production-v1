/* port.h - centralized HAL/RTOS wrapper for user_bsp */
#ifndef PORT_H
#define PORT_H

#include <stdint.h>
#include "main.h"
#include "cmsis_os.h"
/* RS485 control */
void port_rs485_set_tx(void);
void port_rs485_set_rx(void);

/* Delay and tick */
void port_delay_ms(uint32_t ms);
uint32_t port_get_tick(void);
void port_delay_task_ms(uint32_t ms);

/* Critical section */
void port_enter_critical(void);
void port_exit_critical(void);

/* UART wrappers */
HAL_StatusTypeDef port_uart_transmit(UART_HandleTypeDef *huart, uint8_t *pData, uint16_t Size, uint32_t Timeout);
HAL_StatusTypeDef port_uart_receive_it(UART_HandleTypeDef *huart, uint8_t *pData, uint16_t Size);

/* UART callback registration */
HAL_StatusTypeDef port_uart_register_callback(UART_HandleTypeDef *huart, HAL_UART_CallbackIDTypeDef CallbackID, void (*pCallback)(UART_HandleTypeDef *huart));

#endif /* PORT_H */


