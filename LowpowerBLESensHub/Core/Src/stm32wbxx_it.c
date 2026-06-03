/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    stm32wbxx_it.c
  * @brief   Interrupt Service Routines.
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

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "stm32wbxx_it.h"
#include "user_common.h"
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN TD */

/* USER CODE END TD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/* External variables --------------------------------------------------------*/
extern IPCC_HandleTypeDef hipcc;
extern DMA_HandleTypeDef hdma_lpuart1_tx;
extern DMA_HandleTypeDef hdma_lpuart1_rx;
extern DMA_HandleTypeDef hdma_usart1_tx;
extern DMA_HandleTypeDef hdma_usart1_rx;
extern UART_HandleTypeDef hlpuart1;
extern UART_HandleTypeDef huart1;
extern RTC_HandleTypeDef hrtc;
extern DMA_HandleTypeDef hdma_spi1_tx;
extern DMA_HandleTypeDef hdma_spi1_rx;
extern TIM_HandleTypeDef htim17;

/* USER CODE BEGIN EV */

/* USER CODE END EV */

/******************************************************************************/
/*           Cortex Processor Interruption and Exception Handlers          */
/******************************************************************************/
/**
  * @brief This function handles Non maskable interrupt.
  */
void NMI_Handler(void)
{
  /* USER CODE BEGIN NonMaskableInt_IRQn 0 */

  /* USER CODE END NonMaskableInt_IRQn 0 */
  /* USER CODE BEGIN NonMaskableInt_IRQn 1 */
  while (1)
  {
  }
  /* USER CODE END NonMaskableInt_IRQn 1 */
}

/**
  * @brief This function handles Hard fault interrupt.
  */
#if 1
void HardFault_Handler(void) {
    __asm volatile (
        "TST lr, #4            \n"  // EXC_RETURN 확인
        "ITE EQ                \n"
        "MRSEQ r0, MSP         \n"  // Main Stack Pointer
        "MRSNE r0, PSP         \n"  // Process Stack Pointer
        "B HardFault_HandlerC  \n"  // C 코드로 분기
    );
}
#include "main.h"

