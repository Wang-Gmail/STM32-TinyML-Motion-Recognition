#include "i2c.h"

#define DELAY_TIME  50  // 增加延时

// SDA 输入模式
void SDA_Input_Mode(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    GPIO_InitStructure.Pin = GPIO_PIN_7;
    GPIO_InitStructure.Mode = GPIO_MODE_INPUT;
    GPIO_InitStructure.Pull = GPIO_PULLUP;
    GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStructure);
}

// SDA 输出模式
void SDA_Output_Mode(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    GPIO_InitStructure.Pin = GPIO_PIN_7;
    GPIO_InitStructure.Mode = GPIO_MODE_OUTPUT_OD;  // 开漏
    GPIO_InitStructure.Pull = GPIO_PULLUP;
    GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStructure);
}

// SDA 输出
void SDA_Output(uint16_t val)
{
    if (val)
        GPIOA->BSRR = GPIO_PIN_7;
    else
        GPIOA->BRR = GPIO_PIN_7;
}

// SCL 输出
void SCL_Output(uint16_t val)
{
    if (val)
        GPIOA->BSRR = GPIO_PIN_6;
    else
        GPIOA->BRR = GPIO_PIN_6;
}

// SDA 读取
uint8_t SDA_Input(void)
{
    return (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_7) == GPIO_PIN_SET) ? 1 : 0;
}

// 延时
static void delay1(unsigned int n)
{
    uint32_t i;
    for (i = 0; i < n; ++i);
}

// 启动信号
void I2CStart(void)
{
    SDA_Output(1);
    delay1(DELAY_TIME);
    SCL_Output(1);
    delay1(DELAY_TIME);
    SDA_Output(0);      // SCL高时SDA下降 = 启动
    delay1(DELAY_TIME);
    SCL_Output(0);
    delay1(DELAY_TIME);
}

// 停止信号
void I2CStop(void)
{
    SCL_Output(0);
    delay1(DELAY_TIME);
    SDA_Output(0);
    delay1(DELAY_TIME);
    SCL_Output(1);
    delay1(DELAY_TIME);
    SDA_Output(1);      // SCL高时SDA上升 = 停止
    delay1(DELAY_TIME);
}

// 等待 ACK
unsigned char I2CWaitAck(void)
{
    unsigned short cErrTime = 50;  // 增加超时
    
    SDA_Input_Mode();
    delay1(DELAY_TIME);
    SCL_Output(1);
    delay1(DELAY_TIME);
    
    while(SDA_Input())
    {
        cErrTime--;
        delay1(DELAY_TIME);
        if (cErrTime == 0)
        {
            SDA_Output_Mode();
            I2CStop();
            return ERROR;
        }
    }
    
    SCL_Output(0);
    SDA_Output_Mode();
    delay1(DELAY_TIME);
    return SUCCESS;
}

// 发送 ACK
void I2CSendAck(void)
{
    SCL_Output(0);
    delay1(DELAY_TIME);
    SDA_Output(0);
    delay1(DELAY_TIME);
    SCL_Output(1);
    delay1(DELAY_TIME);
    SCL_Output(0);
    delay1(DELAY_TIME);
}

// 发送 NACK
void I2CSendNotAck(void)
{
    SCL_Output(0);
    delay1(DELAY_TIME);
    SDA_Output(1);
    delay1(DELAY_TIME);
    SCL_Output(1);
    delay1(DELAY_TIME);
    SCL_Output(0);
    delay1(DELAY_TIME);
}

// 发送一个字节
void I2CSendByte(unsigned char cSendByte)
{
    unsigned char i = 8;
    
    while (i--)
    {
        SCL_Output(0);
        delay1(DELAY_TIME);
        SDA_Output(cSendByte & 0x80);
        delay1(DELAY_TIME);
        cSendByte <<= 1;
        SCL_Output(1);
        delay1(DELAY_TIME);
    }
    
    SCL_Output(0);
    delay1(DELAY_TIME);
}

// 接收一个字节
unsigned char I2CReceiveByte(void)
{
    unsigned char i = 8;
    unsigned char cR_Byte = 0;
    
    SDA_Input_Mode();
    delay1(DELAY_TIME);
    
    while (i--)
    {
        cR_Byte <<= 1;
        SCL_Output(0);
        delay1(DELAY_TIME);
        SCL_Output(1);
        delay1(DELAY_TIME);
        if(SDA_Input())
            cR_Byte |= 0x01;
    }
    
    SCL_Output(0);
    delay1(DELAY_TIME);
    SDA_Output_Mode();
    
    return cR_Byte;
}

// 初始化
void I2CInit(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    
    GPIO_InitStructure.Pin = GPIO_PIN_7 | GPIO_PIN_6;
    GPIO_InitStructure.Mode = GPIO_MODE_OUTPUT_OD;  // 开漏输出
    GPIO_InitStructure.Pull = GPIO_PULLUP;
    GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStructure);
    
    // 初始状态：SCL和SDA都拉高
    SCL_Output(1);
    SDA_Output(1);
    delay1(DELAY_TIME);
}
