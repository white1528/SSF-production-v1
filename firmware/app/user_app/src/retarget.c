#include "main.h"
#include <stdio.h>

extern UART_HandleTypeDef huart5;

#if defined(__ARMCC_VERSION)
int fputc(int ch, FILE* f)
{
    uint8_t c = (uint8_t)ch;
    HAL_UART_Transmit(&huart5, &c, 1, 10);
    return ch;
}
#else
int __io_putchar(int ch)
{
    uint8_t c = (uint8_t)ch;
    HAL_UART_Transmit(&huart5, &c, 1, 10);
    return ch;
}

int _write(int file, char* ptr, int len)
{
    (void)file;
    HAL_UART_Transmit(&huart5, (uint8_t*)ptr, (uint16_t)len, 10);
    return len;
}
#endif