void HardFault_HandlerC(uint32_t *stack) 
{
#if (USER_DEBUGGER_SUPPORTED == 1)
//    uint32_t r0 = stack[0];
//    uint32_t r1 = stack[1];
//    uint32_t r2 = stack[2];
//    uint32_t r3 = stack[3];
//    uint32_t r12 = stack[4];
    uint32_t lr = stack[5];
    uint32_t pc = stack[6];
//    uint32_t psr = stack[7];

    uint32_t hfsr = SCB->HFSR;    // 하드폴트 상태 레지스터
    uint32_t cfsr = SCB->CFSR;    // Configurable Fault Status Register
//    uint32_t mmfar = SCB->MMFAR;  // 메모리 관리 오류 주소
//    uint32_t bfar = SCB->BFAR;    // 버스 오류 주소
//    uint32_t afsr = SCB->AFSR;    // 보조 오류 상태 레지스터
    HARDFAULT_UART_PRINT("HardFault: PC=0x%08lx, LR=0x%08lx, HFSR: 0x%08lx, CFSR: 0x%08lx\r\n", pc, lr, hfsr, cfsr);
    // HARDFAULT_UART_PRINT("HFSR: 0x%08lx, CFSR: 0x%08lx\n", hfsr, cfsr);
    // HARDFAULT_UART_PRINT("\n========== HardFault Detected ==========\n");
    // HARDFAULT_UART_PRINT("Registers:\n");
    // HARDFAULT_UART_PRINT(" R0  = 0x%08lx\n", r0);
    // HARDFAULT_UART_PRINT(" R1  = 0x%08lx\n", r1);
    // HARDFAULT_UART_PRINT(" R2  = 0x%08lx\n", r2);
    // HARDFAULT_UART_PRINT(" R3  = 0x%08lx\n", r3);
    // HARDFAULT_UART_PRINT(" R12 = 0x%08lx\n", r12);
    // HARDFAULT_UART_PRINT(" LR  = 0x%08lx\n", lr);
    // HARDFAULT_UART_PRINT(" PC  = 0x%08lx\n", pc);
    // HARDFAULT_UART_PRINT(" PSR = 0x%08lx\n", psr);
    // HARDFAULT_UART_PRINT("\nSystem Control Block (SCB) Registers:\n");
    // HARDFAULT_UART_PRINT(" HFSR  = 0x%08lx\n", hfsr);
    // HARDFAULT_UART_PRINT(" CFSR  = 0x%08lx\n", cfsr);
    // HARDFAULT_UART_PRINT(" MMFAR = 0x%08lx\n", mmfar);
    // HARDFAULT_UART_PRINT(" BFAR  = 0x%08lx\n", bfar);
    // HARDFAULT_UART_PRINT(" AFSR  = 0x%08lx\n", afsr);
    // HARDFAULT_UART_PRINT("\nCFSR Detailed Breakdown:\n");
    // HARDFAULT_UART_PRINT(" - MemManage Faults:\n");
    // HARDFAULT_UART_PRINT("   IACCVIOL = %u\n", (cfsr & (1 << 0)) ? 1 : 0);
    // HARDFAULT_UART_PRINT("   DACCVIOL = %u\n", (cfsr & (1 << 1)) ? 1 : 0);
    // HARDFAULT_UART_PRINT("   MMFARVALID = %u\n", (cfsr & (1 << 7)) ? 1 : 0);
    // HARDFAULT_UART_PRINT(" - BusFaults:\n");
    // HARDFAULT_UART_PRINT("   IBUSERR = %u\n", (cfsr & (1 << 8)) ? 1 : 0);
    // HARDFAULT_UART_PRINT("   PRECISERR = %u\n", (cfsr & (1 << 9)) ? 1 : 0);
    // HARDFAULT_UART_PRINT("   IMPRECISERR = %u\n", (cfsr & (1 << 10)) ? 1 : 0);
    // HARDFAULT_UART_PRINT("   BFARVALID = %u\n", (cfsr & (1 << 15)) ? 1 : 0);
    // HARDFAULT_UART_PRINT(" - UsageFaults:\n");
    // HARDFAULT_UART_PRINT("   UNDEFINSTR = %u\n", (cfsr & (1 << 16)) ? 1 : 0);
    // HARDFAULT_UART_PRINT("   INVSTATE = %u\n", (cfsr & (1 << 17)) ? 1 : 0);
    // HARDFAULT_UART_PRINT("   INVPC = %u\n", (cfsr & (1 << 18)) ? 1 : 0);
    // HARDFAULT_UART_PRINT("   NOCP = %u\n", (cfsr & (1 << 19)) ? 1 : 0);
    // HARDFAULT_UART_PRINT("\n========== End of HardFault ==========\n");
#else
    system_reset_with_resetcode(SYSRST_HARDFAULT);
#endif
    while (1); // 무한 루프: 시스템 멈춤
}

#else
void HardFault_Handler(void)
{
  /* USER CODE BEGIN HardFault_IRQn 0 */

  /* USER CODE END HardFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_HardFault_IRQn 0 */
    /* USER CODE END W1_HardFault_IRQn 0 */
  }
}
#endif
/**
  * @brief This function handles Memory management fault.
  */
void MemManage_Handler(void)
{
  /* USER CODE BEGIN MemoryManagement_IRQn 0 */

  /* USER CODE END MemoryManagement_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_MemoryManagement_IRQn 0 */
    /* USER CODE END W1_MemoryManagement_IRQn 0 */
  }
}

/**
  * @brief This function handles Prefetch fault, memory access fault.
  */
void BusFault_Handler(void)
{
  /* USER CODE BEGIN BusFault_IRQn 0 */

  /* USER CODE END BusFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_BusFault_IRQn 0 */
    /* USER CODE END W1_BusFault_IRQn 0 */
  }
}

/**
  * @brief This function handles Undefined instruction or illegal state.
  */
void UsageFault_Handler(void)
{
  /* USER CODE BEGIN UsageFault_IRQn 0 */

  /* USER CODE END UsageFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_UsageFault_IRQn 0 */
    /* USER CODE END W1_UsageFault_IRQn 0 */
  }
}

/**
  * @brief This function handles Debug monitor.
  */
