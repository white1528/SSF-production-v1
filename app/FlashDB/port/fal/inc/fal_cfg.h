#ifndef _FAL_CFG_H_
#define _FAL_CFG_H_

#define FAL_DEBUG 0  /* 关闭 FAL 调试日志，避免无锁 printf 污染 UART5 */
#define FAL_PART_HAS_TABLE_CFG  /* 启用分区表配置 */

/* 声明咱们用的Flash设备（这里是W25Q128） */
extern struct fal_flash_dev nor_flash0;

/* Flash设备表：告诉FAL咱们有哪些Flash */
#define FAL_FLASH_DEV_TABLE  \
{                           \
    &nor_flash0,         \
}

/* 分区表：把Flash分成不同的“存储区”，比如KVDB用一个区，TSDB用一个区 */
#ifdef FAL_PART_HAS_TABLE_CFG
#define FAL_PART_TABLE  \
{                       \
    /* 分区魔法字、分区名、对应Flash、起始地址、大小、保留位 */ \
    {FAL_PART_MAGIC_WORD,  "fdb_kvdb1",    "w25q128",   0,          1*1024*1024, 0},  /* KVDB用1MB: 0x000000~0x0FFFFF */ \
    {FAL_PART_MAGIC_WORD,  "fdb_run_log",  "w25q128",   0x100000,   2*1024*1024, 0},  /* 运行日志2MB: 0x100000~0x2FFFFF */ \
    {FAL_PART_MAGIC_WORD,  "fdb_fault_log","w25q128",   0x300000,   3*1024*1024, 0},  /* 故障日志3MB: 0x300000~0x5FFFFF */ \
    {FAL_PART_MAGIC_WORD,  "ota",          "w25q128",   0x600000,  10*1024*1024, 0},  /* OTA预留10MB: 0x600000~0xFFFFFF */ \
}
#endif /* FAL_PART_HAS_TABLE_CFG */

#endif /* _FAL_CFG_H_ */
