/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2024 STMicroelectronics.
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
#include "stm32wbxx_hal.h"

#include "app_conf.h"
#include "app_entry.h"
#include "app_common.h"
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */


/* USER CODE END EC */
typedef struct {
uint8_t Buf[32];
uint8_t Idx;
} MSGQUEUE_OBJ_t;
/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */
extern SPI_HandleTypeDef  hspi1;
extern CRYP_HandleTypeDef hcryp1;
/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);
void MX_LPUART1_UART_Init(void);
void MX_USART1_UART_Init(void);
/* USER CODE BEGIN EFP */
extern void iwdg_refresh(void);
//extern bool MX_AES128_Init(void);
/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define BAT_ADC_Pin GPIO_PIN_0
#define BAT_ADC_GPIO_Port GPIOA
#define BAT_ADC_EN_Pin GPIO_PIN_1
#define BAT_ADC_EN_GPIO_Port GPIOA

#define LPUART1_TX_PIN GPIO_PIN_2
#define LPUART1_TX_GPIO_Port GPIOA

#define LPUART1_RX_PIN GPIO_PIN_3
#define LPUART1_RX_GPIO_Port GPIOA

#define A121_ENABLE_Pin GPIO_PIN_9
#define A121_ENABLE_GPIO_Port GPIOA
#define A121_INTERRUPT_Pin GPIO_PIN_2
#define A121_INTERRUPT_GPIO_Port GPIOB
#define BAT_LOAD_EN_Pin GPIO_PIN_4
#define BAT_LOAD_EN_GPIO_Port GPIOE
#define A121_PS_ENABLE_Pin GPIO_PIN_3
#define A121_PS_ENABLE_GPIO_Port GPIOB
/* Key interrupt */
#define SLIDE_SW_ON_Pin GPIO_PIN_0
#define SLIDE_SW_ON_GPIO_Port GPIOB
#define EVENT_KEY_Pin GPIO_PIN_0
#define EVENT_KEY_GPIO_Port GPIOB
/* USER CODE BEGIN Private defines */
#define SPI1_MOSI_Pin            GPIO_PIN_7
#define SPI1_MOSI_GPIO_Port      GPIOA
#define SPI1_MISO_Pin            GPIO_PIN_6
#define SPI1_MISO_GPIO_Port      GPIOA
#define SPI1_SCK_Pin             GPIO_PIN_5
#define SPI1_SCK_GPIO_Port       GPIOA
#define SPI1_NSS_Pin 			GPIO_PIN_4
#define SPI1_NSS_GPIO_Port		 GPIOA
#define LED1_Pin GPIO_PIN_15 // BLUE
#define LED1_GPIO_Port GPIOA
#define LED2_Pin GPIO_PIN_4 // RED
#define LED2_GPIO_Port GPIOB

#define A121_SPI_HANDLE     hspi1
#define MODULE_RTC_HANDLE   hrtc
/* USER CODE END Private defines */
#define MCU_RF_RST_Pin  GPIO_PIN_1
#define MCU_RF_RST_PORT GPIOB
#define SWDIO_Pin GPIO_PIN_13
#define SWDIO_GPIO_Port GPIOA
#define SWD_CLK_Pin GPIO_PIN_14
#define SWD_CLK_GPIO_Port GPIOA

#define USART1_TX_PIN GPIO_PIN_6
#define USART1_TX_GPIO_Port GPIOB

#define USART1_RX_PIN GPIO_PIN_7
#define USART1_RX_GPIO_Port GPIOB

#define POWER_HOLD_PIN GPIO_PIN_8
#define POWER_HOLD_GPIO_Port GPIOB

#define A121_SPI_SS_GPIO_Port SPI1_NSS_GPIO_Port
#define A121_SPI_SS_Pin SPI1_NSS_Pin
#define SEN_EN1_GPIO_Port A121_ENABLE_GPIO_Port
#define SEN_EN1_Pin A121_ENABLE_Pin
#define SEN_INT1_GPIO_Port A121_INTERRUPT_GPIO_Port
#define SEN_INT1_Pin A121_INTERRUPT_Pin
#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