void DebugMon_Handler(void)
{
  /* USER CODE BEGIN DebugMonitor_IRQn 0 */

  /* USER CODE END DebugMonitor_IRQn 0 */
  /* USER CODE BEGIN DebugMonitor_IRQn 1 */

  /* USER CODE END DebugMonitor_IRQn 1 */
}

/******************************************************************************/
/* STM32WBxx Peripheral Interrupt Handlers                                    */
/* Add here the Interrupt Handlers for the used peripherals.                  */
/* For the available peripheral interrupt handler names,                      */
/* please refer to the startup file (startup_stm32wbxx.s).                    */
/******************************************************************************/
void EXTI0_IRQHandler(void)
{
  HAL_GPIO_EXTI_IRQHandler(SLIDE_SW_ON_Pin);
}
void EXTI2_IRQHandler(void)
{
  /* USER CODE BEGIN EXTI2_IRQn 0 */

  /* USER CODE END EXTI2_IRQn 0 */
  HAL_GPIO_EXTI_IRQHandler(A121_INTERRUPT_Pin);
  /* USER CODE BEGIN EXTI2_IRQn 1 */

  /* USER CODE END EXTI2_IRQn 1 */
}
/**
  * @brief This function handles RTC wake-up interrupt through EXTI line 19.
  */
void RTC_WKUP_IRQHandler(void)
{
  /* USER CODE BEGIN RTC_WKUP_IRQn 0 */

  /* USER CODE END RTC_WKUP_IRQn 0 */
  HAL_RTCEx_WakeUpTimerIRQHandler(&hrtc);
  /* USER CODE BEGIN RTC_WKUP_IRQn 1 */

  /* USER CODE END RTC_WKUP_IRQn 1 */
}

/**
  * @brief This function handles DMA1 channel1 global interrupt.
  */
void DMA1_Channel1_IRQHandler(void)
{
  /* USER CODE BEGIN DMA1_Channel1_IRQn 0 */

  /* USER CODE END DMA1_Channel1_IRQn 0 */
  HAL_DMA_IRQHandler(&hdma_lpuart1_tx);
  /* USER CODE BEGIN DMA1_Channel1_IRQn 1 */

  /* USER CODE END DMA1_Channel1_IRQn 1 */
}

/**
  * @brief This function handles DMA1 channel2 global interrupt.
  */
void DMA1_Channel2_IRQHandler(void)
{
  /* USER CODE BEGIN DMA1_Channel2_IRQn 0 */

  /* USER CODE END DMA1_Channel2_IRQn 0 */
  HAL_DMA_IRQHandler(&hdma_lpuart1_rx);
  /* USER CODE BEGIN DMA1_Channel2_IRQn 1 */

  /* USER CODE END DMA1_Channel2_IRQn 1 */
}

/**
  * @brief This function handles DMA1 channel3 global interrupt.
  */
void DMA1_Channel3_IRQHandler(void)
{
  /* USER CODE BEGIN DMA1_Channel3_IRQn 0 */

  /* USER CODE END DMA1_Channel3_IRQn 0 */
  HAL_DMA_IRQHandler(&hdma_usart1_tx);
  /* USER CODE BEGIN DMA1_Channel3_IRQn 1 */

  /* USER CODE END DMA1_Channel3_IRQn 1 */
}

/**
  * @brief This function handles DMA1 channel4 global interrupt.
  */
void DMA1_Channel4_IRQHandler(void)
{
  /* USER CODE BEGIN DMA1_Channel4_IRQn 0 */

  /* USER CODE END DMA1_Channel4_IRQn 0 */
  HAL_DMA_IRQHandler(&hdma_usart1_rx);
  /* USER CODE BEGIN DMA1_Channel4_IRQn 1 */

  /* USER CODE END DMA1_Channel4_IRQn 1 */
}

/**
  * @brief This function handles DMA1 channel5 global interrupt.
  */
void DMA1_Channel5_IRQHandler(void)
{
  /* USER CODE BEGIN DMA1_Channel5_IRQn 0 */

  /* USER CODE END DMA1_Channel5_IRQn 0 */
  HAL_DMA_IRQHandler(&hdma_spi1_tx);
  /* USER CODE BEGIN DMA1_Channel5_IRQn 1 */

  /* USER CODE END DMA1_Channel5_IRQn 1 */
}

