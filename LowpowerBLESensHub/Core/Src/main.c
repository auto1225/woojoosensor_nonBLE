/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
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
/*===========================================================================

                          INCLUDE FILES FOR MODULE

===========================================================================*/
#include "user_common.h"
/*===========================================================================

                          T Y P E   D E F

===========================================================================*/
typedef struct
{
	/* data */
	char version_first[7];
	char version_last[7];
}version_info_type;
/*===========================================================================

                          M A C R O 

===========================================================================*/
#define BUF_SIZE 32
#define TEST_TIMER_TIMEOUT_MS 5000

/*===========================================================================

                         callback function

===========================================================================*/
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
  #if HW_PERI_VER
	switch(GPIO_Pin)
	{
		case SLIDE_SW_ON_Pin:
		{
      HAL_NVIC_DisableIRQ(EXTI0_IRQn);
      if(HAL_GPIO_ReadPin(SLIDE_SW_ON_GPIO_Port, SLIDE_SW_ON_Pin) == GPIO_PIN_RESET)
      {
        MainTask_common_isr_messageput(MAIN_SLIDE_SW_E);
      }
      HAL_NVIC_EnableIRQ(EXTI0_IRQn);
		}
			break;
		default:
			break;
	}
  #else
	switch(GPIO_Pin)
	{
		case EVENT_KEY_Pin:
		{
      HAL_NVIC_DisableIRQ(EXTI0_IRQn);
      if(HAL_GPIO_ReadPin(EVENT_KEY_GPIO_Port, EVENT_KEY_Pin) == GPIO_PIN_RESET)
      {
        MainTask_common_isr_messageput(MAIN_EVEVT_KEY_E);
      }
      HAL_NVIC_EnableIRQ(EXTI0_IRQn);
		}
			break;
		default:
			break;
	}  
  #endif
}
/*===========================================================================

                          Private Variable

===========================================================================*/
__attribute__((section(".version_info"))) version_info_type version_info =
{
	.version_first = CS_FIRMWARE_VERSION_FIRST,
	.version_last = CS_FIRMWARE_VERSION_LAST_PACKET
};

//ADC_HandleTypeDef hadc1;

CRYP_HandleTypeDef hcryp1;
I2C_HandleTypeDef hi2c1;
IPCC_HandleTypeDef hipcc;
IWDG_HandleTypeDef hiwdg;

//UART_HandleTypeDef hlpuart1;
//UART_HandleTypeDef huart1;
//DMA_HandleTypeDef hdma_lpuart1_tx;
//DMA_HandleTypeDef hdma_lpuart1_rx;
//DMA_HandleTypeDef hdma_usart1_tx;
//DMA_HandleTypeDef hdma_usart1_rx;

RNG_HandleTypeDef hrng;

RTC_HandleTypeDef hrtc;

SPI_HandleTypeDef hspi1;
DMA_HandleTypeDef hdma_spi1_tx;
DMA_HandleTypeDef hdma_spi1_rx;

/* Definitions for _MainTask */
osThreadId_t _MainTaskHandle;
const osThreadAttr_t _MainTask_attributes = {
  .name = "_MainTask",
  .priority = (osPriority_t) osPriorityNormal,
  .stack_size = MAINTASK_STACK_SIZE//1024 * 4
};
/* Definitions for _IoTask */
osThreadId_t _IoTaskHandle;
const osThreadAttr_t _IoTask_attributes = {
  .name = "_IoTask",
  .priority = (osPriority_t) osPriorityBelowNormal1,
  .stack_size = IOTASK_STACK_SIZE//1024 * 4
};
/* Definitions for _NetworkTask */
osThreadId_t _NetworkTaskHandle;
const osThreadAttr_t _NetworkTask_attributes = {
  .name = "_NetworkTask",
  .priority = (osPriority_t) osPriorityLow1,
  .stack_size = NETWORKTASK_STACK_SIZE//2048 * 4
};
/* Definitions for _SiTask */
osThreadId_t _SiTaskHandle;
const osThreadAttr_t _SiTask_attributes = {
  .name = "_SiTask",
  .priority = (osPriority_t) osPriorityLow1,
  .stack_size = SITASK_STACK_SIZE//2048 * 4
};
/* Definitions for _BLETask */
osThreadId_t _BLETaskHandle;
const osThreadAttr_t _BLETask_attributes = {
  .name = "_BLETask",
  .priority = (osPriority_t) osPriorityLow1,
  .stack_size = BLETASK_STACK_SIZE//512 * 4
};
/* Definitions for _SensorTask */
osThreadId_t _SensorTaskHandle;
const osThreadAttr_t _SensorTask_attributes = {
  .name = "_SensorTask",
  .priority = (osPriority_t) osPriorityLow2,
  .stack_size = SENSORTASK_STACK_SIZE//1024 * 4
};
/* Definitions for _AlarmTask */
osThreadId_t _AlarmTaskHandle;
const osThreadAttr_t _AlarmTask_attributes = {
  .name = "_AlarmTask",
  .priority = (osPriority_t) osPriorityLow1,
  .stack_size = ALARMTASK_STACK_SIZE//1024 * 4
};
/* Definitions for _WakeupTask */
osThreadId_t _WakeupTaskHandle;
const osThreadAttr_t _WakeupTask_attributes = {
  .name = "_WakeupTask",
  .priority = (osPriority_t) osPriorityLow,
  .stack_size = WAKEUPTASK_STACK_SIZE//512 * 4
};
/* Definitions for _WakeupTask */
osThreadId_t _NvTaskHandle;
const osThreadAttr_t _NvTask_attributes = {
  .name = "_NvTask",
  .priority = (osPriority_t) osPriorityLow2,
  .stack_size = NVTASK_STACK_SIZE//512 * 4
};

