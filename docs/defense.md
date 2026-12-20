> 历史答辩讲稿。指标和硬件描述为当时记录，未重新实测，最终类别及采集方式以仓库说明为准。

# 嵌入式系统高级应用 - 完整答辩材料

## 一、项目总体介绍（开场 1-2分钟）

### 开场白示例
> "各位老师好，我的项目是基于STM32G431RBT6开发板的**人体运动分类识别系统**。本项目实现了从传感器数据采集、LCD实时显示、Flash数据存储、边缘AI推理到物联网云端上报的完整AIoT系统。下面我将按照四个任务逐一介绍实现思路。"

### 项目完成情况总览
| 任务 | 内容 | 分值 | 完成情况 |
|------|------|------|----------|
| 任务1 | MPU6050采集 + LCD显示 + Flash存储 | 25分 | ✅ 完成 |
| 任务2 | NanoEdge AI模型训练与部署 | 25分 | ✅ 完成 |
| 任务3 | 佩戴人体实时识别(>90%准确率) | 25分 | ✅ 完成 |
| 任务4 | ESP8266 + OneNET云平台 + 报警 | 25分 | ✅ 完成 |

---

## 二、任务1详解：MPU6050数据采集与显示（25分）

### 2.1 I2C通信实现

**使用软件I2C的原因：**
- 更灵活，可以使用任意GPIO引脚
- 便于调试和时序控制
- 适合低速传感器通信

**关键代码解析（i2c.c）：**

```c
// GPIO配置：PA6=SCL, PA7=SDA
// 使用开漏输出模式，配合上拉电阻
GPIO_InitStructure.Mode = GPIO_MODE_OUTPUT_OD;  // 开漏输出
GPIO_InitStructure.Pull = GPIO_PULLUP;          // 内部上拉

// I2C起始信号：SCL高电平时，SDA产生下降沿
void I2CStart(void)
{
    SDA_Output(1);  // SDA先拉高
    SCL_Output(1);  // SCL拉高
    SDA_Output(0);  // SDA产生下降沿 → 起始条件
    SCL_Output(0);  // 准备发送数据
}

// I2C停止信号：SCL高电平时，SDA产生上升沿
void I2CStop(void)
{
    SDA_Output(0);  // SDA先拉低
    SCL_Output(1);  // SCL拉高
    SDA_Output(1);  // SDA产生上升沿 → 停止条件
}
```

**答辩要点：**
> "I2C是一种双线制串行总线协议，由SCL时钟线和SDA数据线组成。我使用软件模拟I2C，通过PA6和PA7两个GPIO引脚实现。起始信号是SCL高电平时SDA下降沿，停止信号是SCL高电平时SDA上升沿。"

### 2.2 MPU6050初始化与数据读取

**关键代码解析（mpu6050_soft.c）：**

