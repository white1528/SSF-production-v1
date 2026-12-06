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

    static char line[256];
    static unsigned used;
    int result = ch;
    taskENTER_CRITICAL();
    line[used++] = (char)byte;
    if (byte == '\n' || used == sizeof(line) - 1) {
        line[used] = 0;
        if (debug_shell_send(line) != 0) result = EOF;
        used = 0;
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
