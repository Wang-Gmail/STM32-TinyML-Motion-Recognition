> 早期阿里云方案草稿，仅供对照。最终工程使用 OneNET，不能按本文直接配置。

# wifi · 历史笔记

~~~~text
步骤1: 配置阿里云IoT参数

  打开 Inc/aliyun_iot.h 文件，修改以下参数为你的阿里云IoT设备信息：

  #define ALIYUN_PRODUCT_KEY      "your_product_key"      // 产品密钥
  #define ALIYUN_DEVICE_NAME      "your_device_name"      // 设备名称
  #define ALIYUN_DEVICE_SECRET    "your_device_secret"    // 设备密钥
  #define ALIYUN_REGION_ID        "cn-shanghai"           // 区域ID

  #define WIFI_SSID              "your_wifi_ssid"         // WiFi名称
  #define WIFI_PASSWORD          "your_wifi_password"     // WiFi密码

  步骤2: 在阿里云IoT平台创建设备

  1. 登录阿里云IoT平台 (https://iot.console.aliyun.com/)
  2. 创建产品（如果还没有）
  3. 在产品下创建设备
  4. 在设备的"物模型"中添加以下属性：
    - 属性名: motion
    - 数据类型: text (文本)
    - 读写类型: 只读
    - 描述: 运动类型（wave/static/rotate/jump/clap）
  5. 可选：添加另一个属性
    - 属性名: motion_id
    - 数据类型: int32
    - 读写类型: 只读
    - 描述: 运动类型ID（1-5）
  6. 复制设备的三元组信息（ProductKey、DeviceName、DeviceSecret）

  步骤3: 硬件连接

  连接ESP8266模块到STM32的USART3：

  | ESP8266引脚 | STM32G431引脚    | 说明            |
  |-------------|------------------|-----------------|
  | TX          | PB11 (USART3_RX) | ESP8266发送数据 |
  | RX          | PB10 (USART3_TX) | ESP8266接收数据 |
  | VCC         | 3.3V             | 电源            |
  | GND         | GND              | 地              |

  注意：ESP8266需要3.3V供电，电流需求较大（建议使用外部电源），如果供电不足可能无法正常工作。

  步骤4: ESP8266固件要求

  确保你的ESP8266模块烧录了支持AT指令的固件，并且支持以下AT指令：
  - 基础AT指令（AT, ATE0, AT+RST等）
  - WiFi指令（AT+CWMODE, AT+CWJAP等）
  - MQTT指令（AT+MQTTUSERCFG, AT+MQTTCONN, AT+MQTTPUB等）

  推荐使用最新版本的ESP8266 AT固件（v2.2或更高版本）。

  步骤5: 编译和烧录

  1. 在Keil MDK或STM32CubeIDE中打开项目
  2. 将以下文件添加到项目编译列表（如果还没有）：
    - Src/esp8266.c
    - Src/aliyun_iot.c
  3. 编译项目
  4. 烧录到STM32G431RBT6开发板

  步骤6: 测试功能

  1. 上电后，LCD屏幕会显示WiFi连接状态：
    - "WiFi Connecting..." - 正在连接WiFi
    - "ESP8266 Ready" - ESP8266初始化成功
    - "IoT Connected" - 成功连接到阿里云IoT平台
    - "IoT Connect Fail" - 连接失败（检查WiFi密码和阿里云配置）
  2. 进行运动动作（挥手、静止、旋转、跳跃、拍手）
  3. 当收集满128个样本后，系统会：
    - 显示识别结果到LCD
    - 通过USART1打印结果到串口调试助手
    - 自动上传数据到阿里云IoT平台
  4. 在阿里云IoT平台的设备详情页面，查看"物模型数据"，应该能看到上传的运动类型

  数据上传格式

  系统会以阿里云物模型JSON格式上传数据：

  {
    "id": "timestamp",
    "version": "1.0",
    "params": {
      "motion": "wave",
      "motion_id": 1
    },
    "method": "thing.event.property.post"
  }

  调试提示

  1. 通过USART1（PA9/PA10）连接串口调试助手，波特率115200，可以查看详细的运行日志
  2. 如果WiFi连接失败，检查WiFi SSID和密码是否正确
  3. 如果IoT连接失败，检查阿里云三元组信息是否正确
  4. 确保ESP8266模块供电充足（至少300mA）
  5. 可以使用AT指令测试工具先单独测试ESP8266模块是否正常工作
~~~~
