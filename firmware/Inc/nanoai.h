#ifndef __NANOAI_H
#define __NANOAI_H

#include "main.h"
#include "mpu6050_soft.h"
#include "NanoEdgeAI.h"

/* NanoEdge AI 配置 */
#define NEAI_BUFFER_SIZE (AXIS_NUMBER * DATA_INPUT_USER)  // 6 * 128 = 768

/* 类别名称映射 */
extern const char *id2class[CLASS_NUMBER + 1];

/* 函数声明 */

/**
 * @brief  初始化 NanoEdge AI
 * @retval 0: 成功, 其他: 失败
 */
uint8_t NanoAI_Init(void);

/**
 * @brief  添加一个 MPU6050 数据样本到缓冲区
 * @param  data: MPU6050 数据指针
 * @retval 0: 数据已添加但未满, 1: 缓冲区已满并执行了推理
 */
uint8_t NanoAI_AddSample(MPU6050_t *data);

/**
 * @brief  执行分类推理
 * @param  id_class: 输出的类别ID指针
 * @param  probabilities: 输出的所有类别概率数组指针 (可选,传NULL则不返回)
 * @retval 0: 成功, 其他: 失败
 */
uint8_t NanoAI_Classify(uint16_t *id_class, float *probabilities);

/**
 * @brief  通过串口输出分类结果
 * @param  id_class: 类别ID
 * @param  probabilities: 所有类别概率数组指针
 * @retval None
 */
void NanoAI_PrintResult(uint16_t id_class, float *probabilities);

/**
 * @brief  获取当前缓冲区中的样本数量
 * @retval 当前样本数量
 */
uint16_t NanoAI_GetSampleCount(void);

/**
 * @brief  重置数据缓冲区
 * @retval None
 */
void NanoAI_ResetBuffer(void);

/**
 * @brief  获取最近一次识别的类别ID
 * @retval 类别ID (0=unknown, 1-5=具体类别)
 */
uint16_t NanoAI_GetLastClassID(void);

/**
 * @brief  获取最近一次识别的类别名称
 * @retval 类别名称字符串指针
 */
const char* NanoAI_GetLastClassName(void);

#endif /* __NANOAI_H */
