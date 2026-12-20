#ifndef __MPU6050_SOFT_H
#define __MPU6050_SOFT_H

#include <stdint.h>
#include "stm32g4xx_hal.h"

/* 寄存器地址宏定义 */
#define ACCEL_XOUT_H_REG 0x3B

typedef struct
{
    int16_t Accel_X_RAW;
    int16_t Accel_Y_RAW;
    int16_t Accel_Z_RAW;
    double Ax;
    double Ay;
    double Az;

    int16_t Gyro_X_RAW;
    int16_t Gyro_Y_RAW;
    int16_t Gyro_Z_RAW;
    double Gx;
    double Gy;
    double Gz;
} MPU6050_t;

extern uint8_t mpu6050_data_raw[14];

/* 函数声明 */
void MPU6050_WriteByte(uint8_t reg, uint8_t data);
uint8_t MPU6050_ReadByte(uint8_t reg);
void MPU6050_ReadBytes(uint8_t reg, uint8_t *buf, uint8_t len);
uint8_t MPU6050_Init_Soft(void);
void MPU6050_Read_All_Soft(MPU6050_t *data);
void MPU6050_ParseData(MPU6050_t *data);
void MPU6050_Init_DMA(void);
void MPU6050_Start_DMA(void);

#endif
