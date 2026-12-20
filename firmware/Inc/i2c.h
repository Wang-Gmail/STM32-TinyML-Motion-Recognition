#ifndef __I2C_H
#define __I2C_H

#include "stm32g4xx_hal.h"

#define SUCCESS 0
#define ERROR   1

void I2CStart(void);
void I2CStop(void);
unsigned char I2CWaitAck(void);
void I2CSendAck(void);
void I2CSendNotAck(void);
void I2CSendByte(unsigned char cSendByte);
unsigned char I2CReceiveByte(void);
void I2CInit(void);

#endif
