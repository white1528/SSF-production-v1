#include "bsp_518p_port.h"
#include "bsp_518p.h"

#define RS485_DE_PIN GPIO_PIN_14
#define RS485_DE_GPIO GPIOE
#define RS485_ENABLE_TX  HAL_GPIO_WritePin(RS485_DE_GPIO, RS485_DE_PIN, GPIO_PIN_SET)
#define RS485_ENABLE_RX  HAL_GPIO_WritePin(RS485_DE_GPIO, RS485_DE_PIN, GPIO_PIN_RESET)

void port_rs485_set_tx(void)
{
    HAL_GPIO_WritePin(RS485_DE_GPIO, RS485_DE_PIN, GPIO_PIN_SET);
}

void port_rs485_set_rx(void)
{
    HAL_GPIO_WritePin(RS485_DE_GPIO, RS485_DE_PIN, GPIO_PIN_RESET);
}

void port_delay_ms(uint32_t ms)
{
    vTaskDelay(ms);
}

uint32_t port_get_tick(void)
{
    return xTaskGetTickCount();
}

void port_delay_task_ms(uint32_t ms)
{
    vTaskDelay(ms);
}

void port_enter_critical(void)
{
    taskENTER_CRITICAL();
}

void port_exit_critical(void)
{
    taskEXIT_CRITICAL();
}

HAL_StatusTypeDef port_uart_transmit(UART_HandleTypeDef *huart, uint8_t *pData, uint16_t Size, uint32_t Timeout)
{
    return HAL_UART_Transmit(huart, pData, Size, Timeout);
}

HAL_StatusTypeDef port_uart_receive_it(UART_HandleTypeDef *huart, uint8_t *pData, uint16_t Size)
{
    return HAL_UART_Receive_IT(huart, pData, Size);
}

/**
 * @brief UART回调注册函数
 */
HAL_StatusTypeDef port_uart_register_callback(UART_HandleTypeDef *huart, HAL_UART_CallbackIDTypeDef CallbackID, void (*pCallback)(UART_HandleTypeDef *huart))
{
    return HAL_UART_RegisterCallback(huart, CallbackID, pCallback);
}