```c
// MPU6050初始化
uint8_t MPU6050_Init_Soft(void)
{
    // 1. 读取WHO_AM_I寄存器验证设备
    check = MPU6050_ReadByte(WHO_AM_I_REG);  // 应返回0x68
    
    if(check == 0x68)  // 设备ID正确
    {
        // 2. 唤醒MPU6050（默认睡眠模式）
        MPU6050_WriteByte(PWR_MGMT_1_REG, 0x00);
        
        // 3. 设置采样率分频器（采样率 = 陀螺仪输出率 / (1 + SMPLRT_DIV)）
        MPU6050_WriteByte(SMPLRT_DIV_REG, 0x07);  // 采样率约125Hz
        
        // 4. 配置加速度计量程 ±8g（灵敏度4096 LSB/g）
        MPU6050_WriteByte(ACCEL_CONFIG_REG, 0x10);
        
        // 5. 配置陀螺仪量程 ±1000°/s（灵敏度32.8 LSB/°/s）
        MPU6050_WriteByte(GYRO_CONFIG_REG, 0x10);
        
        return 0;  // 初始化成功
    }
    return 1;  // 初始化失败
}

// 连续读取14字节数据（加速度6B + 温度2B + 陀螺仪6B）
void MPU6050_ReadBytes(uint8_t reg, uint8_t *buf, uint8_t len)
{
    I2CStart();
    I2CSendByte(MPU6050_ADDR);     // 发送设备地址（写）
    I2CWaitAck();
    I2CSendByte(reg);              // 发送寄存器地址
    I2CWaitAck();
    
    I2CStart();                     // 重复起始条件
    I2CSendByte(MPU6050_ADDR | 0x01); // 发送设备地址（读）
    I2CWaitAck();
    
    for(i = 0; i < len; i++)
    {
        buf[i] = I2CReceiveByte();
        if(i < len - 1)
            I2CSendAck();   // 继续读取
        else
            I2CSendNotAck(); // 最后一个字节发送NACK
    }
    I2CStop();
}

// 数据解析：原始数据转换为物理量
void MPU6050_ParseData(MPU6050_t *data)
{
    // 合并高低字节（大端序）
    data->Accel_X_RAW = (int16_t)(mpu6050_data_raw[0] << 8 | mpu6050_data_raw[1]);
    
    // 转换为物理量
    data->Ax = data->Accel_X_RAW / 4096.0;  // 单位：g
    data->Gx = data->Gyro_X_RAW / 32.8;     // 单位：°/s
}
```

**答辩要点：**
> "MPU6050是InvenSense公司的6轴MEMS传感器，包含3轴加速度计和3轴陀螺仪。初始化时先通过WHO_AM_I寄存器验证设备ID为0x68，然后配置量程和采样率。数据采集时连续读取从0x3B开始的14个字节，包含加速度、温度和陀螺仪数据。原始数据是16位有符号整数，需要除以灵敏度系数转换为g和°/s。"

### 2.3 DMA传输说明

**代码解析（mpu6050_soft.c）：**

```c
// 全局数据缓冲区
uint8_t mpu6050_data_raw[14];

// "DMA"函数（实际是软件I2C的快速读取封装）
void MPU6050_Start_DMA(void)
{
    // 一次性读取14字节到全局缓冲区
    MPU6050_ReadBytes(ACCEL_XOUT_H_REG, mpu6050_data_raw, 14);
}
```

**答辩要点：**
> "由于使用软件I2C，没有使用硬件DMA。但我封装了`MPU6050_Start_DMA()`函数，一次性读取14字节数据到全局缓冲区，然后在主循环中解析，这样可以减少I2C总线操作次数，提高效率。如果使用硬件I2C+DMA，可以在后台传输数据，CPU无需等待。"

### 2.4 LCD波形显示

**关键代码解析（wave.c）：**

```c
// 三种显示模式
typedef enum {
    DISPLAY_MODE_ALL_CHANNELS = 0,   // 六通道同时显示
    DISPLAY_MODE_SINGLE_CHANNEL,     // 单通道全屏显示
    DISPLAY_MODE_AI_INFERENCE        // AI推理模式
} DisplayMode_t;

// 波形绘制核心逻辑
void Wave_Update(MPU6050_t *data)
{
    // 1. 数据滤波（移动平均）
    smoothed_data = (new_data * 4.0f +
                    wave_buf[WAVE_POINTS - 1] * 3.0f +
                    wave_buf[WAVE_POINTS - 2] * 2.0f +
                    wave_buf[WAVE_POINTS - 3] * 1.0f) / 10.0f;
    
    // 2. 数据左移，新数据入队（环形缓冲区思想）
    for(i = 0; i < WAVE_POINTS - WAVE_STEP; i++)
        wave_buf[i] = wave_buf[i + WAVE_STEP];
    
    // 3. 线性插值填充，使波形平滑
    for(i = 0; i < WAVE_STEP; i++)
    {
        float ratio = (float)(i + 1) / (float)(WAVE_STEP + 1);
        wave_buf[WAVE_POINTS - WAVE_STEP + i] = 
            last_data + (smoothed_data - last_data) * ratio;
    }
    
    // 4. 数据映射到Y坐标
    for(i = 0; i < WAVE_POINTS; i++)
        new_y[i] = DataToY(wave_buf[i], min_val, max_val);
    
    // 5. 擦除旧线、绘制新线
    for(i = 0; i < WAVE_POINTS - 1; i++)
    {
        LCD_DrawLine2(last_y[i], x1, last_y[i+1], x2, White);  // 擦除
        LCD_DrawLine2(new_y[i], x1, new_y[i+1], x2, Black);    // 绘制
    }
}
```

