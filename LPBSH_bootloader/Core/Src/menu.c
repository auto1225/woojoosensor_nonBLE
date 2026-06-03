/**
  ******************************************************************************
  * @file    IAP_Main/Src/menu.c
  * @author  MCD Application Team
  * @brief   This file provides the software which contains the main menu routine.
  *          The main menu gives the options of:
  *             - downloading a new binary file,
  *             - uploading internal flash memory,
  *             - executing the binary file already loaded
  *             - configuring the write protection of the Flash sectors where the
  *               user loads his binary file.
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2016 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under BSD 3-Clause license,
  * the "License"; You may not use this file except in compliance with the
  * License. You may obtain a copy of the License at:
  *                        opensource.org/licenses/BSD-3-Clause
  *
  ******************************************************************************
  */

/** @addtogroup STM32F1xx_IAP
  * @{
  */

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "common.h"
#include "user_flash.h"
#include "menu.h"
#include <stdbool.h>
#include <stdio.h>
#include "user_fota.h"
/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
pFunction JumpToApplication;
uint32_t JumpAddress;
uint32_t FlashProtection = 0;
void JumpToApplication_start(uint32_t appAddress) {
    // 벡터 테이블의 주소를 애플리케이션의 시작 주소로 설정
    // SCB->VTOR = appAddress;

    // 애플리케이션의 초기 스택 포인터를 MSP (Main Stack Pointer) 레지스터에 로드
    __set_MSP(*(volatile uint32_t*)appAddress);

    // 애플리케이션의 리셋 핸들러 주소를 가져옴
    uint32_t resetHandlerAddr = *(volatile uint32_t*)(appAddress + 4);

    // 리셋 핸들러로 점프
    void (*resetHandler)(void) = (void (*)(void))resetHandlerAddr;
    resetHandler();
}
/**
  * @brief  Display the Main Menu on HyperTerminal
  * @param  None
  * @retval None
  */
void main_process(void)
{
  uint32_t sec = 0;
  uint8_t debug[32]={0,};
  Serial_PutString((uint8_t *)"\r\n======================================================================");
  Serial_PutString((uint8_t *)"\r\n=                       CS Bootloader 2024.06.04                     =");
  Serial_PutString((uint8_t *)"\r\n=                                                                    =");
  Serial_PutString((uint8_t *)"\r\n=  STM32WB55 In-Application Programming Application  (Version 1.1.0) =");
  Serial_PutString((uint8_t *)"\r\n=                                                                    =");
  Serial_PutString((uint8_t *)"\r\n=                                                          By Songku =");
  Serial_PutString((uint8_t *)"\r\n======================================================================");
  Serial_PutString((uint8_t *)"\r\n\r\n");
  iwdg_refresh();
  uint32_t jump_addr = fwupdate_start();
  if(jump_addr != 0xFFFFFFFF)
  {
    sprintf((char*)debug,"JumAddr:0x%X\r\n",(int)jump_addr);
    /* default jump to application */
    sec = 2;
    for(uint8_t cnt=0; cnt <= sec; cnt++)
    {
      if(cnt >= sec)
      {
        Serial_PutString((uint8_t *)"timeout occur, go to third(3) state \r\n");
        Serial_PutString((uint8_t *)"Start program execution......\r\n\n");
        #if 1
        JumpToApplication_start(jump_addr);
        #else
        // 벡터 테이블의 주소를 애플리케이션의 시작 주소로 설정
        // SCB->VTOR = jump_addr;
        /* execute the new program */
        JumpAddress = *(__IO uint32_t*) (jump_addr + 4);// JumpAddress = *(__IO uint32_t*) (APPLICATION_ADDRESS + 4);
        /* Jump to user application */
        JumpToApplication = (pFunction) JumpAddress;
        /* Initialize user application's Stack Pointer */
        __set_MSP(*(__IO uint32_t*) jump_addr);// __set_MSP(*(__IO uint32_t*) APPLICATION_ADDRESS);
        JumpToApplication();
        #endif
      }
      else
      {
        sprintf((char*)debug,"timeout:%d\r\n",(int)(sec - cnt));
        Serial_PutString(debug);
        HAL_Delay(1000);
      }
    }
  }
  else
  {
    sprintf((char*)debug,"BootLoader Sleep start\r\n");
  }
  Serial_PutString(debug);
}
/**
  * @}
  */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
