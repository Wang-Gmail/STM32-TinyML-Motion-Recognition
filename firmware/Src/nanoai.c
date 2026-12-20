#include "nanoai.h"
#include "knowledge.h"
#include "usart.h"
#include <stdio.h>
#include <string.h>

/* 私有变量 */
static float input_buffer[NEAI_BUFFER_SIZE];  // 输入数据缓冲区: 6轴 * 128样本 = 768
static float output_buffer[CLASS_NUMBER];     // 输出概率缓冲区: 4个类别
static uint16_t sample_count = 0;             // 当前收集的样本数量
static uint8_t is_initialized = 0;            // 初始化标志
static uint16_t last_class_id = 0;            // 最近一次识别的类别ID

/* 类别名称映射 */
const char *id2class[CLASS_NUMBER + 1] = {
    "unknown",
    "wave",     // 挥手
    "static",   // 静止
    "rotate",   // 旋转   
    "clap"      // 拍手
};

/**
 * @brief  初始化 NanoEdge AI
 * @retval 0: 成功, 其他: 失败
 */
uint8_t NanoAI_Init(void)
{
    enum neai_state state;

    // 调用 NanoEdge AI 初始化函数,加载知识库
    state = neai_classification_init(knowledge);

    if (state == NEAI_OK) {
        is_initialized = 1;
        sample_count = 0;

        // 通过串口输出初始化成功信息
        char msg[100];
        sprintf(msg, "\r\n=== NanoEdge AI Initialized ===\r\n");
        HAL_UART_Transmit(&huart1, (uint8_t*)msg, strlen(msg), HAL_MAX_DELAY);
        sprintf(msg, "Classes: %d, Samples needed: %d\r\n\r\n", CLASS_NUMBER, DATA_INPUT_USER);
        HAL_UART_Transmit(&huart1, (uint8_t*)msg, strlen(msg), HAL_MAX_DELAY);

        return 0;
    } else {
        // 初始化失败
        char msg[100];
        sprintf(msg, "\r\n!!! NanoEdge AI Init Failed: %d !!!\r\n\r\n", state);
        HAL_UART_Transmit(&huart1, (uint8_t*)msg, strlen(msg), HAL_MAX_DELAY);

        return 1;
    }
}

/**
 * @brief  添加一个 MPU6050 数据样本到缓冲区
 * @param  data: MPU6050 数据指针
 * @retval 0: 数据已添加但未满, 1: 缓冲区已满并执行了推理
 */
uint8_t NanoAI_AddSample(MPU6050_t *data)
{
    if (!is_initialized) {
        return 0;
    }

    // 检查缓冲区是否已满
    if (sample_count >= DATA_INPUT_USER) {
        return 0;  // 缓冲区已满,不再添加
    }

    // 按照 NanoEdge AI 要求的格式存储数据
    // 格式: [Ax1, Ay1, Az1, Gx1, Gy1, Gz1, Ax2, Ay2, Az2, Gx2, Gy2, Gz2, ...]
    uint16_t base_index = sample_count * AXIS_NUMBER;

    input_buffer[base_index + 0] = data->Ax;
    input_buffer[base_index + 1] = data->Ay;
    input_buffer[base_index + 2] = data->Az;
    input_buffer[base_index + 3] = data->Gx;
    input_buffer[base_index + 4] = data->Gy;
    input_buffer[base_index + 5] = data->Gz;

    sample_count++;

    // 检查是否收集满128个样本
    if (sample_count >= DATA_INPUT_USER) {
        // 缓冲区已满,执行推理
        uint16_t id_class = 0;

        if (NanoAI_Classify(&id_class, output_buffer) == 0) {
            // 推理成功,输出结果
            NanoAI_PrintResult(id_class, output_buffer);
        }

        // 重置缓冲区,准备下一次推理
        sample_count = 0;

        return 1;  // 返回1表示已执行推理
    }

    return 0;  // 返回0表示数据已添加但未满
}