**答辩要点：**
> "波形显示采用滚动刷新方式。核心算法是：1）对新数据进行移动平均滤波减少噪声；2）使用环形缓冲区存储历史数据，新数据入队时旧数据出队；3）使用线性插值使波形平滑过渡；4）将数据值映射到屏幕Y坐标；5）先用白色擦除旧线，再用黑色绘制新线。支持六轴同时显示和单轴全屏显示两种模式。"

### 2.5 Flash存储功能

**关键代码解析（myflash_store.c）：**

```c
// Flash存储参数
#define FLASH_STORAGE_START_ADDR  0x0801F800  // Flash最后一页（Page 63）
#define FLASH_DATA_SIZE           32          // 每条数据32字节
#define FLASH_MAX_COUNT           64          // 最多存储64条

// 数据结构（32字节对齐）
typedef struct {
    float Ax, Ay, Az;    // 加速度（12字节）
    float Gx, Gy, Gz;    // 陀螺仪（12字节）
    uint32_t id;         // 序号（4字节）
    uint32_t checksum;   // 校验值（4字节）
} FlashData_t;

// 保存数据到Flash
uint8_t Flash_SaveData(MPU6050_t *mpu_data)
{
    // 1. 检查是否已满，满则先擦除
    if(flash_count >= FLASH_MAX_COUNT)
        Flash_EraseAll();
    
    // 2. 打包数据
    data.Ax = mpu_data->Ax;
    // ... 其他字段
    data.checksum = 0x12345678;
    
    // 3. 计算写入地址
    addr = FLASH_STORAGE_START_ADDR + flash_count * FLASH_DATA_SIZE;
    
    // 4. 解锁Flash
    HAL_FLASH_Unlock();
    
    // 5. 写入数据（双字写入，每次8字节）
    for(i = 0; i < 4; i++)
    {
        HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, 
                         addr + i * 8, src[i]);
    }
    
    // 6. 锁定Flash
    HAL_FLASH_Lock();
    
    flash_count++;
    return 0;
}

// 串口打印所有存储的数据
void Flash_PrintAll(void)
{
    sprintf(buf, "Total: %lu records\r\n", flash_count);
    HAL_UART_Transmit(&huart1, (uint8_t*)buf, strlen(buf), 100);
    
    for(i = 0; i < flash_count; i++)
    {
        Flash_ReadData(i, &data);
        sprintf(buf, "[%lu] AX:%.2f AY:%.2f ...\r\n", 
                data.id, data.Ax, data.Ay, ...);
        HAL_UART_Transmit(&huart1, (uint8_t*)buf, strlen(buf), 100);
    }
}
```

**答辩要点：**
> "Flash存储使用STM32内部Flash的最后一页（Page 63，地址0x0801F800），每条数据32字节，最多存储64条。写入Flash需要先解锁，STM32G4系列每次写入必须是双字（8字节）。读取时通过地址偏移计算找到对应数据。按键B1触发存储，B2清除所有数据，串口命令可以查询存储数量和内容。"

### 2.6 按键功能

**关键代码解析（key.c）：**

