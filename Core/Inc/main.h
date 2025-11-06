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
#include "stm32f2xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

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
#define IR_NEAR_Pin GPIO_PIN_0
#define IR_NEAR_GPIO_Port GPIOA
#define IR_FAR_Pin GPIO_PIN_1
#define IR_FAR_GPIO_Port GPIOA
#define RS485_DE_RE_3_Pin GPIO_PIN_15
#define RS485_DE_RE_3_GPIO_Port GPIOE
#define ver_limit_Pin GPIO_PIN_13
#define ver_limit_GPIO_Port GPIOB
#define ver_limit_EXTI_IRQn EXTI15_10_IRQn
#define ULN1_A_Pin GPIO_PIN_8
#define ULN1_A_GPIO_Port GPIOD
#define ULN1_B_Pin GPIO_PIN_9
#define ULN1_B_GPIO_Port GPIOD
#define ULN1_C_Pin GPIO_PIN_10
#define ULN1_C_GPIO_Port GPIOD
#define ULN1_D_Pin GPIO_PIN_11
#define ULN1_D_GPIO_Port GPIOD
#define ULN2_A_Pin GPIO_PIN_12
#define ULN2_A_GPIO_Port GPIOD
#define ULN2_B_Pin GPIO_PIN_13
#define ULN2_B_GPIO_Port GPIOD
#define ULN2_C_Pin GPIO_PIN_14
#define ULN2_C_GPIO_Port GPIOD
#define ULN2_D_Pin GPIO_PIN_15
#define ULN2_D_GPIO_Port GPIOD
#define RS485_DE_RE_2_Pin GPIO_PIN_7
#define RS485_DE_RE_2_GPIO_Port GPIOD
#define RS485_DE_RE_1_Pin GPIO_PIN_4
#define RS485_DE_RE_1_GPIO_Port GPIOB
#define Hor_Limit_Pin GPIO_PIN_1
#define Hor_Limit_GPIO_Port GPIOE
#define Hor_Limit_EXTI_IRQn EXTI1_IRQn

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
