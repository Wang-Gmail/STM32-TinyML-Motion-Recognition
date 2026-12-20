# STM32G431RBT6 人体运动分类识别系统

[English](README_EN.md) · [Keil 工程](firmware/MDK-ARM/STM32G431RBT6_Project.uvprojx) · [实验记录](docs/report.md) · [演示视频](media/inference.mp4)

手持或佩戴开发板时，MPU6050 采集三轴加速度和三轴角速度。STM32 在本地累积 128 次采样，运行 NanoEdge AI 四分类模型，在 LCD 上显示动作。断网时仍可采集、显示和分类。ESP8266 用于可选的 OneNET 上报与报警控制。

<p align="center"><img src="media/demo.gif" width="460" alt="开发板随手部运动，LCD 显示当前类别和采样计数"></p>

原项目实拍节选，已去音轨。[波形和按键](media/display.mp4) · [动作识别](media/inference.mp4)。画面拍摄于本次归档之前。

~~~mermaid
flowchart LR
  A[MPU6050] -->|软件 I²C| B[六轴采样]
  B --> C[LCD 波形]
  B --> D[Flash 快照]
  B --> E[128 × 6 输入窗口]
  E --> F[NanoEdge AI]
  F --> G[LCD 动作类别]
  F -->|action| H[ESP8266]
  H -->|MQTT| I[OneNET]
  I -->|fasong| H
  H --> J[PB15 报警指示]
~~~

## 从哪里开始

1. 用 Keil µVision 打开 [STM32G431RBT6_Project.uvprojx](firmware/MDK-ARM/STM32G431RBT6_Project.uvprojx)。工程使用 ARM Compiler 5.06 update 7、Keil.STM32G4xx_DFP 2.1.0 和 STM32Cube FW_G4 1.6.1。保留目录结构，链接器在 MDK-ARM 下查找 libneai.a。
2. 先以默认离线配置构建。仓库含 [CubeMX 配置](firmware/STM32G431RBT6_Project.ioc)、HAL/CMSIS、[模型头文件和知识数据](firmware/Nano) 及静态库。重新生成 CubeMX 工程前请备份自定义代码、链接参数及 Flash 预留区。
3. 在仓库根目录执行 `python tools/verify.py`。只需 Python 标准库，检查工程文件引用、模型维度、CSV 校验值与窗口格式。
4. 如需联网，先读[硬件与联网说明](docs/hardware.md)。历史讲稿中的参数不用于配置。

## 数据与标签

[采集清单](data/manifest.csv)记录每份数据的 SHA-256 和窗口数。扩展名为 CSV，实际以空白分隔。每行按时间交错存放 128 组 Ax、Ay、Az、Gx、Gy、Gz。

| 模型编号 | 标签 | 动作 | csv1 | csv2 | 合计 |
|---|---|---|---:|---:|---:|
| 1 | wave | 挥手 | 255 | 63 | 318 |
| 2 | static | 静止 | 1,015 | 252 | 1,267 |
| 3 | rotate | 旋转 | 259 | 66 | 325 |
| 4 | clap | 拍手 | 252 | 0 | 252 |
| — | 未标注 | Studio 额外导出 | — | — | 131 |

20 份标注文件共 2,162 个窗口。另有 131 个窗口放在 [unlabelled](data/unlabelled)，未参与类别计数。csv1 和 csv2 沿用采集目录名称，不能据此断定训练集和测试集划分。静止样本约占标注窗口的 59%，评估时建议按采集会话分组，并分别报告各类别召回率。未复测准确率。

## 代码与过程资料

| 内容 | 入口 |
|---|---|
| 采样、模式切换及报警 | [主循环](firmware/Core/Src/main.c) · [MPU6050](firmware/Src/mpu6050_soft.c) · [Flash](firmware/Src/myflash_store.c) |
| 分类与联网 | [分类缓冲及标签](firmware/Src/nanoai.c) · [ESP8266](firmware/Src/esp8266.c) |
| 课程文档 | [报告文字版](docs/report.md) · [实现步骤](docs/implementation.md) · [答辩讲稿](docs/defense.md) |
| 方案演变 | [更换模型笔记](docs/model-notes.md) · [早期阿里云方案](docs/wifi-notes.md) · [13 个阶段](history/stages.csv) |
| 验证与来源 | [验证记录、范围与差异](docs/archive.md) |

**核对历史材料时请注意**，最终编号 4 是拍手。早期模型记录中出现过 jump。采样函数名虽为 MPU6050_Start_DMA，当前实现直接调用软件 I²C 读取 14 字节。USART1 发送另有 DMA 配置。云端上报只包含 action，报警由下行属性控制。