```c
// 按键定义（假设低电平有效）
#define B1  HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_0)
#define B2  HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_1)
#define B3  HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_2)
#define B4  HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0)

// 支持长按检测的按键扫描
Key_TypeDef key_scan(void)
{
    // B3支持长按（切换六轴/单轴模式）
    if(B3 == KEY_DOWN)
    {
        if(key3_up == true)
        {
            key3_press_time = HAL_GetTick();  // 记录按下时间
        }
        else
        {
            // 检测是否达到长按时间（1000ms）
            if(HAL_GetTick() - key3_press_time >= LONG_PRESS_TIME)
            {
                return KEY_3_LONG;  // 返回长按事件
            }
        }
    }
    else
    {
        // 按键释放，如果没触发长按则为短按
        if(!key3_long_detected)
            return KEY_3;  // 返回短按事件
    }
}
```

**按键功能表：**
| 按键 | 功能 |
|------|------|
| B1 | 存储当前6轴数据到Flash |
| B2 | 清除所有Flash数据 |
| B3短按 | 单轴模式下切换显示通道 |
| B3长按 | 切换六轴/单轴显示模式 |
| B4 | 切换AI模式/波形显示模式 |

---

## 三、任务2详解：AI模型训练与部署（25分）

### 3.1 数据采集流程

```
1. 将设备固定在手腕/手持
2. 通过串口输出CSV格式数据：
   格式：Ax,Ay,Az,Gx,Gy,Gz,
   示例：0.12,-0.05,0.98,1.23,-0.45,0.67,

3. 采集不同动作样本：
   - wave（挥手）
   - static（静止）
   - rotate（旋转手腕）
   - clap（拍手）
   
4. 每个动作采集约100-500个样本序列
```

### 3.2 NanoEdge AI Studio训练

```
训练流程：
1. 导入CSV数据，按类别分文件夹
2. 配置传感器类型：6轴加速度计+陀螺仪
3. 设置采样点数：DATA_INPUT_USER（如64或128）
4. 选择分类任务（N-Class Classification）
5. 点击"Find Best Model"自动搜索
6. 验证准确率，选择最优模型
7. 导出：libneai.a + NanoEdgeAI.h + knowledge.h
```

### 3.3 模型部署代码

**关键代码解析（nanoai.c）：**

```c
// 类别定义
#define CLASS_NUMBER 4  // 4个类别

const char *id2class[CLASS_NUMBER + 1] = {
    "unknown",   // ID=0
    "wave",      // ID=1 挥手
    "static",    // ID=2 静止
    "rotate",    // ID=3 旋转 ⚠️异常行为
    "clap"       // ID=4 拍手
};

// 输入缓冲区：6轴 × 采样点数
static float input_buffer[NEAI_BUFFER_SIZE];  // 6 * DATA_INPUT_USER

// 初始化AI模型
uint8_t NanoAI_Init(void)
{
    // 加载知识库（训练好的模型参数）
    state = neai_classification_init(knowledge);
    
    if (state == NEAI_OK) {
        is_initialized = 1;
        return 0;
    }
    return 1;
}

// 添加样本
uint8_t NanoAI_AddSample(MPU6050_t *data)
{
    // 按格式存储：[Ax1,Ay1,Az1,Gx1,Gy1,Gz1, Ax2,Ay2,Az2,...]
    uint16_t base_index = sample_count * AXIS_NUMBER;
    
    input_buffer[base_index + 0] = data->Ax;
    input_buffer[base_index + 1] = data->Ay;
    input_buffer[base_index + 2] = data->Az;
    input_buffer[base_index + 3] = data->Gx;
    input_buffer[base_index + 4] = data->Gy;
    input_buffer[base_index + 5] = data->Gz;
    
    sample_count++;
    
    // 收集满指定数量后执行推理
    if (sample_count >= DATA_INPUT_USER) {
        NanoAI_Classify(&id_class, output_buffer);
        sample_count = 0;  // 重置
        return 1;  // 返回1表示完成一次推理
    }
    return 0;
}

// 执行分类推理
uint8_t NanoAI_Classify(uint16_t *id_class, float *probabilities)
{
    // 调用NanoEdge AI库函数
    state = neai_classification(input_buffer, output_buffer, id_class);
    
    // 保存结果
    last_class_id = *id_class;
    
    return (state == NEAI_OK) ? 0 : 1;
}
```

