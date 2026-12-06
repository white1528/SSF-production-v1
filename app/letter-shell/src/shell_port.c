#include "shell.h"
#include "shell_port.h"
#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "stm32f1xx_hal_uart.h"

#define SHELL_BUFFER_SIZE       512
#define SHELL_RX_QUEUE_SIZE     128
#define SHELL_TASK_STACK_SIZE   2048
#define SHELL_TASK_PRIORITY     0
#define SHELL_UART_TX_TIMEOUT   200

typedef struct {
    Shell shell;
    char shell_buffer[SHELL_BUFFER_SIZE];
    QueueHandle_t rx_queue;
    SemaphoreHandle_t mutex;
    UART_HandleTypeDef *uart_handle;
} shell_resources_t;

static shell_resources_t g_shell_resources = {
    .uart_handle = &huart5
};

static int shell_lock(struct shell_def *shell)
{
    return (xSemaphoreTake(g_shell_resources.mutex, portMAX_DELAY) == pdTRUE) ? 1 : 0;
}

static int shell_unlock(struct shell_def *shell)
{
    return (xSemaphoreGive(g_shell_resources.mutex) == pdTRUE) ? 1 : 0;
}

static void shell_rx_callback(UART_HandleTypeDef *huart)
{
    if (huart == g_shell_resources.uart_handle)
    {
        BaseType_t xHigherPriorityTaskWoken = pdFALSE;
        uint8_t rx_byte;

        rx_byte = (uint8_t)(huart->Instance->DR & (uint8_t)0xFF);
        xQueueSendFromISR(g_shell_resources.rx_queue, &rx_byte, &xHigherPriorityTaskWoken);
        HAL_UART_Receive_IT(g_shell_resources.uart_handle, &rx_byte, 1);
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
}

static signed short user_shell_write(char* data, unsigned short len)
{
    if (HAL_UART_Transmit(g_shell_resources.uart_handle, (uint8_t *)data, len, SHELL_UART_TX_TIMEOUT) == HAL_OK)
    {
        return len;
    }
    return 0;
}

static signed short user_shell_read(char* data, unsigned short len)
{
    unsigned short count = 0;

    while (count < len)
    {
        if (xQueueReceive(g_shell_resources.rx_queue, &data[count], portMAX_DELAY) == pdPASS)
        {
            count++;
        }
        else
        {
            break;
        }
    }

    return count;
}

typedef enum {
    SHELL_INIT_SUCCESS = 0,
    SHELL_INIT_QUEUE_FAILED,
    SHELL_INIT_MUTEX_FAILED,
    SHELL_INIT_UART_CALLBACK_FAILED,
    SHELL_INIT_UART_RECEIVE_FAILED,
    SHELL_INIT_TASK_FAILED
} shell_init_error_t;

int user_shell_init(void)
{
    g_shell_resources.rx_queue = xQueueCreate(SHELL_RX_QUEUE_SIZE, sizeof(uint8_t));
    if (g_shell_resources.rx_queue == NULL)
    {
        return SHELL_INIT_QUEUE_FAILED;
    }

    g_shell_resources.mutex = xSemaphoreCreateMutex();
    if (g_shell_resources.mutex == NULL)
    {
        vQueueDelete(g_shell_resources.rx_queue);
        return SHELL_INIT_MUTEX_FAILED;
    }

    g_shell_resources.shell.write = user_shell_write;
    g_shell_resources.shell.read = user_shell_read;
#if SHELL_USING_LOCK == 1
    g_shell_resources.shell.lock = shell_lock;
    g_shell_resources.shell.unlock = shell_unlock;
#endif

    shellInit(&g_shell_resources.shell, g_shell_resources.shell_buffer, SHELL_BUFFER_SIZE);

    if (HAL_UART_RegisterCallback(g_shell_resources.uart_handle,
                                  HAL_UART_RX_COMPLETE_CB_ID,
                                  shell_rx_callback) != HAL_OK)
    {
        vSemaphoreDelete(g_shell_resources.mutex);
        vQueueDelete(g_shell_resources.rx_queue);
        return SHELL_INIT_UART_CALLBACK_FAILED;
    }

    uint8_t dummy_byte = 0;
    if (HAL_UART_Receive_IT(g_shell_resources.uart_handle, &dummy_byte, 1) != HAL_OK)
    {
        HAL_UART_UnRegisterCallback(g_shell_resources.uart_handle, HAL_UART_RX_COMPLETE_CB_ID);
        vSemaphoreDelete(g_shell_resources.mutex);
        vQueueDelete(g_shell_resources.rx_queue);
        return SHELL_INIT_UART_RECEIVE_FAILED;
    }

    if (xTaskCreate(shellTask, "shell",
                    SHELL_TASK_STACK_SIZE,
                    &g_shell_resources.shell,
                    SHELL_TASK_PRIORITY, NULL) != pdPASS)
    {
        HAL_UART_AbortReceive_IT(g_shell_resources.uart_handle);
        HAL_UART_UnRegisterCallback(g_shell_resources.uart_handle, HAL_UART_RX_COMPLETE_CB_ID);
        vSemaphoreDelete(g_shell_resources.mutex);
        vQueueDelete(g_shell_resources.rx_queue);
        return SHELL_INIT_TASK_FAILED;
    }

    return SHELL_INIT_SUCCESS;
}

int user_shell_deinit(void)
{
    HAL_UART_AbortReceive_IT(g_shell_resources.uart_handle);
    HAL_UART_UnRegisterCallback(g_shell_resources.uart_handle, HAL_UART_RX_COMPLETE_CB_ID);

    if (g_shell_resources.mutex != NULL)
    {
        vSemaphoreDelete(g_shell_resources.mutex);
        g_shell_resources.mutex = NULL;
    }

    if (g_shell_resources.rx_queue != NULL)
    {
        vQueueDelete(g_shell_resources.rx_queue);
        g_shell_resources.rx_queue = NULL;
    }

    return 0;
}

