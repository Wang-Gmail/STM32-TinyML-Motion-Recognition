#include "esp8266.h"
#include "usart.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

/* Guard the fixed AT command buffers against overlong local settings. */
static uint8_t NetworkConfigured(void)
{
    return WIFI_SSID[0] && DEVICE_TOKEN[0] && PRODUCT_ID[0] && DEVICE_NAME[0]
        && sizeof(WIFI_SSID) + sizeof(WIFI_PASS) <= 78
        && sizeof(PRODUCT_ID) + sizeof(DEVICE_NAME) <= 58
        && sizeof(DEVICE_TOKEN) <= 260
        && sizeof(ONENET_SERVER) + sizeof(ONENET_PORT) <= 160;
}

static uint8_t alarm_flag = 0;
uint8_t rx_buf[512];
uint16_t rx_idx = 0;
static uint8_t mqtt_recv_flag = 0;

// 发送AT指令并检查响应
static uint8_t ESP8266_SendCmd(char *cmd, char *ack, uint16_t timeout)
{
    char buf[400];
    sprintf(buf, "%s\r\n", cmd);
    
    // 清空接收缓冲
    rx_idx = 0;
    memset(rx_buf, 0, sizeof(rx_buf));
    
    HAL_UART_Transmit(&huart3, (uint8_t*)buf, strlen(buf), 100);
    HAL_Delay(timeout);
    
    // 检查响应
    if(ack && strlen(ack) > 0)
    {
        if(strstr((char*)rx_buf, ack) != NULL)
            return 0;  // 成功
        else
            return 1;  // 失败
    }
    return 0;
}

// 初始化
uint8_t ESP8266_Init(void)
{
    if (!NetworkConfigured()) return 1;
    HAL_Delay(1000);
    
    // 测试AT指令
    if(ESP8266_SendCmd("AT", "OK", 500) != 0)
        return 1;  // 失败
    
    return 0;  // 成功
}

// 连接WiFi
uint8_t ESP8266_ConnectWiFi(void)
{
    if (!NetworkConfigured()) return 1;
    char cmd[100];
    
    ESP8266_SendCmd("AT+CWMODE=1", "OK", 300);
    
    sprintf(cmd, "AT+CWJAP=\"%s\",\"%s\"", WIFI_SSID, WIFI_PASS);
    if(ESP8266_SendCmd(cmd, "GOT IP", 8000) != 0)
        return 1;  // 失败
    
    HAL_Delay(1000);
    return 0;
}

// 连接MQTT
uint8_t ESP8266_ConnectOneNET(void)
{
    if (!NetworkConfigured()) return 1;
    char cmd[400];
    
    // 1. 配置MQTT
    sprintf(cmd, "AT+MQTTUSERCFG=0,1,\"%s\",\"%s\",\"%s\",0,0,\"\"", 
            DEVICE_NAME, PRODUCT_ID, DEVICE_TOKEN);
    ESP8266_SendCmd(cmd, "OK", 2000);
    
    // 2. 连接服务器
    sprintf(cmd, "AT+MQTTCONN=0,\"%s\",%s,1", ONENET_SERVER, ONENET_PORT);
    if(ESP8266_SendCmd(cmd, "MQTTCONNECTED", 5000) != 0)
    {
        // 可能已经连接了，继续
    }
    
    HAL_Delay(500);
    
    // 3. 订阅Topic
    sprintf(cmd, "AT+MQTTSUB=0,\"$sys/%s/%s/thing/property/set\",0", PRODUCT_ID, DEVICE_NAME);
    ESP8266_SendCmd(cmd, "OK", 1000);
    
    return 0;
}

// 上传数据
uint8_t ESP8266_PublishData(uint16_t action, uint8_t is_fall)
{
    if (!NetworkConfigured()) return 1;
    char cmd[300];
    char topic[100];
    
    (void)is_fall;
    
    sprintf(topic, "$sys/%s/%s/thing/property/post", PRODUCT_ID, DEVICE_NAME);
    sprintf(cmd, "AT+MQTTPUB=0,\"%s\",\"{\\\"id\\\":\\\"123\\\"\\,\\\"params\\\":{\\\"action\\\":{\\\"value\\\":%d}}}\",0,0", 
            topic, action);
    return ESP8266_SendCmd(cmd, "OK", 300);
}

// 回复云端
static void ESP8266_ReplyToCloud(char *id)
{
    char cmd[300];
    char topic[100];
    
    sprintf(topic, "$sys/%s/%s/thing/property/set_reply", PRODUCT_ID, DEVICE_NAME);
    sprintf(cmd, "AT+MQTTPUB=0,\"%s\",\"{\\\"id\\\":\\\"%s\\\"\\,\\\"code\\\":200\\,\\\"msg\\\":\\\"success\\\"}\",0,0", 
            topic, id);
    ESP8266_SendCmd(cmd, "OK", 300);
}

// 串口接收（中断调用，尽量简单）
void ESP8266_RxByte(uint8_t byte)
{
    if(rx_idx < sizeof(rx_buf) - 1)
    {
        rx_buf[rx_idx++] = byte;
        rx_buf[rx_idx] = '\0';
    }
    
    // 检测云端下发
    if(strstr((char*)rx_buf, "+MQTTSUBRECV") != NULL && byte == '}')
    {
        mqtt_recv_flag = 1;
    }
    
    // 防溢出
    if(rx_idx > 480)
    {
        rx_idx = 0;
        memset(rx_buf, 0, sizeof(rx_buf));
    }
}

// 主循环调用
void ESP8266_Process(void)
{
    if (!NetworkConfigured()) return;
    if(mqtt_recv_flag)
    {
        mqtt_recv_flag = 0;
        
        char *json_start = strchr((char*)rx_buf, '{');
        if(json_start && strstr(json_start, "fasong"))
        {
            // 提取id
            char id[20] = "1";
            char *id_pos = strstr(json_start, "\"id\":");
            if(id_pos)
            {
                id_pos += 6;
                int i = 0;
                while(*id_pos != '"' && i < 19)
                    id[i++] = *id_pos++;
                id[i] = '\0';
            }
            
            // 设置报警
            if(strstr(json_start, "true"))
                alarm_flag = 1;
            else if(strstr(json_start, "false"))
                alarm_flag = 0;
            
            // 回复云端
            ESP8266_ReplyToCloud(id);
        }
        
        rx_idx = 0;
        memset(rx_buf, 0, sizeof(rx_buf));
    }
}

uint8_t ESP8266_IsAlarm(void)
{
    return alarm_flag;
}

void ESP8266_SetAlarm(uint8_t en)
{
    alarm_flag = en;
}

void ESP8266_RxCallback(void) {}
void ESP8266_Subscribe(void) {}
void ESP8266_SendSetReply(void) {}