**答辩要点：**
> "NanoEdge AI Studio是ST官方的自动机器学习工具，无需深度学习知识。我采集了4种动作的数据，每种约200个样本。工具自动搜索最优模型架构和参数，生成C库文件。部署时，每收集满DATA_INPUT_USER个采样点就执行一次推理，输出类别ID和各类别概率。模型在MCU上实时运行，不依赖云端。"

### 3.4 串口输出结果

```
========== Classification Result ==========
Detected: wave (ID: 1)

Probabilities:
  wave: 85.32%
  static: 5.21%
  rotate: 6.45%
  clap: 3.02%
===========================================
```

---

## 四、任务3详解：佩戴人体实时识别（25分）

### 4.1 轻量化优化策略

```
1. 减少输入特征：
   - 原始：6轴 × 128采样点 = 768个特征
   - 优化：6轴 × 64采样点 = 384个特征
   
2. 简化类别：只保留4类（wave/static/rotate/clap）

3. 采样率匹配：
   - 主循环约50Hz采样
   - 训练和推理使用相同频率
```

### 4.2 实时显示实现

**主循环代码（main.c）：**

```c
while(1)
{
    // 读取传感器数据
    MPU6050_Start_DMA();
    MPU6050_ParseData(&mpu6050_data);
    
    if(current_display_mode == DISPLAY_MODE_AI_INFERENCE)
    {
        // 添加样本并检测是否完成推理
        uint8_t inference_done = NanoAI_AddSample(&mpu6050_data);
        
        // 实时显示当前识别结果
        const char* action_name = NanoAI_GetLastClassName();
        sprintf(lcd_buffer, "Action: %s      ", action_name);
        LCD_DisplayStringLine(Line2, (uint8_t*)lcd_buffer);
        
        // 显示采样进度
        if (inference_done) {
            sprintf(lcd_buffer, "Samples: 0/%d  ", DATA_INPUT_USER);
        } else {
            uint16_t current_samples = NanoAI_GetSampleCount();
            sprintf(lcd_buffer, "Samples: %d/%d  ", 
                    current_samples, DATA_INPUT_USER);
        }
        LCD_DisplayStringLine(Line1, (uint8_t*)lcd_buffer);
    }
}
```

### 4.3 准确率保证措施

```
1. 训练数据质量：
   - 真实佩戴采集，不是桌面模拟
   - 每个动作做多次，覆盖不同幅度和速度
   
2. 数据预处理：
   - 移动平均滤波去除高频噪声
   - 归一化到合适范围
   
3. 采样一致性：
   - 训练和推理使用相同的采样率
   - 相同的数据排列格式（Ax,Ay,Az,Gx,Gy,Gz交错）
   
4. 测试验证：
   - 分类别统计准确率
   - 使用混淆矩阵分析易混淆类别
```

---

## 五、任务4详解：物联网上报与报警（25分）

### 5.1 ESP8266初始化与WiFi连接

**关键代码解析（esp8266.c）：**