/* Definitions for Main_MsgQueue */
osMessageQueueId_t Main_MsgQueueHandle;
const osMessageQueueAttr_t Main_MsgQueue_attributes = {
  .name = "Main_MsgQueue"
};
/* Definitions for Io_MsgQueue */
osMessageQueueId_t Io_MsgQueueHandle;
const osMessageQueueAttr_t Io_MsgQueue_attributes = {
  .name = "Io_MsgQueue"
};
/* Definitions for Network_MsgQueue */
osMessageQueueId_t Network_MsgQueueHandle;
const osMessageQueueAttr_t Network_MsgQueue_attributes = {
  .name = "Network_MsgQueue"
};
/* Definitions for Si_MsgQueue */
osMessageQueueId_t Si_MsgQueueHandle;
const osMessageQueueAttr_t Si_MsgQueue_attributes = {
  .name = "Si_MsgQueue"
};
/* Definitions for BLE_MsgQueue */
osMessageQueueId_t BLE_MsgQueueHandle;
const osMessageQueueAttr_t BLE_MsgQueue_attributes = {
  .name = "BLE_MsgQueue"
};
/* Definitions for Sensor_MsgQueue */
osMessageQueueId_t Sensor_MsgQueueHandle;
const osMessageQueueAttr_t Sensor_MsgQueue_attributes = {
  .name = "Sensor_MsgQueue"
};
/* Definitions for Alarm_MsgQueue */
osMessageQueueId_t Alarm_MsgQueueHandle;
const osMessageQueueAttr_t Alarm_MsgQueue_attributes = {
  .name = "Alarm_MsgQueue"
};
/* Definitions for Wakeup_MsgQueue */
osMessageQueueId_t Wakeup_MsgQueueHandle;
const osMessageQueueAttr_t Wakeup_MsgQueue_attributes = {
  .name = "Wakeup_MsgQueue"
};
osMessageQueueId_t Nv_MsgQueueHandle;
const osMessageQueueAttr_t Nv_MsgQueue_attributes = {
  .name = "Nv_MsgQueue"
};
/* Definitions for WPAN_MsgQueue */
osMessageQueueId_t WPAN_MsgQueueHandle;
const osMessageQueueAttr_t WPAN_MsgQueue_attributes = {
  .name = "WPAN_MsgQueue"
};
/* Definitions for MainTaskTimer */
osTimerId_t MainTaskTimerHandle;
const osTimerAttr_t MainTaskTimer_attributes = {
  .name = "MainTaskTimer"
};
osTimerId_t main_etc_TimerHandle;
osTimerId_t main_slide_sw_TimerHandle;
/* Definitions for IoTaskTimer */
osTimerId_t IoTaskTimerHandle;
const osTimerAttr_t IoTaskTimer_attributes = {
  .name = "IoTaskTimer"
};
osTimerId_t io_idle_timer_Handle;
osTimerId_t io_led_timer_Handle;
osTimerId_t io_adc_timer_Handle;
/* Definitions for NetworkTimer */
osTimerId_t NetworkTimerHandle;
const osTimerAttr_t NetworkTimer_attributes = {
  .name = "NetworkTimer"
};
osTimerId_t network_idle_timer_Handle;
osTimerId_t network_resendcmd_Handle;
osTimerId_t network_rsp_timeout_Handle;
osTimerId_t network_timer_modem_fota_Handle;

