/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "dma.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "mpu6050_soft.h"
#include "lcd.h"
#include "i2c.h"
#include "wave.h"
#include "stdio.h"
#include "string.h"
#include "stdbool.h"
#include "myflash_store.h"
#include "key.h"
#include "nanoai.h"
#include "esp8266.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#define DATA_BATCH_SIZE 128  // 批量数据大小

// 显示模式枚举
typedef enum {
  DISPLAY_MODE_ALL_CHANNELS = 0,   // 六通道显示模式
  DISPLAY_MODE_SINGLE_CHANNEL,     // 单通道全屏显示模式
  DISPLAY_MODE_AI_INFERENCE        // AI 推理模式
} DisplayMode_t;

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

MPU6050_t mpu6050_data;
MPU6050_t mpu_data_buffer[DATA_BATCH_SIZE];  // 数据缓冲区
uint16_t buffer_index = 0;  // 缓冲区索引
char lcd_buffer[30];

// 显示模式状态变量
DisplayMode_t current_display_mode = DISPLAY_MODE_AI_INFERENCE;  // 默认为 AI 推理模式
DisplayMode_t wave_display_mode = DISPLAY_MODE_ALL_CHANNELS;  // 波形显示子模式（六轴/单轴）

// LED报警控制变量
static uint32_t led_tick = 0;
static uint8_t led_state = 0;
static uint32_t alarm_start_tick = 0;  // 报警开始时间
static uint8_t alarm_active = 0;       // 报警是否正在进行
static uint8_t last_alarm_state = 0;   // 上一次报警状态（用于边沿检测）

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* 函数原型声明 */
void Send_MPU6050_Data(MPU6050_t *data);

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */



/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */
	
  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_USART1_UART_Init();
  MX_USART3_UART_Init();
  /* USER CODE BEGIN 2 */

  /* 初始化LCD */
  LCD_Init();
  LCD_Clear(White);
  LCD_SetTextColor(Black);
//  LCD_DisplayStringLine(Line0, (uint8_t*)"MPU6050 Data Display");

  /* 初始化MPU6050 */
  if (MPU6050_Init_Soft() != 0)
  {
      LCD_SetTextColor(Red);
      LCD_DisplayStringLine(Line2, (uint8_t*)"MPU6050 Init Failed!");
      while (1);
  }

  /* 初始化波形显示 */
  Wave_InitAll();
  
  /* 初始化Flash存储 */
  Flash_Init();

  /* 显示Flash存储状态 */
  sprintf(lcd_buffer, "Flash Count: %lu", Flash_GetCount());
  LCD_DisplayStringLine(Line0, (uint8_t*)lcd_buffer);

  /* 初始化 NanoEdge AI */
  if (NanoAI_Init() != 0)
  {
      LCD_SetTextColor(Red);
      LCD_DisplayStringLine(Line4, (uint8_t*)"NanoAI Init Failed!");
      // 继续运行,但不会进行推理
  }
  else
  {
      LCD_SetTextColor(Black);
      LCD_DisplayStringLine(Line4, (uint8_t*)"NanoAI Ready");
  }

  /* 启用USART1和USART3接收中断 */
  __HAL_UART_ENABLE_IT(&huart1, UART_IT_RXNE);
  __HAL_UART_ENABLE_IT(&huart3, UART_IT_RXNE);

  /* 初始化ESP8266并连接移动云OneNET */
  LCD_SetTextColor(Black);
  LCD_DisplayStringLine(Line6, (uint8_t*)"ESP8266 Init...");

  if (!WIFI_SSID[0] || !DEVICE_TOKEN[0]) {
      LCD_DisplayStringLine(Line6, (uint8_t*)"Offline mode      ");
  } else if (ESP8266_Init() == 0)
  {
      LCD_DisplayStringLine(Line6, (uint8_t*)"WiFi Connecting...");

      if (ESP8266_ConnectWiFi() == 0)
      {
          LCD_DisplayStringLine(Line6, (uint8_t*)"OneNET Connecting.");

          if (ESP8266_ConnectOneNET() == 0)
          {
              LCD_SetTextColor(Black);
              LCD_DisplayStringLine(Line6, (uint8_t*)"OneNET Connected  ");
          }
          else
          {
              LCD_SetTextColor(Red);
              LCD_DisplayStringLine(Line6, (uint8_t*)"OneNET Fail       ");
          }
      }
      else
      {
          LCD_SetTextColor(Red);
          LCD_DisplayStringLine(Line6, (uint8_t*)"WiFi Fail         ");
      }
  }
  else
  {
      LCD_SetTextColor(Red);
      LCD_DisplayStringLine(Line6, (uint8_t*)"ESP8266 Init Fail ");
  }

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

    /* 读取MPU6050数据到缓冲区 */
		MPU6050_Start_DMA();