```c
// AT指令发送封装
static uint8_t ESP8266_SendCmd(char *cmd, char *ack, uint16_t timeout)
{
    char buf[400];
    sprintf(buf, "%s\r\n", cmd);  // 添加回车换行
    
    rx_idx = 0;
    memset(rx_buf, 0, sizeof(rx_buf));
    
    // 发送AT指令
    HAL_UART_Transmit(&huart3, (uint8_t*)buf, strlen(buf), 100);
    HAL_Delay(timeout);  // 等待响应
    
    // 检查响应中是否包含期望的ACK
    if(strstr((char*)rx_buf, ack) != NULL)
        return 0;  // 成功
    return 1;  // 失败
}

// WiFi连接
uint8_t ESP8266_ConnectWiFi(void)
{
    // 1. 设置Station模式
    ESP8266_SendCmd("AT+CWMODE=1", "OK", 300);
    
    // 2. 连接WiFi热点
    sprintf(cmd, "AT+CWJAP=\"%s\",\"%s\"", WIFI_SSID, WIFI_PASS);
    if(ESP8266_SendCmd(cmd, "GOT IP", 8000) != 0)
        return 1;  // 连接失败
    
    return 0;
}
```

### 5.2 MQTT连接OneNET平台

```c
uint8_t ESP8266_ConnectOneNET(void)
{
    // 1. 配置MQTT用户信息
    // 格式：AT+MQTTUSERCFG=<LinkID>,<scheme>,<client_id>,<username>,<password>,...
    sprintf(cmd, "AT+MQTTUSERCFG=0,1,\"%s\",\"%s\",\"%s\",0,0,\"\"", 
            DEVICE_NAME,    // Client ID（设备名）
            PRODUCT_ID,     // Username（产品ID）
            DEVICE_TOKEN);  // Password（设备Token）
    ESP8266_SendCmd(cmd, "OK", 2000);
    
    // 2. 连接MQTT服务器
    // OneNET地址：mqtts.heclouds.com:1883
    sprintf(cmd, "AT+MQTTCONN=0,\"%s\",%s,1", ONENET_SERVER, ONENET_PORT);
    ESP8266_SendCmd(cmd, "MQTTCONNECTED", 5000);
    
    // 3. 订阅属性设置Topic（接收云端下发）
    // 格式：$sys/{产品ID}/{设备名}/thing/property/set
    sprintf(cmd, "AT+MQTTSUB=0,\"$sys/%s/%s/thing/property/set\",0", 
            PRODUCT_ID, DEVICE_NAME);
    ESP8266_SendCmd(cmd, "OK", 1000);
    
    return 0;
}
```

### 5.3 数据上报

```c
// 上传运动分类结果
uint8_t ESP8266_PublishData(uint16_t action, uint8_t is_fall)
{
    char topic[100];
    char cmd[300];
    
    // Topic格式：$sys/{产品ID}/{设备名}/thing/property/post
    sprintf(topic, "$sys/%s/%s/thing/property/post", PRODUCT_ID, DEVICE_NAME);
    
    // JSON数据格式（OneNET物模型格式）
    // {"id":"123","params":{"action":{"value":1}}}
    sprintf(cmd, "AT+MQTTPUB=0,\"%s\","
            "\"{\\\"id\\\":\\\"123\\\"\\,\\\"params\\\":{\\\"action\\\":{\\\"value\\\":%d}}}\","
            "0,0", topic, action);
    
    ESP8266_SendCmd(cmd, "OK", 300);
    return 0;
}
```

### 5.4 接收云端指令与报警

```c
// 串口接收回调（在中断中调用）
void ESP8266_RxByte(uint8_t byte)
{
    rx_buf[rx_idx++] = byte;
    
    // 检测是否收到MQTT订阅消息
    if(strstr((char*)rx_buf, "+MQTTSUBRECV") != NULL && byte == '}')
    {
        mqtt_recv_flag = 1;  // 标记有新消息
    }
}

// 主循环处理云端指令
void ESP8266_Process(void)
{
    if(mqtt_recv_flag)
    {
        mqtt_recv_flag = 0;
        
        // 解析JSON，查找"fasong"属性
        char *json_start = strchr((char*)rx_buf, '{');
        if(json_start && strstr(json_start, "fasong"))
        {
            // 根据值设置报警标志
            if(strstr(json_start, "true"))
                alarm_flag = 1;  // 触发报警
            else if(strstr(json_start, "false"))
                alarm_flag = 0;  // 取消报警
            
            // 回复云端
            ESP8266_ReplyToCloud(id);
        }
        
        // 清空缓冲区
        rx_idx = 0;
        memset(rx_buf, 0, sizeof(rx_buf));
    }
}
```

