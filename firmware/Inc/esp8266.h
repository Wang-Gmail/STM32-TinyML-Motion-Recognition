#ifndef __ESP8266_H
#define __ESP8266_H

#include "main.h"

/* Local configuration is excluded from Git. */
#ifdef USE_LOCAL_ONENET
#include "network.local.h"
#else
#include "network.example.h"
#endif

uint8_t ESP8266_Init(void);
uint8_t ESP8266_ConnectWiFi(void);
uint8_t ESP8266_ConnectOneNET(void);
uint8_t ESP8266_PublishData(uint16_t action, uint8_t is_fall);
void ESP8266_Process(void);
uint8_t ESP8266_IsAlarm(void);
void ESP8266_SetAlarm(uint8_t en);
void ESP8266_RxByte(uint8_t byte);
void ESP8266_RxCallback(void);
void ESP8266_Subscribe(void);
void ESP8266_SendSetReply(void);

#endif