/* Definitions for SiTaskTimer */
osTimerId_t SiTaskTimerHandle;
const osTimerAttr_t SiTaskTimer_attributes = {
  .name = "SiTaskTimer"
};
osTimerId_t si_rsp_timeout_Handle;
osTimerId_t si_recv_wait_timeout_Handle;

/* Definitions for BLETaskTimer */
osTimerId_t BLETaskTimerHandle;
const osTimerAttr_t BLETaskTimer_attributes = {
  .name = "BLETaskTimer"
};
/* Definitions for SensorTaskTimer */
osTimerId_t SensorTaskTimerHandle;
const osTimerAttr_t SensorTaskTimer_attributes = {
  .name = "SensorTaskTimer"
};
/* Definitions for AlarmTaskTimer */
osTimerId_t AlarmTaskTimerHandle;
const osTimerAttr_t AlarmTaskTimer_attributes = {
  .name = "AlarmTaskTimer"
};
osTimerId_t alarm_1sec_Handle;
osTimerId_t alarm_sensor_read_Handle;
osTimerId_t alarm_network_send_Handle;

/* Definitions for WakeupTaskTimer */
osTimerId_t WakeupTaskTimerHandle;
const osTimerAttr_t WakeupTaskTimer_attributes = {
  .name = "WakeupTaskTimer"
};
/* Sempaphore */
osSemaphoreId_t SemSensorId;
osSemaphoreId_t SemNvId;

/* mutex */
// 뮤텍스 핸들 선언
osMutexId_t myMutexId;

// 뮤텍스 속성 선언 (선택 사항)
const osMutexAttr_t myMutexAttr = {
    "MyMutex",                // 이름 (선택 사항)
    osMutexRecursive |        // 속성 플래그 (재귀적 뮤텍스 사용 가능)
    osMutexPrioInherit,       // 우선순위 상속 활성화
    NULL,                     // 메모리 할당 (NULL로 설정하면 RTOS 내부 힙 사용)
    0                         // 메모리 크기
};
/*===========================================================================

                          Private function

===========================================================================*/
void SystemClock_Config(void);
void PeriphCommonClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_IPCC_Init(void);
void MX_IWDG_Init(void);
static void MX_RTC_Init(void);
static void MX_SPI1_Init(void);
void MX_I2C1_Init(void);
static void MX_RNG_Init(void);
static void MX_RF_Init(void);
extern int acconeer_main_bring_up(int argc, char *argv[]);
extern int acconeer_main_detector_distance(int argc, char *argv[]);
extern int acconeer_main_detector_distance_lowpower(int argc, char *argv[]);
/*===========================================================================

                                Local Func.

===========================================================================*/
void PeriphUsbClock_Config(void)
{
  #if (CFG_USB_INTERFACE_ENABLE != 0)
	RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = { 0 };
	RCC_CRSInitTypeDef RCC_CRSInitStruct = { 0 };

	/**
   * This prevents the CPU2 to disable the HSI48 oscillator when
   * it does not use anymore the RNG IP
   */
  LL_HSEM_1StepLock( HSEM, 5 );

  LL_RCC_HSI48_Enable();

	while(!LL_RCC_HSI48_IsReady());

	/* Select HSI48 as USB clock source */
	PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_USB;
	PeriphClkInitStruct.UsbClockSelection = RCC_USBCLKSOURCE_HSI48;
	HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct);

	/*Configure the clock recovery system (CRS)**********************************/

	/* Enable CRS Clock */
	__HAL_RCC_CRS_CLK_ENABLE();

	/* Default Synchro Signal division factor (not divided) */
	RCC_CRSInitStruct.Prescaler = RCC_CRS_SYNC_DIV1;

	/* Set the SYNCSRC[1:0] bits according to CRS_Source value */
	RCC_CRSInitStruct.Source = RCC_CRS_SYNC_SOURCE_USB;

	/* HSI48 is synchronized with USB SOF at 1KHz rate */
	RCC_CRSInitStruct.ReloadValue = RCC_CRS_RELOADVALUE_DEFAULT;
	RCC_CRSInitStruct.ErrorLimitValue = RCC_CRS_ERRORLIMIT_DEFAULT;

	RCC_CRSInitStruct.Polarity = RCC_CRS_SYNC_POLARITY_RISING;

	/* Set the TRIM[5:0] to the default value*/
	RCC_CRSInitStruct.HSI48CalibrationValue = RCC_CRS_HSI48CALIBRATION_DEFAULT;

	/* Start automatic synchronization */
	HAL_RCCEx_CRSConfig(&RCC_CRSInitStruct);
