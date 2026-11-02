/**
 * @file shell_port.c
 * @brief 双Shell串口通信实现
 * @description 支持两个独立Shell：
 *              - 调试Shell: UART5 (字符串命令)
 *              - Linux通信Shell: UART4 (JSON命令)
 */

#include "shell.h"
#include "shell_port.h"
#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "stm32f1xx_hal_uart.h"
#include <string.h>
#include "cmsis_os.h"
/* Shell配置参数 */
#define SHELL_BUFFER_SIZE       4096
#define SHELL_RX_QUEUE_SIZE     128
#define SHELL_TASK_STACK_SIZE   2048
#define SHELL_TASK_PRIORITY     osPriorityHigh
#define SHELL_UART_TX_TIMEOUT   200

/* Shell资源结构体 */
typedef struct {
    Shell shell;
    char shell_buffer[SHELL_BUFFER_SIZE];
    QueueHandle_t rx_queue;
    SemaphoreHandle_t mutex;
    UART_HandleTypeDef *uart_handle;
    const char *name;
    uint8_t rx_byte;
} shell_resources_t;

/* 两个Shell实例 */
static shell_resources_t g_debug_shell = {
    .uart_handle = &huart5,
    .name = "debug_shell"
};

static shell_resources_t g_linux_shell = {
    .uart_handle = &huart4,
    .name = "linux_shell"
};

/* ==================== 调试Shell (UART5) ==================== */

static int debug_shell_lock(struct shell_def *shell)
{
    return (xSemaphoreTake(g_debug_shell.mutex, portMAX_DELAY) == pdTRUE) ? 1 : 0;
}

static int debug_shell_unlock(struct shell_def *shell)
{
    return (xSemaphoreGive(g_debug_shell.mutex) == pdTRUE) ? 1 : 0;
}

