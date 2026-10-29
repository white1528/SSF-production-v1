/**
 * @file device_id.h
 * @brief STM32 Unique Device ID (UID) 读取模块
 * @author Your Name
 */

#ifndef DEVICE_ID_H
#define DEVICE_ID_H

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief 获取STM32芯片的唯一ID
 * @param uid: 存储UID的数组(至少12字节)
 * @return true: 获取成功, false: 获取失败
 */
bool device_id_get_uid(uint8_t uid[12]);

/**
 * @brief 将UID转换为可读字符串格式 (Hex格式)
 * @param uid: UID数组(至少12字节)
 * @param str: 输出字符串缓冲区(至少25字节: 12*2+1)
 */
void device_id_uid_to_hex_string(const uint8_t uid[12], char *str);

/**
 * @brief 将UID转换为简洁的SN格式 (Base36或自定义格式)
 *        例如: SCF-1A2B3C4D
 * @param uid: UID数组(至少12字节)
 * @param sn: 输出SN字符串缓冲区(至少13字节: 8+4+1)
 *        格式: SCF-XXXXYYYY (前4位和后4位)
 */
void device_id_generate_sn(const uint8_t uid[12], char *sn);

/**
 * @brief 获取简短的设备标识符(用于显示)
 *        例如: 1A2B3C4D
 * @param uid: UID数组(至少12字节)
 * @param id: 输出ID字符串缓冲区(至少9字节: 8+1)
 */
void device_id_get_short_id(const uint8_t uid[12], char *id);

#endif /* DEVICE_ID_H */
