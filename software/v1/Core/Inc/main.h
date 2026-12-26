/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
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

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f1xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */
/* Application diagnostics are declared in v1_app.h. */
/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/

/* USER CODE BEGIN Private defines */
/************************* ������ģ����غ� *************************/
#define TRIG_EN_PORT    GPIOB
#define TRIG_EN_PIN     GPIO_PIN_8
#define TRIG_EN_HIGH    HAL_GPIO_WritePin(TRIG_EN_PORT, TRIG_EN_PIN, GPIO_PIN_SET)// ���������øߣ����ʹ����źţ�
#define TRIG_EN_LOW     HAL_GPIO_WritePin(TRIG_EN_PORT, TRIG_EN_PIN, GPIO_PIN_RESET) // ���������õͣ����������źţ�


#define ECHO_PORT       GPIOA
#define ECHO_PIN        GPIO_PIN_0
#define ECHO_EXTI_IRQn  EXTI0_IRQn

/************************* DS18B20�¶ȴ�������غ� *************************/
#define DS18B20_PORT    GPIOB
#define DS18B20_PIN     GPIO_PIN_9
#define DS18B20_HIGH    HAL_GPIO_WritePin(DS18B20_PORT, DS18B20_PIN, GPIO_PIN_SET)
#define DS18B20_LOW     HAL_GPIO_WritePin(DS18B20_PORT, DS18B20_PIN, GPIO_PIN_RESET)
#define DS18B20_READ    HAL_GPIO_ReadPin(DS18B20_PORT, DS18B20_PIN)

/************************* ����ģ����غ� *************************/
#define KEY1_PORT       GPIOA
#define KEY1_PIN        GPIO_PIN_9  
#define KEY2_PORT       GPIOB
#define KEY2_PIN        GPIO_PIN_13 
#define KEY3_PORT       GPIOB
#define KEY3_PIN        GPIO_PIN_14 

/************************* OLED��Ļ��غ� *************************/
#define OLED_I2C        &hi2c1
/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