### 5.5 LED报警控制

**主循环中的报警逻辑（main.c）：**

```c
// LED报警控制 - 闪烁5秒后自动关闭
uint8_t current_alarm_state = ESP8266_IsAlarm();
uint32_t current_tick = HAL_GetTick();

// 检测报警上升沿（从0->1）
if (current_alarm_state && !last_alarm_state)
{
    alarm_active = 1;
    alarm_start_tick = current_tick;
}

// 报警进行中
if (alarm_active)
{
    // 检查是否超过5秒
    if (current_tick - alarm_start_tick >= 5000)
    {
        // 5秒到，关闭报警
        alarm_active = 0;
        ESP8266_SetAlarm(0);
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_15, GPIO_PIN_RESET);
    }
    else
    {
        // LED快速闪烁（200ms周期）
        if (current_tick - led_tick >= 100)
        {
            led_tick = current_tick;
            led_state = !led_state;
            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_15, 
                            led_state ? GPIO_PIN_SET : GPIO_PIN_RESET);
        }
    }
}
```

**异常行为判定逻辑：**

```c
// 推理完成后判断是否异常
uint16_t class_id = NanoAI_GetLastClassID();

// rotate(3) 和 jump(4) 被认为是异常行为
uint8_t is_abnormal = 0;
if (class_id == 3 || class_id == 4)
{
    is_abnormal = 1;
}

// 上传到云端（包含动作类型和是否异常）
ESP8266_PublishData(class_id, is_abnormal);
```

**答辩要点：**
> "ESP8266通过AT指令与STM32通信，使用MQTT协议连接OneNET物联网平台。上行数据使用物模型格式JSON，包含运动分类ID。平台可以下发属性设置指令，设备收到后解析JSON，如果检测到异常行为报警指令，LED会快速闪烁5秒。整个流程实现了边缘推理+云端联动的完整IoT应用。"

---

## 六、系统架构图

```
┌─────────────────────────────────────────────────────────────────┐
│                        STM32G431RBT6                            │
│  ┌─────────────────────────────────────────────────────────┐   │
│  │                      主控程序                            │   │
│  │  ┌───────┐  ┌───────┐  ┌───────┐  ┌───────┐           │   │
│  │  │按键扫描│  │显示控制│  │AI推理 │  │云端通信│           │   │
│  │  │key.c  │  │wave.c │  │nanoai │  │esp8266│           │   │
│  │  └───────┘  └───────┘  └───────┘  └───────┘           │   │
│  │       │          │          │          │               │   │
│  │  ┌────┴──────────┴──────────┴──────────┴────┐         │   │
│  │  │              main.c 主循环               │         │   │
│  │  └──────────────────────────────────────────┘         │   │
│  └─────────────────────────────────────────────────────────┘   │
└───────┬──────────────┬──────────────┬──────────────┬───────────┘
        │              │              │              │
   软件I2C         并行接口        串口UART3       GPIO
   PA6/PA7         PC0-15         (ESP8266)       PB15
        │              │              │              │
        ▼              ▼              ▼              ▼
   ┌─────────┐   ┌─────────┐   ┌─────────┐   ┌─────────┐
   │ MPU6050 │   │   LCD   │   │ ESP8266 │   │   LED   │
   │ 6轴传感 │   │  显示屏  │   │ WiFi模块│   │  报警灯  │
   └─────────┘   └─────────┘   └─────────┘   └─────────┘
                                    │
                               WiFi/MQTT
                                    │
                                    ▼
                            ┌─────────────┐
                            │   OneNET    │
                            │   云平台    │
                            └─────────────┘
```