#endif

	return;
}
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure LSE Drive Capability
  */
  HAL_PWR_EnableBkUpAccess();
  __HAL_RCC_LSEDRIVE_CONFIG(RCC_LSEDRIVE_LOW);

  /** Configure the main internal regulator output voltage
  */
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI48|RCC_OSCILLATORTYPE_HSI
                              |RCC_OSCILLATORTYPE_HSE|RCC_OSCILLATORTYPE_LSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.LSEState = RCC_LSE_ON;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSI48State = RCC_HSI48_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure the SYSCLKSource, HCLK, PCLK1 and PCLK2 clocks dividers
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK4|RCC_CLOCKTYPE_HCLK2
                              |RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSE;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.AHBCLK2Divider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.AHBCLK4Divider = RCC_SYSCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
  {
    Error_Handler();
  }
}
/**
  * @brief Peripherals Common Clock Configuration
  * @retval None
  */
void PeriphCommonClock_Config(void)
{
  RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

  /** Initializes the peripherals clock
  */
  PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_SMPS|RCC_PERIPHCLK_RFWAKEUP;
  PeriphClkInitStruct.RFWakeUpClockSelection = RCC_RFWKPCLKSOURCE_LSE;
  PeriphClkInitStruct.SmpsClockSelection = RCC_SMPSCLKSOURCE_HSE;
  PeriphClkInitStruct.SmpsDivSelection = RCC_SMPSCLKDIV_RANGE1;

  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN Smps */

  /* USER CODE END Smps */
}


/**
  * @brief AES1 Initialization Function
  * @param None
  * @retval None
  */

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.Timing = 0x00707CBB;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Analogue filter
  */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c1, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Digital filter
  */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c1, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief IPCC Initialization Function
  * @param None
  * @retval None
  */