/**
 * @brief  执行分类推理
 * @param  id_class: 输出的类别ID指针
 * @param  probabilities: 输出的所有类别概率数组指针 (可选,传NULL则不返回)
 * @retval 0: 成功, 其他: 失败
 */
uint8_t NanoAI_Classify(uint16_t *id_class, float *probabilities)
{
    enum neai_state state;

    if (!is_initialized) {
        return 1;
    }

    // 检查是否有足够的样本
    if (sample_count < DATA_INPUT_USER) {
        return 2;  // 样本不足
    }

    // 调用 NanoEdge AI 分类函数
    state = neai_classification(input_buffer, output_buffer, id_class);

    if (state != NEAI_OK) {
        // 分类失败
        char msg[100];
        sprintf(msg, "Classification failed: %d\r\n", state);
        HAL_UART_Transmit(&huart1, (uint8_t*)msg, strlen(msg), HAL_MAX_DELAY);
        return 3;
    }

    // 保存最近一次识别结果
    last_class_id = *id_class;

    // 如果需要返回概率
    if (probabilities != NULL) {
        for (uint8_t i = 0; i < CLASS_NUMBER; i++) {
            probabilities[i] = output_buffer[i];
        }
    }

    return 0;
}

/**
 * @brief  通过串口输出分类结果
 * @param  id_class: 类别ID
 * @param  probabilities: 所有类别概率数组指针
 * @retval None
 */
void NanoAI_PrintResult(uint16_t id_class, float *probabilities)
{
    char msg[200];

    // 输出分隔线
    sprintf(msg, "\r\n========== Classification Result ==========\r\n");
    HAL_UART_Transmit(&huart1, (uint8_t*)msg, strlen(msg), HAL_MAX_DELAY);

    // 输出识别的类别
    if (id_class <= CLASS_NUMBER) {
        sprintf(msg, "Detected: %s (ID: %d)\r\n", id2class[id_class], id_class);
        HAL_UART_Transmit(&huart1, (uint8_t*)msg, strlen(msg), HAL_MAX_DELAY);
    } else {
        sprintf(msg, "Detected: Unknown (ID: %d)\r\n", id_class);
        HAL_UART_Transmit(&huart1, (uint8_t*)msg, strlen(msg), HAL_MAX_DELAY);
    }

    // 输出所有类别的概率
    sprintf(msg, "\r\nProbabilities:\r\n");
    HAL_UART_Transmit(&huart1, (uint8_t*)msg, strlen(msg), HAL_MAX_DELAY);

    for (uint8_t i = 1; i <= CLASS_NUMBER; i++) {
        sprintf(msg, "  %s: %.2f%%\r\n", id2class[i], probabilities[i-1] * 100.0f);
        HAL_UART_Transmit(&huart1, (uint8_t*)msg, strlen(msg), HAL_MAX_DELAY);
    }

    sprintf(msg, "===========================================\r\n\r\n");
    HAL_UART_Transmit(&huart1, (uint8_t*)msg, strlen(msg), HAL_MAX_DELAY);
}

/**
 * @brief  获取当前缓冲区中的样本数量
 * @retval 当前样本数量
 */
uint16_t NanoAI_GetSampleCount(void)
{
    return sample_count;
}

/**
 * @brief  重置数据缓冲区
 * @retval None
 */
void NanoAI_ResetBuffer(void)
{
    sample_count = 0;
}

/**
 * @brief  获取最近一次识别的类别ID
 * @retval 类别ID (0=unknown, 1-5=具体类别)
 */
uint16_t NanoAI_GetLastClassID(void)
{
    return last_class_id;
}

/**
 * @brief  获取最近一次识别的类别名称
 * @retval 类别名称字符串指针
 */
const char* NanoAI_GetLastClassName(void)
{
    if (last_class_id <= CLASS_NUMBER) {
        return id2class[last_class_id];
    }
    return "unknown";
}