//    MPU6050_ReadBytes(ACCEL_XOUT_H_REG, mpu6050_data_raw, 14);
    /* 解析MPU6050数据 */
    MPU6050_ParseData(&mpu6050_data);

    /* 根据显示模式处理数据 */
    if(current_display_mode == DISPLAY_MODE_AI_INFERENCE)
    {
      /* AI 推理模式 */
      uint8_t inference_done = NanoAI_AddSample(&mpu6050_data);

      /* 显示当前动作类型 */
      const char* action_name = NanoAI_GetLastClassName();
      sprintf(lcd_buffer, "Action: %s      ", action_name);
      LCD_DisplayStringLine(Line2, (uint8_t*)lcd_buffer);

      /* 显示当前样本计数 */
      if (inference_done) {
          sprintf(lcd_buffer, "Samples: 0/%d  ", DATA_INPUT_USER);
          LCD_DisplayStringLine(Line1, (uint8_t*)lcd_buffer);

          /* 推理完成，上传数据到移动云OneNET */
          uint16_t class_id = NanoAI_GetLastClassID();

          /* 判断是否为异常行为 (rotate=3, clap=4) */
          uint8_t is_abnormal = 0;
          if (class_id == 3 || class_id == 4) {  // rotate 或 clap
              is_abnormal = 1;
          }

          /* 上传运动分类结果到OneNET */
          uint8_t send_status = ESP8266_PublishData(class_id, is_abnormal);

          /* 显示上传状态 */
          LCD_DisplayStringLine(Line7, (uint8_t*)(send_status == 0 ? "AT command OK    " : "Offline / error  "));
//          HAL_Delay(500);
          LCD_DisplayStringLine(Line7, (uint8_t*)"                 ");
      } else {
          uint16_t current_samples = NanoAI_GetSampleCount();
          sprintf(lcd_buffer, "Samples: %d/%d  ", current_samples, DATA_INPUT_USER);
          LCD_DisplayStringLine(Line1, (uint8_t*)lcd_buffer);
      }

//      /* 延迟控制采样速率 */
//      HAL_Delay(20);
    }
    else
    {
      /* 波形显示模式 */
      if(wave_display_mode == DISPLAY_MODE_ALL_CHANNELS)
      {
        /* 六通道显示模式 */
        sprintf(lcd_buffer, "Ax:%+01.2f", mpu6050_data.Ax);
        LCD_DisplayStringLine(Line1, (uint8_t*)lcd_buffer);

        sprintf(lcd_buffer, "Ay:%+01.2f", mpu6050_data.Ay);
        LCD_DisplayStringLine(Line4, (uint8_t*)lcd_buffer);

        sprintf(lcd_buffer, "Az:%+01.2f", mpu6050_data.Az);
        LCD_DisplayStringLine(Line7, (uint8_t*)lcd_buffer);

        sprintf(lcd_buffer, "Gx:%+07.2f", mpu6050_data.Gx);
        LCD_DisplayStringAt(Line1, 175, (uint8_t*)lcd_buffer);

        sprintf(lcd_buffer, "Gy:%+07.2f", mpu6050_data.Gy);
        LCD_DisplayStringAt(Line4, 175, (uint8_t*)lcd_buffer);

        sprintf(lcd_buffer, "Gz:%+07.2f", mpu6050_data.Gz);
        LCD_DisplayStringAt(Line7, 175, (uint8_t*)lcd_buffer);

        Wave_UpdateAll(&mpu6050_data);
      }
      else
      {
        /* 单通道全屏显示模式 */
        uint8_t current_channel = Wave_GetChannel();

        switch(current_channel)
        {
          case WAVE_AX:
            sprintf(lcd_buffer, "Ax:%+01.2f g", mpu6050_data.Ax);
            break;
          case WAVE_AY:
            sprintf(lcd_buffer, "Ay:%+01.2f g", mpu6050_data.Ay);
            break;
          case WAVE_AZ:
            sprintf(lcd_buffer, "Az:%+01.2f g", mpu6050_data.Az);
            break;
          case WAVE_GX:
            sprintf(lcd_buffer, "Gx:%+07.2f deg/s", mpu6050_data.Gx);
            break;
          case WAVE_GY:
            sprintf(lcd_buffer, "Gy:%+07.2f deg/s", mpu6050_data.Gy);
            break;
          case WAVE_GZ:
            sprintf(lcd_buffer, "Gz:%+07.2f deg/s", mpu6050_data.Gz);
            break;
        }

        LCD_DisplayStringLine(Line1, (uint8_t*)lcd_buffer);
        Wave_Update(&mpu6050_data);
      }

      HAL_Delay(100);
    }

    /* 按键扫描和处理 */
    Key_TypeDef key = key_scan();
    if(key == KEY_1)
    {  // B1按键用于存储数据
      // 存储当前MPU6050数据到Flash
      uint8_t result = Flash_SaveData(&mpu6050_data);
      
      // 显示存储结果
      if(result == 0)
      {  // 存储成功
        LCD_SetTextColor(Black);
        sprintf(lcd_buffer, "Flash Count: %lu", Flash_GetCount());
        LCD_DisplayStringLine(Line0, (uint8_t*)lcd_buffer);
        LCD_SetTextColor(Black);
      }
      else
      {  // 存储失败
        LCD_SetTextColor(Red);
        sprintf(lcd_buffer, "Save Error: %d", result);
        LCD_DisplayStringLine(Line0, (uint8_t*)lcd_buffer);
        LCD_SetTextColor(Black);
      }
    }
    else if(key == KEY_2)
    {  // B2按键用于清除所有Flash数据
      // 清除所有Flash数据
      Flash_EraseAll();

      // 显示清除结果
      LCD_SetTextColor(Red);
      sprintf(lcd_buffer, "Flash Clear");
      LCD_DisplayStringLine(Line0, (uint8_t*)lcd_buffer);

      // 更新显示Flash存储计数
      LCD_SetTextColor(Black);
      sprintf(lcd_buffer, "Flash Count: %lu ", Flash_GetCount());
      LCD_DisplayStringLine(Line0, (uint8_t*)lcd_buffer);
      LCD_SetTextColor(Black);
    }
    else if(key == KEY_3_LONG)
    {
      // B3长按：在六轴和单轴波形模式之间切换（仅在波形显示模式下有效）
      if(current_display_mode != DISPLAY_MODE_AI_INFERENCE)
      {
        if(wave_display_mode == DISPLAY_MODE_ALL_CHANNELS)
        {
          // 切换到单轴全屏模式
          wave_display_mode = DISPLAY_MODE_SINGLE_CHANNEL;
          Wave_SetChannel(WAVE_AX);
        }
        else
        {
          // 切换到六轴模式
          wave_display_mode = DISPLAY_MODE_ALL_CHANNELS;
          Wave_InitAll();
        }

        // 清屏并重新显示
        LCD_Clear(White);
        LCD_SetTextColor(Black);
        sprintf(lcd_buffer, "Flash Count: %lu", Flash_GetCount());
        LCD_DisplayStringLine(Line0, (uint8_t*)lcd_buffer);
      }
    }
    else if(key == KEY_3)
    {
      // B3短按：在单轴全屏模式下切换显示的轴
      if(current_display_mode != DISPLAY_MODE_AI_INFERENCE &&
         wave_display_mode == DISPLAY_MODE_SINGLE_CHANNEL)
      {
        uint8_t current_channel = Wave_GetChannel();
        current_channel++;

        if(current_channel > WAVE_GZ)
        {
          current_channel = WAVE_AX;
        }

        Wave_SetChannel(current_channel);
        LCD_Clear(White);
        LCD_SetTextColor(Black);
      }
    }
    else if(key == KEY_4)
    {
      // B4按键：在AI推理模式和波形显示模式之间切换
      if(current_display_mode == DISPLAY_MODE_AI_INFERENCE)
      {
        // 切换到波形显示模式
        current_display_mode = wave_display_mode;

        LCD_Clear(White);
        LCD_SetTextColor(Black);
        sprintf(lcd_buffer, "Flash Count: %lu", Flash_GetCount());
        LCD_DisplayStringLine(Line0, (uint8_t*)lcd_buffer);

        if(wave_display_mode == DISPLAY_MODE_ALL_CHANNELS)
        {
          Wave_InitAll();
        }
        else
        {
          Wave_Init();
        }
      }
      else
      {
        // 切换到AI推理模式
        current_display_mode = DISPLAY_MODE_AI_INFERENCE;

        LCD_Clear(White);
        LCD_SetTextColor(Black);
        sprintf(lcd_buffer, "=== AI Mode ===");
        LCD_DisplayStringLine(Line0, (uint8_t*)lcd_buffer);

        NanoAI_ResetBuffer();
      }
    }

    /* 处理ESP8266接收到的MQTT消息 */
    ESP8266_Process();

    /* LED报警控制 - 闪烁5秒后自动关闭 */
    uint8_t current_alarm_state = ESP8266_IsAlarm();
    uint32_t current_tick = HAL_GetTick();

    /* 检测报警上升沿（从0->1） */
    if (current_alarm_state && !last_alarm_state)
    {
      /* 新的报警触发 */
      alarm_active = 1;
      alarm_start_tick = current_tick;
      led_state = 0;
    }
    last_alarm_state = current_alarm_state;

    /* 如果报警正在进行 */
    if (alarm_active)
    {
      /* 检查是否已经超过5秒 */
      if (current_tick - alarm_start_tick >= 5000)
      {
        /* 5秒到，关闭报警 */
        alarm_active = 0;
        ESP8266_SetAlarm(0);  // 清除报警标志
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_15, GPIO_PIN_RESET);
        led_state = 0;
      }
      else
      {
        /* 5秒内：LED快速闪烁 (200ms周期) */
        if (current_tick - led_tick >= 100)
        {
          led_tick = current_tick;
          led_state = !led_state;
          HAL_GPIO_WritePin(GPIOB, GPIO_PIN_15, led_state ? GPIO_PIN_SET : GPIO_PIN_RESET);
        }
      }
    }
    else
    {
      /* 无报警：LED熄灭 */
      HAL_GPIO_WritePin(GPIOB, GPIO_PIN_15, GPIO_PIN_RESET);
      led_state = 0;
    }

  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV3;
  RCC_OscInitStruct.PLL.PLLN = 20;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/**
  * @brief  通过USART1发送MPU6050六轴数据
  * @param  *data: MPU6050数据结构体指针
  * @retval None
  */
void Send_MPU6050_Data(MPU6050_t *data)
{
  char tx_buffer[100];
  
  // 格式化六轴数据为CSV格式：Ax,Ay,Az,Gx,Gy,Gz
  sprintf(tx_buffer, "%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,", 
          data->Ax, data->Ay, data->Az, 
          data->Gx, data->Gy, data->Gz);
  
  // 通过串口1发送数据
  HAL_UART_Transmit(&huart1, (uint8_t*)tx_buffer, strlen(tx_buffer), HAL_MAX_DELAY);
}



/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
