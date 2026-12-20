#include "mpu6050_soft.h"
#include "i2c.h"

#define MPU6050_ADDR  0xD0
#define WHO_AM_I_REG  0x75
#define PWR_MGMT_1_REG 0x6B
#define SMPLRT_DIV_REG 0x19
#define ACCEL_CONFIG_REG 0x1C
#define GYRO_CONFIG_REG 0x1B
#define ACCEL_XOUT_H_REG 0x3B

// 全局变量，用于存储原始数据
uint8_t mpu6050_data_raw[14];

// 写一个字节
void MPU6050_WriteByte(uint8_t reg, uint8_t data)
{
    I2CStart();
    I2CSendByte(MPU6050_ADDR);
    I2CWaitAck();
    I2CSendByte(reg);
    I2CWaitAck();
    I2CSendByte(data);
    I2CWaitAck();
    I2CStop();
}

// 读一个字节
uint8_t MPU6050_ReadByte(uint8_t reg)
{
    uint8_t data;
    I2CStart();
    I2CSendByte(MPU6050_ADDR);
    I2CWaitAck();
    I2CSendByte(reg);
    I2CWaitAck();
    
    I2CStart();
    I2CSendByte(MPU6050_ADDR | 0x01);
    I2CWaitAck();
    data = I2CReceiveByte();
    I2CSendNotAck();
    I2CStop();
    return data;
}

// 读多个字节
void MPU6050_ReadBytes(uint8_t reg, uint8_t *buf, uint8_t len)
{
    uint8_t i;
    I2CStart();
    I2CSendByte(MPU6050_ADDR);
    I2CWaitAck();
    I2CSendByte(reg);
    I2CWaitAck();
    
    I2CStart();
    I2CSendByte(MPU6050_ADDR | 0x01);
    I2CWaitAck();
    
    for(i = 0; i < len; i++)
    {
        buf[i] = I2CReceiveByte();
        if(i < len - 1)
            I2CSendAck();
        else
            I2CSendNotAck();
    }
    I2CStop();
}

// 初始化
uint8_t MPU6050_Init_Soft(void)
{
    uint8_t check;
    
    I2CInit();  // 初始化GPIO
    
    check = MPU6050_ReadByte(WHO_AM_I_REG);
    
    if(check == 0x68)
    {
        MPU6050_WriteByte(PWR_MGMT_1_REG, 0x00);  // 唤醒
        MPU6050_WriteByte(SMPLRT_DIV_REG, 0x07);  // 采样率
        MPU6050_WriteByte(ACCEL_CONFIG_REG, 0x10); // 加速度量程 ±2g
        MPU6050_WriteByte(GYRO_CONFIG_REG, 0x10);  // 陀螺仪量程 ±250°/s
        return 0;  // 成功
    }
    return 1;  // 失败
}

// 读取所有数据
void MPU6050_Read_All_Soft(MPU6050_t *data)
{
    uint8_t buf[14];
    
    MPU6050_ReadBytes(ACCEL_XOUT_H_REG, buf, 14);
    
    data->Accel_X_RAW = (int16_t)(buf[0] << 8 | buf[1]);
    data->Accel_Y_RAW = (int16_t)(buf[2] << 8 | buf[3]);
    data->Accel_Z_RAW = (int16_t)(buf[4] << 8 | buf[5]);
    data->Gyro_X_RAW = (int16_t)(buf[8] << 8 | buf[9]);
    data->Gyro_Y_RAW = (int16_t)(buf[10] << 8 | buf[11]);
    data->Gyro_Z_RAW = (int16_t)(buf[12] << 8 | buf[13]);
    
    data->Ax = data->Accel_X_RAW / 4096.0;
    data->Ay = data->Accel_Y_RAW / 4096.0;
    data->Az = data->Accel_Z_RAW / 4096.0;
    data->Gx = data->Gyro_X_RAW / 32.8;
    data->Gy = data->Gyro_Y_RAW / 32.8;
    data->Gz = data->Gyro_Z_RAW / 32.8;
}

// 从原始数据中解析MPU6050数据
void MPU6050_ParseData(MPU6050_t *data)
{
    data->Accel_X_RAW = (int16_t)(mpu6050_data_raw[0] << 8 | mpu6050_data_raw[1]);
    data->Accel_Y_RAW = (int16_t)(mpu6050_data_raw[2] << 8 | mpu6050_data_raw[3]);
    data->Accel_Z_RAW = (int16_t)(mpu6050_data_raw[4] << 8 | mpu6050_data_raw[5]);
    data->Gyro_X_RAW = (int16_t)(mpu6050_data_raw[8] << 8 | mpu6050_data_raw[9]);
    data->Gyro_Y_RAW = (int16_t)(mpu6050_data_raw[10] << 8 | mpu6050_data_raw[11]);
    data->Gyro_Z_RAW = (int16_t)(mpu6050_data_raw[12] << 8 | mpu6050_data_raw[13]);
    
    data->Ax = data->Accel_X_RAW / 4096.0;
    data->Ay = data->Accel_Y_RAW / 4096.0;
    data->Az = data->Accel_Z_RAW / 4096.0;
    data->Gx = data->Gyro_X_RAW / 32.8;
    data->Gy = data->Gyro_Y_RAW / 32.8;
    data->Gz = data->Gyro_Z_RAW / 32.8;
}

// 初始化DMA传输
void MPU6050_Init_DMA(void)
{
    // 这里需要配置DMA通道，具体实现需要根据STM32G431的DMA控制器来编写
    // 由于是软件I2C，实际上我们使用的是定时器触发的轮询读取
    // 这里只需要初始化数据缓冲区
    for(int i = 0; i < 14; i++)
    {
        mpu6050_data_raw[i] = 0;
    }
}

// 启动DMA传输
void MPU6050_Start_DMA(void)
{
    // 对于软件I2C，我们使用定时器定期触发数据读取
    // 这里可以启动一个定时器中断，在中断中调用MPU6050_ReadBytes
    // 这里为了简单，我们直接调用一次读取
    MPU6050_ReadBytes(ACCEL_XOUT_H_REG, mpu6050_data_raw, 14);
}