static void debug_shell_rx_callback(UART_HandleTypeDef *huart)
{
    if (huart == g_debug_shell.uart_handle)
    {
        BaseType_t xHigherPriorityTaskWoken = pdFALSE;
        xQueueSendFromISR(g_debug_shell.rx_queue, &g_debug_shell.rx_byte, &xHigherPriorityTaskWoken);
        HAL_UART_Receive_IT(g_debug_shell.uart_handle, &g_debug_shell.rx_byte, 1);
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
}

static signed short debug_shell_write(char *data, unsigned short len)
{
    if (HAL_UART_Transmit(g_debug_shell.uart_handle, (uint8_t *)data, len, SHELL_UART_TX_TIMEOUT) == HAL_OK)
    {
        return len;
    }
    return 0;
}

static signed short debug_shell_read(char *data, unsigned short len)
{
    unsigned short count = 0;

    while (count < len)
    {
        if (xQueueReceive(g_debug_shell.rx_queue, &data[count], portMAX_DELAY) == pdPASS)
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

static void debug_shell_task(void *param)
{
    Shell *shell = (Shell *)param;
    shellTask(shell);
}

/* ==================== Linux Shell (UART4) ==================== */

static int linux_shell_lock(struct shell_def *shell)
{
    return (xSemaphoreTake(g_linux_shell.mutex, portMAX_DELAY) == pdTRUE) ? 1 : 0;
}

static int linux_shell_unlock(struct shell_def *shell)
{
    return (xSemaphoreGive(g_linux_shell.mutex) == pdTRUE) ? 1 : 0;
}

static void linux_shell_rx_callback(UART_HandleTypeDef *huart)
{
    if (huart == g_linux_shell.uart_handle)
    {
        BaseType_t xHigherPriorityTaskWoken = pdFALSE;
        xQueueSendFromISR(g_linux_shell.rx_queue, &g_linux_shell.rx_byte, &xHigherPriorityTaskWoken);
        HAL_UART_Receive_IT(g_linux_shell.uart_handle, &g_linux_shell.rx_byte, 1);
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
}

static signed short linux_shell_write(char *data, unsigned short len)
{
    if (HAL_UART_Transmit(g_linux_shell.uart_handle, (uint8_t *)data, len, SHELL_UART_TX_TIMEOUT) == HAL_OK)
    {
        return len;
    }
    return 0;
}

static signed short linux_shell_read(char *data, unsigned short len)
{
    unsigned short count = 0;

    while (count < len)
    {
        if (xQueueReceive(g_linux_shell.rx_queue, &data[count], portMAX_DELAY) == pdPASS)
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

static void linux_shell_task(void *param)
{
    Shell *shell = (Shell *)param;
    shellTask(shell);
}

/* ==================== 公共接口 ==================== */

typedef enum {
    SHELL_INIT_SUCCESS = 0,
    SHELL_INIT_QUEUE_FAILED,
    SHELL_INIT_MUTEX_FAILED,
    SHELL_INIT_UART_CALLBACK_FAILED,
    SHELL_INIT_UART_RECEIVE_FAILED,
    SHELL_INIT_TASK_FAILED
} shell_init_error_t;

/**
 * @brief 初始化调试Shell (UART5)
 */
static int debug_shell_init(void)
{
    /* 创建队列 */
    g_debug_shell.rx_queue = xQueueCreate(SHELL_RX_QUEUE_SIZE, sizeof(uint8_t));
    if (g_debug_shell.rx_queue == NULL)
    {
        return SHELL_INIT_QUEUE_FAILED;
    }

    /* 创建互斥锁 */
    g_debug_shell.mutex = xSemaphoreCreateMutex();
    if (g_debug_shell.mutex == NULL)
    {
        vQueueDelete(g_debug_shell.rx_queue);
        return SHELL_INIT_MUTEX_FAILED;
    }

    /* 配置Shell函数指针 */
    g_debug_shell.shell.write = debug_shell_write;
    g_debug_shell.shell.read = debug_shell_read;
#if SHELL_USING_LOCK == 1
    g_debug_shell.shell.lock = debug_shell_lock;
    g_debug_shell.shell.unlock = debug_shell_unlock;
#endif

    /* 初始化Shell */
    shellInit(&g_debug_shell.shell, g_debug_shell.shell_buffer, SHELL_BUFFER_SIZE);

    /* 注册UART回调 */
    if (HAL_UART_RegisterCallback(g_debug_shell.uart_handle,
                                  HAL_UART_RX_COMPLETE_CB_ID,
                                  debug_shell_rx_callback) != HAL_OK)
    {
        vSemaphoreDelete(g_debug_shell.mutex);
        vQueueDelete(g_debug_shell.rx_queue);
        return SHELL_INIT_UART_CALLBACK_FAILED;
    }

    /* 启动接收 */
    if (HAL_UART_Receive_IT(g_debug_shell.uart_handle, &g_debug_shell.rx_byte, 1) != HAL_OK)
    {
        HAL_UART_UnRegisterCallback(g_debug_shell.uart_handle, HAL_UART_RX_COMPLETE_CB_ID);
        vSemaphoreDelete(g_debug_shell.mutex);
        vQueueDelete(g_debug_shell.rx_queue);
        return SHELL_INIT_UART_RECEIVE_FAILED;
    }

    /* 创建Shell任务 */
    if (xTaskCreate(debug_shell_task, "debug_shell",
                    SHELL_TASK_STACK_SIZE,
                    &g_debug_shell.shell,
                    SHELL_TASK_PRIORITY, NULL) != pdPASS)
    {
        HAL_UART_AbortReceive_IT(g_debug_shell.uart_handle);
        HAL_UART_UnRegisterCallback(g_debug_shell.uart_handle, HAL_UART_RX_COMPLETE_CB_ID);
        vSemaphoreDelete(g_debug_shell.mutex);
        vQueueDelete(g_debug_shell.rx_queue);
        return SHELL_INIT_TASK_FAILED;
    }

    return SHELL_INIT_SUCCESS;
}

/**
 * @brief 初始化Linux通信Shell (UART4)
 */
static int linux_shell_init(void)
{
    /* 创建队列 */
    g_linux_shell.rx_queue = xQueueCreate(SHELL_RX_QUEUE_SIZE, sizeof(uint8_t));
    if (g_linux_shell.rx_queue == NULL)
    {
        return SHELL_INIT_QUEUE_FAILED;
    }

    /* 创建互斥锁 */
    g_linux_shell.mutex = xSemaphoreCreateMutex();
    if (g_linux_shell.mutex == NULL)
    {
        vQueueDelete(g_linux_shell.rx_queue);
        return SHELL_INIT_MUTEX_FAILED;
    }

    /* 配置Shell函数指针 */
    g_linux_shell.shell.write = linux_shell_write;
    g_linux_shell.shell.read = linux_shell_read;
#if SHELL_USING_LOCK == 1
    g_linux_shell.shell.lock = linux_shell_lock;
    g_linux_shell.shell.unlock = linux_shell_unlock;
#endif

    /* 初始化Shell */
    shellInit(&g_linux_shell.shell, g_linux_shell.shell_buffer, SHELL_BUFFER_SIZE);

    /* 注册UART回调 */
    if (HAL_UART_RegisterCallback(g_linux_shell.uart_handle,
                                  HAL_UART_RX_COMPLETE_CB_ID,
                                  linux_shell_rx_callback) != HAL_OK)
    {
        vSemaphoreDelete(g_linux_shell.mutex);
        vQueueDelete(g_linux_shell.rx_queue);
        return SHELL_INIT_UART_CALLBACK_FAILED;
    }

    /* 启动接收 */
    if (HAL_UART_Receive_IT(g_linux_shell.uart_handle, &g_linux_shell.rx_byte, 1) != HAL_OK)
    {
        HAL_UART_UnRegisterCallback(g_linux_shell.uart_handle, HAL_UART_RX_COMPLETE_CB_ID);
        vSemaphoreDelete(g_linux_shell.mutex);
        vQueueDelete(g_linux_shell.rx_queue);
        return SHELL_INIT_UART_RECEIVE_FAILED;
    }

    /* 创建Shell任务 */
    if (xTaskCreate(linux_shell_task, "linux_shell",
                    SHELL_TASK_STACK_SIZE,
                    &g_linux_shell.shell,
                    SHELL_TASK_PRIORITY, NULL) != pdPASS)
    {
        HAL_UART_AbortReceive_IT(g_linux_shell.uart_handle);
        HAL_UART_UnRegisterCallback(g_linux_shell.uart_handle, HAL_UART_RX_COMPLETE_CB_ID);
        vSemaphoreDelete(g_linux_shell.mutex);
        vQueueDelete(g_linux_shell.rx_queue);
        return SHELL_INIT_TASK_FAILED;
    }

    return SHELL_INIT_SUCCESS;
}

/**
 * @brief 初始化两个Shell
 * @note 在main.c中调用此函数替代原来的user_shell_init()
 */
int shell_init(void)
{
    int ret;

    /* 初始化调试Shell (UART5) */
    ret = debug_shell_init();
    if (ret != SHELL_INIT_SUCCESS)
    {
        return ret;
    }

    /* 初始化Linux通信Shell (UART4) */
    ret = linux_shell_init();
    if (ret != SHELL_INIT_SUCCESS)
    {
        /* 如果Linux Shell失败，至少调试Shell还能用 */
        return ret;
    }

    return SHELL_INIT_SUCCESS;
}

/**
 * @brief 向 Linux 通信 Shell (UART4) 发送字符串数据
 * @param data: 要发送的字符串
 * @return 0成功, -1失败
 */
int linux_shell_send(const char *data)
{
    size_t len = strlen(data);
    if (len == 0)
    {
        return 0;
    }
    if (HAL_UART_Transmit(g_linux_shell.uart_handle, (uint8_t *)data, (uint16_t)len, SHELL_UART_TX_TIMEOUT) == HAL_OK)
    {
        return 0;
    }
    return -1;
}
/**
 * 
 */
int debug_shell_send(const char *data)
{
    size_t len = strlen(data);
    if (len == 0)
    {
        return 0;
    }
    if (HAL_UART_Transmit(g_debug_shell.uart_handle, (uint8_t *)data, (uint16_t)len, SHELL_UART_TX_TIMEOUT) == HAL_OK)
    {
        return 0;
    }
    return -1;
}

/* Upgrade uses the caller's transport, never an argument-selected UART. */
unsigned int ssf_shell_uart(void)
{
    Shell *current = shellGetCurrent();
    if (current == &g_linux_shell.shell) return 4;
    if (current == &g_debug_shell.shell) return 5;
    return 0;
}
