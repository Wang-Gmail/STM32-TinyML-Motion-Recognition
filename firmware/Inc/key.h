/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : key.h
  * @brief          : 按键模块头文件
  ******************************************************************************
  */
/* USER CODE END Header */

#ifndef KEY_H
#define KEY_H

/* Includes ------------------------------------------------------------------*/
#include "gpio.h"
#include "stdbool.h"

/* Exported defines ----------------------------------------------------------*/
// 按键状态定义
#define KEY_DOWN GPIO_PIN_RESET

// 按键引脚定义
#define B1 HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_0)
#define B2 HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_1)
#define B3 HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_2)
#define B4 HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_0)

/* Exported typedef ----------------------------------------------------------*/
// 按键类型枚举
typedef enum {
    KEY_NONE = 0,
    KEY_1,         // B1 短按
    KEY_2,         // B2 短按
    KEY_3,         // B3 短按
    KEY_4,         // B4 短按
    KEY_3_LONG     // B3 长按
} Key_TypeDef;

/* Exported functions prototypes ---------------------------------------------*/
/**
  * @brief  按键扫描函数（支持长按检测）
  * @retval Key_TypeDef 返回按下的按键类型，无按键按下时返回KEY_NONE
  */
Key_TypeDef key_scan(void);

#endif /* KEY_H */
