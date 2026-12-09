#include "main.h"
#include "shell_port.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>

extern UART_HandleTypeDef huart5;

/* Before the scheduler starts UART5 has a single producer. Once it starts,
 * send diagnostic lines through the same mailbox as other unsolicited frames. */
static int debug_putchar(int ch)
{
    uint8_t byte = (uint8_t)ch;
    if (xTaskGetSchedulerState() == taskSCHEDULER_NOT_STARTED)
        return HAL_UART_Transmit(&huart5, &byte, 1, 10) == HAL_OK ? ch : EOF;

    /* 临界区保护缓冲区及写入位置，换行或缓冲区写满时入队并重置位置。 */
    static struct {
        char line[256]; /* 待入队的诊断文字，末尾留一个字节写入字符串结束符。 */
        unsigned used;  /* 已写入的字节数，也是下一个写入位置。 */
    } pending;
    int result = ch;
    taskENTER_CRITICAL();
    pending.line[pending.used++] = (char)byte;
    if (byte == '\n' || pending.used == sizeof(pending.line) - 1) {
        pending.line[pending.used] = 0;
        if (debug_shell_send(pending.line) != 0) result = EOF;
        pending.used = 0;
    }
    taskEXIT_CRITICAL();
    return result;
}

#if defined(__ARMCC_VERSION)
int fputc(int ch, FILE *f)
{
    (void)f;
    return debug_putchar(ch);
}
#else
int __io_putchar(int ch)
{
    return debug_putchar(ch);
}

int _write(int file, char *ptr, int len)
{
    (void)file;
    for (int i = 0; i < len; ++i)
        if (debug_putchar(ptr[i]) == EOF) return i ? i : -1;
    return len;
}
#endif
