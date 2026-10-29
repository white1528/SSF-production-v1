/**
 * @file device_id.c
 * @brief STM32 Unique Device ID (UID) 读取模块实现
 */

#include "device_id.h"
#include <string.h>

/* STM32F1xx Unique ID Base Address */
#define UID_BASE            0x1FFFF7E8UL

/**
 * @brief 获取STM32芯片的唯一ID (96位 = 12字节)
 * @param uid: 存储UID的数组(至少12字节)
 * @return true: 获取成功, false: 获取失败
 */
bool device_id_get_uid(uint8_t uid[12])
{
    if (uid == NULL)
    {
        return false;
    }

    /* 读取96位UID (3个32位寄存器) */
    uint32_t *uid_ptr = (uint32_t *)UID_BASE;
    
    /* UID[31:0] */
    uint32_t uid_low = uid_ptr[0];
    /* UID[63:32] */
    uint32_t uid_mid = uid_ptr[1];
    /* UID[95:64] */
    uint32_t uid_high = uid_ptr[2];

    /* 转换为字节数组 (小端模式) */
    uid[0] = (uint8_t)(uid_low & 0xFF);
    uid[1] = (uint8_t)((uid_low >> 8) & 0xFF);
    uid[2] = (uint8_t)((uid_low >> 16) & 0xFF);
    uid[3] = (uint8_t)((uid_low >> 24) & 0xFF);

    uid[4] = (uint8_t)(uid_mid & 0xFF);
    uid[5] = (uint8_t)((uid_mid >> 8) & 0xFF);
    uid[6] = (uint8_t)((uid_mid >> 16) & 0xFF);
    uid[7] = (uint8_t)((uid_mid >> 24) & 0xFF);

    uid[8] = (uint8_t)(uid_high & 0xFF);
    uid[9] = (uint8_t)((uid_high >> 8) & 0xFF);
    uid[10] = (uint8_t)((uid_high >> 16) & 0xFF);
    uid[11] = (uint8_t)((uid_high >> 24) & 0xFF);

    return true;
}

/**
 * @brief 将UID转换为Hex字符串格式
 * @param uid: UID数组(至少12字节)
 * @param str: 输出字符串缓冲区(至少25字节)
 */
void device_id_uid_to_hex_string(const uint8_t uid[12], char *str)
{
    if (uid == NULL || str == NULL)
    {
        return;
    }

    char *p = str;
    for (int i = 0; i < 12; i++)
    {
        /* 将每个字节转换为2位Hex */
        uint8_t nibble_high = (uid[i] >> 4) & 0x0F;
        uint8_t nibble_low = uid[i] & 0x0F;

        *p++ = (nibble_high < 10) ? ('0' + nibble_high) : ('A' + nibble_high - 10);
        *p++ = (nibble_low < 10) ? ('0' + nibble_low) : ('A' + nibble_low - 10);
    }
    *p = '\0';
}

/**
 * @brief 获取简短的设备标识符(8位Hex)
 *        例如: 1A2B3C4D
 * @param uid: UID数组(至少12字节)
 * @param id: 输出ID字符串缓冲区(至少9字节)
 */
void device_id_get_short_id(const uint8_t uid[12], char *id)
{
    if (uid == NULL || id == NULL)
    {
        return;
    }

    /* 使用UID的低4字节来生成8位Hex ID */
    char *p = id;
    
    /* 取UID[3], UID[2], UID[1], UID[0] 的各低位生成8位ID */
    uint8_t bytes_to_use[] = {uid[3], uid[2], uid[1], uid[0]};
    
    for (int i = 0; i < 4; i++)
    {
        uint8_t nibble_high = (bytes_to_use[i] >> 4) & 0x0F;
        uint8_t nibble_low = bytes_to_use[i] & 0x0F;

        *p++ = (nibble_high < 10) ? ('0' + nibble_high) : ('A' + nibble_high - 10);
        *p++ = (nibble_low < 10) ? ('0' + nibble_low) : ('A' + nibble_low - 10);
    }
    *p = '\0';
}

/**
 * @brief 生成设备SN序列号
 *        格式: SCF-XXXXXXXX (产品前缀 + 8位Hex ID)
 * @param uid: UID数组(至少12字节)
 * @param sn: 输出SN字符串缓冲区(至少13字节)
 */
void device_id_generate_sn(const uint8_t uid[12], char *sn)
{
    if (uid == NULL || sn == NULL)
    {
        return;
    }

    /* 复制前缀 */
    const char *prefix = "SCF-";
    strcpy(sn, prefix);

    /* 获取8位短ID并追加 */
    char short_id[9];
    device_id_get_short_id(uid, short_id);
    strcat(sn, short_id);
}