/**
  * @brief This function handles DMA1 channel6 global interrupt.
  */
void DMA1_Channel6_IRQHandler(void)
{
  /* USER CODE BEGIN DMA1_Channel6_IRQn 0 */

  /* USER CODE END DMA1_Channel6_IRQn 0 */
  HAL_DMA_IRQHandler(&hdma_spi1_rx);
  /* USER CODE BEGIN DMA1_Channel6_IRQn 1 */

  /* USER CODE END DMA1_Channel6_IRQn 1 */
}

/**
  * @brief This function handles TIM1 trigger and commutation interrupts and TIM17 global interrupt.
  */
void TIM1_TRG_COM_TIM17_IRQHandler(void)
{
  /* USER CODE BEGIN TIM1_TRG_COM_TIM17_IRQn 0 */

  /* USER CODE END TIM1_TRG_COM_TIM17_IRQn 0 */
  HAL_TIM_IRQHandler(&htim17);
  /* USER CODE BEGIN TIM1_TRG_COM_TIM17_IRQn 1 */

  /* USER CODE END TIM1_TRG_COM_TIM17_IRQn 1 */
}

/**
  * @brief This function handles USART1 global interrupt.
  */
void USART1_IRQHandler(void)
{
  /* USER CODE BEGIN USART1_IRQn 0 */

  /* USER CODE END USART1_IRQn 0 */
  // HAL_UART_IRQHandler(&huart1);
  /* USER CODE BEGIN USART1_IRQn 1 */
	if(__HAL_UART_GET_FLAG(&huart1, UART_FLAG_IDLE) != RESET)
	{
		__HAL_UART_CLEAR_IDLEFLAG(&huart1);
		UART_IDLECallback(&huart1);
	}

	HAL_UART_IRQHandler(&huart1);
  /* USER CODE END USART1_IRQn 1 */
}

/**
  * @brief This function handles LPUART1 global interrupt.
  */
void LPUART1_IRQHandler(void)
{
  /* USER CODE BEGIN LPUART1_IRQn 0 */

  /* USER CODE END LPUART1_IRQn 0 */
  // HAL_UART_IRQHandler(&hlpuart1);
  /* USER CODE BEGIN LPUART1_IRQn 1 */
	if(__HAL_UART_GET_FLAG(&hlpuart1, UART_FLAG_IDLE) != RESET)
	{
		__HAL_UART_CLEAR_IDLEFLAG(&hlpuart1);
		UART_IDLECallback(&hlpuart1);
	}

	HAL_UART_IRQHandler(&hlpuart1);
  /* USER CODE END LPUART1_IRQn 1 */
}

/**
  * @brief This function handles IPCC RX occupied interrupt.
  */
void IPCC_C1_RX_IRQHandler(void)
{
  /* USER CODE BEGIN IPCC_C1_RX_IRQn 0 */

  /* USER CODE END IPCC_C1_RX_IRQn 0 */
  HAL_IPCC_RX_IRQHandler(&hipcc);
  /* USER CODE BEGIN IPCC_C1_RX_IRQn 1 */

  /* USER CODE END IPCC_C1_RX_IRQn 1 */
}

/**
  * @brief This function handles IPCC TX free interrupt.
  */
void IPCC_C1_TX_IRQHandler(void)
{
  /* USER CODE BEGIN IPCC_C1_TX_IRQn 0 */

  /* USER CODE END IPCC_C1_TX_IRQn 0 */
  HAL_IPCC_TX_IRQHandler(&hipcc);
  /* USER CODE BEGIN IPCC_C1_TX_IRQn 1 */

  /* USER CODE END IPCC_C1_TX_IRQn 1 */
}

/**
  * @brief This function handles HSEM global interrupt.
  */
void HSEM_IRQHandler(void)
{
  /* USER CODE BEGIN HSEM_IRQn 0 */

  /* USER CODE END HSEM_IRQn 0 */
  HAL_HSEM_IRQHandler();
  /* USER CODE BEGIN HSEM_IRQn 1 */

  /* USER CODE END HSEM_IRQn 1 */
}

/* USER CODE BEGIN 1 */

/* USER CODE END 1 */
