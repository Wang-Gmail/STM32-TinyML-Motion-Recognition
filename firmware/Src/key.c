/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : key.c
  * @brief          : 按键模块实现文件
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "key.h"
#include "stm32g4xx_hal.h"

/* Private variables ---------------------------------------------------------*/
#define LONG_PRESS_TIME 1000  // 长按时间阈值（ms）

/* Private function prototypes -----------------------------------------------*/

/* Exported functions --------------------------------------------------------*/

/**
  * @brief  按键扫描函数（支持长按检测）
  * @retval Key_TypeDef 返回按下的按键类型，无按键按下时返回KEY_NONE
  */
Key_TypeDef key_scan(void)
{
    static bool key1_up = true;
    static bool key2_up = true;
    static bool key3_up = true;
    static bool key4_up = true;
    static uint32_t key3_press_time = 0;  // KEY_3 按下时间记录
    static bool key3_long_detected = false;  // KEY_3 长按已检测标志
    Key_TypeDef key_press = KEY_NONE;
    
    // 检测B1按键
    if(B1 == KEY_DOWN)
    {
        if(key1_up == true)
        {
            HAL_Delay(10);  // 消抖
            if(B1 == KEY_DOWN)
            {
                key1_up = false;
                key_press = KEY_1;
            }
        }
    }
    else
    {
        key1_up = true;
    }
    
    // 检测B2按键
    if(B2 == KEY_DOWN)
    {
        if(key2_up == true)
        {
            HAL_Delay(10);  // 消抖
            if(B2 == KEY_DOWN)
            {
                key2_up = false;
                key_press = KEY_2;
            }
        }
    }
    else
    {
        key2_up = true;
    }
    
    // 检测B3按键（支持长按）
    if(B3 == KEY_DOWN)
    {
        if(key3_up == true)
        {
            HAL_Delay(10);  // 消抖
            if(B3 == KEY_DOWN)
            {
                key3_up = false;
                key3_press_time = HAL_GetTick();  // 记录按下时间
                key3_long_detected = false;
            }
        }
        else
        {
            // 按键持续按下，检测是否达到长按时间
            if(!key3_long_detected && (HAL_GetTick() - key3_press_time >= LONG_PRESS_TIME))
            {
                key3_long_detected = true;
                key_press = KEY_3_LONG;  // 长按
            }
        }
    }
    else
    {
        // 按键释放
        if(key3_up == false)
        {
            // 如果没有触发长按，则为短按
            if(!key3_long_detected)
            {
                key_press = KEY_3;  // 短按
            }
        }
        key3_up = true;
        key3_long_detected = false;
    }
    
    // 检测B4按键
    if(B4 == KEY_DOWN)
    {
        if(key4_up == true)
        {
            HAL_Delay(10);  // 消抖
            if(B4 == KEY_DOWN)
            {
                key4_up = false;
                key_press = KEY_4;
            }
        }
    }
    else
    {
        key4_up = true;
    }
    
    return key_press;
}