static void MX_IPCC_Init(void)
{

  /* USER CODE BEGIN IPCC_Init 0 */

  /* USER CODE END IPCC_Init 0 */

  /* USER CODE BEGIN IPCC_Init 1 */

  /* USER CODE END IPCC_Init 1 */
  hipcc.Instance = IPCC;
  if (HAL_IPCC_Init(&hipcc) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN IPCC_Init 2 */

  /* USER CODE END IPCC_Init 2 */

}

/**
  * @brief IWDG Initialization Function
  * @param None
  * @retval None
  */
void MX_IWDG_Init(void)
{
  /* USER CODE BEGIN IWDG_Init 0 */

  /* USER CODE END IWDG_Init 0 */

  /* USER CODE BEGIN IWDG_Init 1 */

  /* USER CODE END IWDG_Init 1 */
  hiwdg.Instance = IWDG;
  hiwdg.Init.Prescaler = IWDG_PRESCALER_256;
  hiwdg.Init.Window = 4095;
  hiwdg.Init.Reload = 4095;
  if (HAL_IWDG_Init(&hiwdg) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN IWDG_Init 2 */

  /* USER CODE END IWDG_Init 2 */

}

/**
  * @brief RF Initialization Function
  * @param None
  * @retval None
  */
static void MX_RF_Init(void)
{

  /* USER CODE BEGIN RF_Init 0 */

  /* USER CODE END RF_Init 0 */

  /* USER CODE BEGIN RF_Init 1 */

  /* USER CODE END RF_Init 1 */
  /* USER CODE BEGIN RF_Init 2 */

  /* USER CODE END RF_Init 2 */

}

/**
  * @brief RNG Initialization Function
  * @param None
  * @retval None
  */
static void MX_RNG_Init(void)
{

  /* USER CODE BEGIN RNG_Init 0 */

  /* USER CODE END RNG_Init 0 */

  /* USER CODE BEGIN RNG_Init 1 */

  /* USER CODE END RNG_Init 1 */
  hrng.Instance = RNG;
  hrng.Init.ClockErrorDetection = RNG_CED_ENABLE;
  if (HAL_RNG_Init(&hrng) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN RNG_Init 2 */

  /* USER CODE END RNG_Init 2 */

}

/**
  * @brief RTC Initialization Function
  * @param None
  * @retval None
  */
static void MX_RTC_Init(void)
{

  /* USER CODE BEGIN RTC_Init 0 */

  /* USER CODE END RTC_Init 0 */

  /* USER CODE BEGIN RTC_Init 1 */

  /* USER CODE END RTC_Init 1 */

  /** Initialize RTC Only
  */
  hrtc.Instance = RTC;
  hrtc.Init.HourFormat = RTC_HOURFORMAT_24;
  hrtc.Init.AsynchPrediv = CFG_RTC_ASYNCH_PRESCALER;
  hrtc.Init.SynchPrediv = CFG_RTC_SYNCH_PRESCALER;
  hrtc.Init.OutPut = RTC_OUTPUT_DISABLE;
  hrtc.Init.OutPutPolarity = RTC_OUTPUT_POLARITY_HIGH;
  hrtc.Init.OutPutType = RTC_OUTPUT_TYPE_OPENDRAIN;
  hrtc.Init.OutPutRemap = RTC_OUTPUT_REMAP_NONE;
  if (HAL_RTC_Init(&hrtc) != HAL_OK)
  {
    Error_Handler();
  }

  /** Enable the WakeUp
  */
  if (HAL_RTCEx_SetWakeUpTimer_IT(&hrtc, 0, RTC_WAKEUPCLOCK_RTCCLK_DIV16) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN RTC_Init 2 */

  /* USER CODE END RTC_Init 2 */

}
/**
  * @brief SPI1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  /* SPI1 parameter configuration*/
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_2; //16Mbits/s
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 7;
  hspi1.Init.CRCLength = SPI_CRC_LENGTH_DATASIZE;
  hspi1.Init.NSSPMode = SPI_NSS_PULSE_DISABLE;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMAMUX1_CLK_ENABLE();
  __HAL_RCC_DMA1_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA1_Channel1_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel1_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel1_IRQn);
  /* DMA1_Channel2_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel2_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel2_IRQn);
  /* DMA1_Channel3_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel3_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel3_IRQn);
  /* DMA1_Channel4_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel4_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel4_IRQn);
  /* DMA1_Channel5_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel5_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel5_IRQn);
  /* DMA1_Channel6_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel6_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel6_IRQn);

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* GPIO Ports Clock Enable */
//  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOE_CLK_ENABLE();

	GPIO_InitStruct.Pin = USART1_RX_PIN;
	GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
	GPIO_InitStruct.Pull = GPIO_PULLUP;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(USART1_RX_GPIO_Port, &GPIO_InitStruct);
  /*Configure GPIO pin Output Level */
//  HAL_GPIO_WritePin(GPIOA, BAT_ADC_EN_Pin|A121_ENABLE_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(BAT_LOAD_EN_GPIO_Port, BAT_LOAD_EN_Pin, GPIO_PIN_RESET);
  GPIO_InitStruct.Pin = LED1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(LED1_GPIO_Port, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = LED2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(LED2_GPIO_Port, &GPIO_InitStruct);

  #if HW_PERI_VER
  GPIO_InitStruct.Pin = POWER_HOLD_PIN;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(POWER_HOLD_GPIO_Port, &GPIO_InitStruct);
  HAL_GPIO_WritePin(POWER_HOLD_GPIO_Port, POWER_HOLD_PIN, GPIO_PIN_SET);
  #else
  GPIO_InitStruct.Pin = POWER_HOLD_PIN;
	GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	HAL_GPIO_Init(POWER_HOLD_GPIO_Port, &GPIO_InitStruct);
  #endif
  /*Configure GPIO pins : BAT_ADC_EN_Pin SPI1_NSS_Pin A121_ENABLE_Pin */
  GPIO_InitStruct.Pin = A121_ENABLE_Pin|SPI1_NSS_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
  HAL_GPIO_WritePin(SPI1_NSS_GPIO_Port, SPI1_NSS_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin : A121_INTERRUPT_Pin */
  GPIO_InitStruct.Pin = A121_INTERRUPT_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  HAL_GPIO_Init(A121_INTERRUPT_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : BAT_LOAD_EN_Pin */
  GPIO_InitStruct.Pin = BAT_LOAD_EN_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(BAT_LOAD_EN_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : BAT_LOAD_EN_Pin */
  GPIO_InitStruct.Pin = A121_PS_ENABLE_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(A121_PS_ENABLE_GPIO_Port, &GPIO_InitStruct);
  HAL_GPIO_WritePin(A121_PS_ENABLE_GPIO_Port, A121_PS_ENABLE_Pin, GPIO_PIN_SET);
  HAL_GPIO_WritePin(A121_PS_ENABLE_GPIO_Port, A121_PS_ENABLE_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : SW1_Pin */
  #if HW_PERI_VER
  GPIO_InitStruct.Pin = SLIDE_SW_ON_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(SLIDE_SW_ON_GPIO_Port, &GPIO_InitStruct);
  #else
  GPIO_InitStruct.Pin = EVENT_KEY_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(EVENT_KEY_GPIO_Port, &GPIO_InitStruct);  
  #endif  
  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI0_IRQn, 0x0F, 0); //event key
  HAL_NVIC_EnableIRQ(EXTI0_IRQn); // event key
  HAL_NVIC_SetPriority(EXTI2_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(EXTI2_IRQn);

  /* Battery IO */
  GPIO_InitStruct.Pin = BAT_LOAD_EN_Pin;
	GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
	GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  HAL_GPIO_Init(BAT_LOAD_EN_GPIO_Port, &GPIO_InitStruct);
  GPIO_InitStruct.Pin = BAT_ADC_EN_Pin;
	GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
	GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  HAL_GPIO_Init(BAT_ADC_EN_GPIO_Port, &GPIO_InitStruct);
}

bool freertos_stackoverflow;
void vApplicationStackOverflowHook (TaskHandle_t xTask, signed char *pcTaskName)
{
	freertos_stackoverflow = true;
}
/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM17 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM17) {
    HAL_IncTick();
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}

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

#ifdef  USE_FULL_ASSERT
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
/*===========================================================================
FUNCTION osTimer_init

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void osSemaphore_init(void)
{
	SemSensorId = osSemaphoreNew(1, 1, NULL); /*< Create the semaphore and make it busy at initialization */
  SemNvId = osSemaphoreNew(1, 1, NULL); /*< Create the semaphore and make it busy at initialization */
}
/*===========================================================================
FUNCTION osTimer_init

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void osTimer_init(void)
{
  /* creation of MainTaskTimer */
  MainTaskTimerHandle = osTimerNew(MainTaskTimerCb, osTimerOnce, NULL, &MainTaskTimer_attributes);
  main_etc_TimerHandle = osTimerNew(main_etc_TimerCb, osTimerOnce, NULL, NULL);
  main_slide_sw_TimerHandle = osTimerNew(main_slide_sw_TimerCb, osTimerOnce, NULL, NULL);
  /* creation of IoTaskTimer */
  IoTaskTimerHandle = osTimerNew(IoTaskTimerCb, osTimerOnce, NULL, &IoTaskTimer_attributes);
  io_idle_timer_Handle = osTimerNew(io_idle_timer_cb, osTimerOnce, NULL, NULL);
  io_led_timer_Handle = osTimerNew(io_led_timer_cb, osTimerOnce, NULL, NULL);
  io_adc_timer_Handle = osTimerNew(io_adc_timer_cb, osTimerOnce, NULL, NULL);
  /* creation of NetworkTimer */
  NetworkTimerHandle = osTimerNew(NetworkTimerCb, osTimerOnce, NULL, &NetworkTimer_attributes);
  network_idle_timer_Handle = osTimerNew(network_idle_timer_cb, osTimerOnce, NULL, NULL);
  network_resendcmd_Handle = osTimerNew(network_resendcmd_cb, osTimerOnce, NULL, NULL);
  network_rsp_timeout_Handle = osTimerNew(network_rsp_timeout_cb, osTimerOnce, NULL, NULL);
  network_timer_modem_fota_Handle = osTimerNew(network_timer_modem_fota_cb, osTimerOnce, NULL, NULL);      
  /* creation of SiTaskTimer */
  SiTaskTimerHandle = osTimerNew(SiTaskTimerCb, osTimerOnce, NULL, &SiTaskTimer_attributes);
  si_rsp_timeout_Handle = osTimerNew(si_rsp_timeout_cb, osTimerOnce, NULL, NULL);
  si_recv_wait_timeout_Handle = osTimerNew(si_recv_wait_timeout_cb, osTimerOnce, NULL, NULL);
  /* creation of BLETaskTimer */
  BLETaskTimerHandle = osTimerNew(BLETaskTimerCb, osTimerOnce, NULL, &BLETaskTimer_attributes);

  /* creation of SensorTaskTimer */
  SensorTaskTimerHandle = osTimerNew(SensorTaskTimerCb, osTimerOnce, NULL, &SensorTaskTimer_attributes);

  /* creation of AlarmTaskTimer */
  AlarmTaskTimerHandle = osTimerNew(AlarmTaskTimerCb, osTimerOnce, NULL, &AlarmTaskTimer_attributes);
  alarm_1sec_Handle = osTimerNew(AlarmTaskTimer_1secCb, osTimerPeriodic, NULL, NULL);
  alarm_sensor_read_Handle = osTimerNew(AlarmTaskTimer_SensorReadCb, osTimerOnce, NULL, NULL);
  alarm_network_send_Handle = osTimerNew(AlarmTaskTimer_NetworkSendCb, osTimerOnce, NULL, NULL);
  /* creation of WakeupTaskTimer */
  WakeupTaskTimerHandle = osTimerNew(WakeupTaskTimerCb, osTimerOnce, NULL, &WakeupTaskTimer_attributes);
}
/*===========================================================================
FUNCTION osMessageQueue_init

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void osMessageQueue_init(void)
{
  /* creation of Main_MsgQueue */
  Main_MsgQueueHandle = osMessageQueueNew (16, sizeof(main_cmd_type), &Main_MsgQueue_attributes);

  /* creation of Io_MsgQueue */
  Io_MsgQueueHandle = osMessageQueueNew (16, sizeof(io_cmd_type), &Io_MsgQueue_attributes);

  /* creation of Network_MsgQueue */
  Network_MsgQueueHandle = osMessageQueueNew (16, sizeof(network_cmd_type), &Network_MsgQueue_attributes);

  /* creation of Si_MsgQueue */
  Si_MsgQueueHandle = osMessageQueueNew (16, sizeof(si_cmd_type), &Si_MsgQueue_attributes);

  /* creation of BLE_MsgQueue */
  BLE_MsgQueueHandle = osMessageQueueNew (16, sizeof(ble_cmd_type), &BLE_MsgQueue_attributes);

  /* creation of Sensor_MsgQueue */
  Sensor_MsgQueueHandle = osMessageQueueNew (16, sizeof(sensor_cmd_type), &Sensor_MsgQueue_attributes);

  /* creation of Alarm_MsgQueue */
  Alarm_MsgQueueHandle = osMessageQueueNew (16, sizeof(alarm_cmd_type), &Alarm_MsgQueue_attributes);

  /* creation of Wakeup_MsgQueue */
  Wakeup_MsgQueueHandle = osMessageQueueNew (16, sizeof(wakeup_cmd_type), &Wakeup_MsgQueue_attributes);
  
  /* creation of WPAN_MsgQueue */
  Nv_MsgQueueHandle = osMessageQueueNew (16, sizeof(nv_cmd_type), &Nv_MsgQueue_attributes);

  /* creation of WPAN_MsgQueue */
  WPAN_MsgQueueHandle = osMessageQueueNew (16, sizeof(uint16_t), &WPAN_MsgQueue_attributes);
}
/*===========================================================================
FUNCTION osTask_init

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void osTask_init(void)
{
//  /* creation of _IoTask */
  _IoTaskHandle = osThreadNew(IoTask, NULL, &_IoTask_attributes);
//
  /* creation of _NvTask */
  _NvTaskHandle = osThreadNew(NvTask, NULL, &_NvTask_attributes);


//  /* creation of _NetworkTask */
 _NetworkTaskHandle = osThreadNew(NetworkTask, NULL, &_NetworkTask_attributes);

  /* creation of _SiTask */
 _SiTaskHandle = osThreadNew(SiTask, NULL, &_SiTask_attributes);
//
//  /* creation of _BLETask */
  _BLETaskHandle = osThreadNew(BLETask, NULL, &_BLETask_attributes);
//
//  /* creation of _SensorTask */
 _SensorTaskHandle = osThreadNew(SensorTask, NULL, &_SensorTask_attributes);

  /* creation of _AlarmTask */
 _AlarmTaskHandle = osThreadNew(AlarmTask, NULL, &_AlarmTask_attributes);

  /* creation of _WakeupTask */
  _WakeupTaskHandle = osThreadNew(WakeupTask, NULL, &_WakeupTask_attributes);

  /* creation of _MainTask */
  _MainTaskHandle = osThreadNew(MainTask, NULL, &_MainTask_attributes);
}
/*===========================================================================
FUNCTION Mutex_init

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void Mutex_init(void) 
{
    myMutexId = osMutexNew(&myMutexAttr);
    if (myMutexId == NULL) 
    {
        // 뮤텍스 생성 실패 처리
    }
}
/*===========================================================================

                                share Func.

===========================================================================*/
/*===========================================================================
FUNCTION iwdg_refresh

DESCRIPTION
Watchdog timeout : 32.768sec
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void iwdg_refresh(void)
{
#if (FEATURE_IWDG == 1)
  HAL_IWDG_Refresh(&hiwdg);
#endif
}
/*===========================================================================
FUNCTION AES128_Test

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void AES128_Test(void)
{
//    uint8_t plainText[16] = {0,}; // 원본 데이터 (최대 16바이트)
//    strncpy((char*)plainText,(char*)"123456789",10);
//    uint8_t cipherText[16] = {0,};         // 암호화된 데이터 저장용
//    uint8_t decryptedText[16] = {0,};      // 복호화된 데이터 저장용
//
//    // 패딩을 추가하여 16바이트 맞추기
//    size_t len = strlen((char *)plainText);
//    uint8_t pkcs_padding = 16 - len;
//    for (size_t i = len; i < 16; i++)
//    {
//        plainText[i] = 16 - len; // 패딩 값으로 채우기
//    }
//
//    MX_AES128_Init();
//
//    // Encrypt the plaintext
//    if (HAL_CRYP_Encrypt(&hcryp1, (uint32_t *)plainText, 4, (uint32_t *)cipherText, 1000) != HAL_OK)
//    {
//        Error_Handler();
//    }
//
//    // Decrypt the ciphertext
//    if (HAL_CRYP_Decrypt(&hcryp1, (uint32_t *)cipherText, 4, (uint32_t *)decryptedText, 1000) != HAL_OK)
//    {
//        Error_Handler();
//    }
//
//    // Compare the decrypted text with the original plaintext (considering padding)
//    if (memcmp(plainText, decryptedText, len) != 0)
//    {
//        Error_Handler();
//    }
//
//    // 원본데이터 얻고자 패딩 데이터 제거
//    uint32_t unpadded_length = PKCS7_Unpad(decryptedText, 16);
//    // Deinitialize the CRYP peripheral
//    if (HAL_CRYP_DeInit(&hcryp1) != HAL_OK)
//    {
//        Error_Handler();
//    }
}
/*===========================================================================
FUNCTION main

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
int main(void)
{
  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();
  /* Config code for STM32_WPAN (HSE Tuning must be done before system clock configuration) */
  MX_APPE_Config();

  /* Configure the system clock */
  SystemClock_Config();

/* Configure the peripherals common clocks */
  PeriphCommonClock_Config();

  /* IPCC initialisation */
  MX_IPCC_Init();
  /* USER CODE BEGIN SysInit */
  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
//  MX_ADC1_Init();
  MX_IWDG_Init();
  MX_RTC_Init();
  MX_SPI1_Init();
  // AES128_sample2();
//  MX_I2C1_Init();
  MX_RNG_Init();
  MX_RF_Init();
  uartInit(DEF_LPUART1,115200);
  #if (FEATURE_IWDG == 1)
  MX_IWDG_Init();
  #else
  //MX_IWDG_Init();
  //HAL_RCC_DBGMCU_CLK_ENABLE();
	__HAL_DBGMCU_FREEZE_IWDG(); 
  #endif
  /* Init scheduler */
  osKernelInitialize();

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  Mutex_init();
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  osSemaphore_init();
  /* USER CODE END RTOS_SEMAPHORES */
  /* Create the timer(s) */
  osTimer_init();
  /* Create the queue(s) */
  osMessageQueue_init();
  /* Create the thread(s) */
  osTask_init();
  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

  /* Init code for STM32_WPAN */
  MX_APPE_Init();
  /* Driver init end */
  // #if (USER_DEBUGGER_SUPPORTED == 1)
  // debugger_onoff(true);
  // #else
  // debugger_onoff(false);
  // #endif
  /* Start scheduler */
  osKernelStart();
  /* We should never get here as control is now taken by the scheduler */
  /* Infinite loop */
  while (1)
  {
    /* loop */
  }
}