---

## 七、演示流程建议（5-7分钟）

### 第一步：开机演示（1分钟）
1. 上电，观察LCD初始化过程
2. 依次显示：MPU6050 OK → NanoAI Ready → WiFi Connecting → OneNET Connected
3. 说明各模块初始化状态

### 第二步：波形显示演示（1分钟）
1. 按B4切换到波形模式
2. 晃动设备，展示六轴数值和波形变化
3. 按B3长按切换到单轴全屏模式
4. 按B3短按切换不同轴（Ax→Ay→Az→Gx→Gy→Gz）

### 第三步：Flash存储演示（30秒）
1. 按B1存储数据，观察"Flash Count"增加
2. 通过串口发送查询命令，展示存储内容
3. 按B2清除数据（可选）

### 第四步：AI识别演示（2分钟）
1. 按B4切换到AI模式
2. 依次做4种动作：
   - 挥手（wave）
   - 静止（static）
   - 旋转手腕（rotate）
   - 拍手（clap）
3. 观察LCD显示的"Action: xxx"变化
4. 观察串口输出的概率分布

### 第五步：云端联动演示（1分钟）
1. 打开OneNET平台数据流页面
2. 做动作，观察云端收到的数据更新
3. 在云平台下发报警指令，观察LED闪烁
4. 5秒后LED自动熄灭

---

## 八、可能的问答准备

### Q1: 为什么选择软件I2C而不是硬件I2C？
> "软件I2C的优点是灵活，可以使用任意GPIO，便于调试。硬件I2C效率更高，但需要固定引脚，且调试较复杂。对于MPU6050这种低速传感器，软件I2C完全够用。如果需要更高采样率，可以改用硬件I2C+DMA。"

### Q2: NanoEdge AI和传统机器学习有什么区别？
> "NanoEdge AI是自动机器学习（AutoML）工具，它自动搜索最优模型架构和超参数，不需要手动调参。生成的模型针对MCU优化，占用Flash约几十KB，RAM约几KB，推理时间毫秒级。传统方法需要手动选择算法、调参、量化，门槛较高。"

### Q3: 如何提高识别准确率？
> "1）采集更多更真实的训练数据；2）对数据进行预处理如滤波、归一化；3）保持训练和推理的采样率一致；4）使用更多采样点（如128点而非64点）；5）减少类别数量，避免相似动作混淆。"

### Q4: ESP8266通信失败怎么处理？
> "代码中有超时检测机制。实际应用中可以加入重试逻辑：连接失败后等待几秒重试，多次失败后报错。也可以加入断线重连机制，定期检测连接状态。"

### Q5: Flash存储满了怎么办？
> "当存储数量达到上限（64条）时，会先擦除整页再从头写入。实际产品中可以改为循环覆盖最旧数据，或提示用户手动清除。"

### Q6: 为什么报警只闪5秒？
> "这是一个设计选择，避免长时间报警影响用户体验。实际应用中可以根据需求调整，比如持续报警直到用户手动确认，或者根据云端指令取消报警。"

---

## 九、总结陈词

> "本项目完整实现了题目要求的四个任务，构建了一个从传感器数据采集、边缘AI推理到云端物联网的完整AIoT系统。
>
> 技术亮点包括：
> 1. **软件I2C**实现MPU6050通信，支持灵活的GPIO配置
> 2. **滚动波形显示**算法，支持六轴同时显示和单轴全屏
> 3. **NanoEdge AI**模型部署，实现毫秒级边缘推理
> 4. **ESP8266+OneNET**物联网平台，实现云端数据上报和远程控制
>
> 通过这个项目，我深入理解了I2C协议、Flash存储管理、边缘AI部署以及MQTT物联网协议等关键技术。感谢老师和同学们的指导，我的汇报完毕，请各位老师批评指正。"
