#include "myflash_store.h"
#include "usart.h"
#include <stdio.h>
#include <string.h>

static uint32_t flash_count = 0;  // 当前存储数量

// 初始化，统计已存储数量
void Flash_Init(void)
{
    uint32_t addr;
    uint32_t *p;
    
    flash_count = 0;
    
    for(addr = FLASH_STORAGE_START_ADDR; addr < FLASH_STORAGE_END_ADDR; addr += FLASH_DATA_SIZE)
    {
        p = (uint32_t*)addr;
        // 检查是否为空（擦除后为 0xFFFFFFFF）
        if(*p == 0xFFFFFFFF)
        {
            break;
        }
        flash_count++;
    }
}

// 获取存储数量
uint32_t Flash_GetCount(void)
{
    return flash_count;
}

// 保存一条数据
uint8_t Flash_SaveData(MPU6050_t *mpu_data)
{
    FlashData_t data;
    uint32_t addr;
    uint64_t *src;
    uint32_t i;
    HAL_StatusTypeDef status;
    
    // 检查是否已满
    if(flash_count >= FLASH_MAX_COUNT)
    {
        // 已满，先擦除
        Flash_EraseAll();
    }
    
    // 打包数据
    data.Ax = mpu_data->Ax;
    data.Ay = mpu_data->Ay;
    data.Az = mpu_data->Az;
    data.Gx = mpu_data->Gx;
    data.Gy = mpu_data->Gy;
    data.Gz = mpu_data->Gz;
    data.id = flash_count + 1;
    data.checksum = 0x12345678;  // 简单校验值
    
    // 计算写入地址
    addr = FLASH_STORAGE_START_ADDR + flash_count * FLASH_DATA_SIZE;
    
    // 解锁 Flash
    HAL_FLASH_Unlock();
    
    // 如果是第一条数据，需要先擦除
    if(flash_count == 0)
    {
        FLASH_EraseInitTypeDef erase;
        uint32_t error;
        
        erase.TypeErase = FLASH_TYPEERASE_PAGES;
        erase.Banks = FLASH_BANK_1;
        erase.Page = 63;  // 最后一页（第64页，从0开始）
        erase.NbPages = 1;
        
        status = HAL_FLASHEx_Erase(&erase, &error);
        if(status != HAL_OK)
        {
            HAL_FLASH_Lock();
            return 1;  // 擦除失败
        }
    }
    
    // 写入数据（每次写 8 字节，共写 4 次）
    src = (uint64_t*)&data;
    for(i = 0; i < 4; i++)
    {
        status = HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, addr + i * 8, src[i]);
        if(status != HAL_OK)
        {
            HAL_FLASH_Lock();
            return 2;  // 写入失败
        }
    }
    
    // 锁定 Flash
    HAL_FLASH_Lock();
    
    flash_count++;
    return 0;  // 成功
}

// 读取一条数据
uint8_t Flash_ReadData(uint32_t index, FlashData_t *data)
{
    uint32_t addr;
    
    if(index >= flash_count)
    {
        return 1;  // 索引超出范围
    }
    
    addr = FLASH_STORAGE_START_ADDR + index * FLASH_DATA_SIZE;
    memcpy(data, (void*)addr, sizeof(FlashData_t));
    
    return 0;
}

// 擦除所有数据
void Flash_EraseAll(void)
{
    FLASH_EraseInitTypeDef erase;
    uint32_t error;
    
    HAL_FLASH_Unlock();
    
    erase.TypeErase = FLASH_TYPEERASE_PAGES;
    erase.Banks = FLASH_BANK_1;
    erase.Page = 63;
    erase.NbPages = 1;
    
    HAL_FLASHEx_Erase(&erase, &error);
    
    HAL_FLASH_Lock();
    
    flash_count = 0;
}

// 串口打印所有数据
void Flash_PrintAll(void)
{
    FlashData_t data;
    uint32_t i;
    char buf[100];
    
    sprintf(buf, "Total: %lu records\r\n", flash_count);
    HAL_UART_Transmit(&huart1, (uint8_t*)buf, strlen(buf), 100);
    
    for(i = 0; i < flash_count; i++)
    {
        Flash_ReadData(i, &data);
        sprintf(buf, "[%lu] AX:%.2f AY:%.2f AZ:%.2f GX:%.1f GY:%.1f GZ:%.1f\r\n",
                data.id, data.Ax, data.Ay, data.Az, data.Gx, data.Gy, data.Gz);
        HAL_UART_Transmit(&huart1, (uint8_t*)buf, strlen(buf), 100);
    }
}
