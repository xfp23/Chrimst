/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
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
#include "Middleware.h"
#include "OSAL.h"
#include "Bsp.h"
/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */
#define SOFTERWARE_VERSION "V0.2"
#define HARDWARE_VERSION "V0.3"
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
#define ENCODER_A_Pin GPIO_PIN_2
#define ENCODER_A_GPIO_Port GPIOC
#define ENCODER_A_EXTI_IRQn EXTI2_IRQn
#define ENCODER_S_Pin GPIO_PIN_3
#define ENCODER_S_GPIO_Port GPIOC
#define SHOCK_Pin GPIO_PIN_0
#define SHOCK_GPIO_Port GPIOA
#define SHOCK_EXTI_IRQn EXTI0_IRQn
#define CHARGE_STANDBY_Pin GPIO_PIN_5
#define CHARGE_STANDBY_GPIO_Port GPIOC
#define CHARGE_STA_Pin GPIO_PIN_0
#define CHARGE_STA_GPIO_Port GPIOB
#define LIFE_LED_Pin GPIO_PIN_10
#define LIFE_LED_GPIO_Port GPIOC
#define OLED_DC_Pin GPIO_PIN_11
#define OLED_DC_GPIO_Port GPIOC
#define OLED_RES_Pin GPIO_PIN_12
#define OLED_RES_GPIO_Port GPIOC
#define OLED_CS_Pin GPIO_PIN_2
#define OLED_CS_GPIO_Port GPIOD
#define OLED_DO_Pin GPIO_PIN_3
#define OLED_DO_GPIO_Port GPIOB
#define OLED_D1_Pin GPIO_PIN_5
#define OLED_D1_GPIO_Port GPIOB
#define ENCODER_B_Pin GPIO_PIN_7
#define ENCODER_B_GPIO_Port GPIOB
#define ENCODER_B_EXTI_IRQn EXTI9_5_IRQn

/* USER CODE BEGIN Private defines */
extern void SystemClock_Config(void);
/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
