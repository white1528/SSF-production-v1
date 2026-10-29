#ifndef _SHELL_PORT_H_
#define _SHELL_PORT_H_

#include "shell.h"

/**
 * @brief 初始化两个Shell (调试Shell + Linux通信Shell)
 * @return 0成功, 其他失败
 */
int shell_init(void);

/**
 * @brief 向 Linux 通信 Shell (UART4) 发送字符串数据
 * @param data: 要发送的字符串
 * @return 0成功, -1失败
 */
int linux_shell_send(const char *data);


int debug_shell_send(const char *data);
#endif

