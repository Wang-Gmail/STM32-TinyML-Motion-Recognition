#ifndef __MYFLASH_STORE_H
#define __MYFLASH_STORE_H

#include "main.h"
#include "mpu6050_soft.h"

// Flash 存储配置
#define FLASH_STORAGE_START_ADDR  0x0801F800  // 最后一页起始地址
#define FLASH_STORAGE_END_ADDR    0x0801FFFF  // 最后一页结束地址
#define FLASH_DATA_SIZE           32          // 每条数据 32 字节
#define FLASH_MAX_COUNT           64          // 最多存 64 条

// 数据结构（32字节）
typedef struct {
    float Ax;
    float Ay;
    float Az;
    float Gx;
    float Gy;
    float Gz;
    uint32_t id;
    uint32_t checksum;
} FlashData_t;

void Flash_Init(void);
uint8_t Flash_SaveData(MPU6050_t *mpu_data);
uint32_t Flash_GetCount(void);
uint8_t Flash_ReadData(uint32_t index, FlashData_t *data);
void Flash_EraseAll(void);
void Flash_PrintAll(void);

#endif
