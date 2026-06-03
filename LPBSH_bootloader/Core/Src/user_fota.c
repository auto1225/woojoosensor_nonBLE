

/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*


					USER_FOTA    C O D E

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

  Copyright (c) 2023 by Kevinlab INCORPORATED.
  All Rights Reserved.
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/


/* <EJECT> */
/*===========================================================================
						EDIT HISTORY FOR MODULE

$Header:   thtimer.h

when           who     what, where, why
--------       ---     ----------------------------------------------------------

===========================================================================*/


/* <EJECT> */
/*===========================================================================

					 INCLUDE FILES FOR MODULE

===========================================================================*/
/* Every thread including : except main thread */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdbool.h>
#include <time.h>
#include <stdarg.h>
#include <time.h>
#include "math.h"
#include "main.h"

#include "user_flash.h"
#include "noinit.h"
#include "user_fota.h"
#include "user_crc.h"
#include "common.h"
extern noinit_data_type noinit_fota_var;
/*===========================================================================

                            M A C R O 

===========================================================================*/
#define FLASH_APP_START_ADDR 0x08008000
#define FLASH_APP_SIZE_MAX (236*1024)
#define FLASH_FOTA_BINARY_START_ADDR 0x08043000
#define FLASH_FREE_SPACE2_START_ADDR 0x0807E000
#define FLASH_FREE_SPACE2_SIZE_MAX (4*1024)
#define FLASH_PAGE_SIZE_MAX 512//0x800

#define APPLICATION_ADDRESS0     FLASH_APP_START_ADDR
#define APPLICATION_ADDRESS1     FLASH_FOTA_BINARY_START_ADDR

#define FLASH_CHECK_MAGICNUMBER 0xAABB2544

#define NEW_FWUPDATE_FLAG_MAGICNUMBER 0xBBCC2544

#define FW_CHECK_MAGICNUMBER 0xCCDD2544
#define MAGICNUMBER_CLR 0xFFFFFFFF
/*===========================================================================

                            T Y P E   D E F

===========================================================================*/
typedef struct {
	uint16_t fw_ver; //
	uint32_t magic_number; // 펌웨어 업데이트 정상 확인 됬을 경우 삭제 
	uint32_t binary_total_size; // 바이너리 크기
	uint16_t total_crc16; // 펌웨어 업데이트 할 crc16, write 하고 다시 crc16 확인용으로 저장 
} nv_fw_update_info_type;

typedef struct {
	uint32_t new_fw_update_flag;// 펌웨어업데이트를 수행하였을 때 이 플레그를 설정하고 부트로더에서 이를 확인하고 새로운 플래그를 설정한다.
	uint32_t fw_check_flag;// 이게 새로운
  uint32_t error_cnt; 
	nv_fw_update_info_type fw;
} nv_freespace2_group_type;
/*===========================================================================

                            Variable

===========================================================================*/

/*===========================================================================

                            Private function

===========================================================================*/


/*===========================================================================

                            Local Func.

===========================================================================*/

/*===========================================================================

                            share Func.

===========================================================================*/
uint32_t fwupdate_start(void)
{
  uint32_t ret = 0;
  bool status = false;
  nv_freespace2_group_type info={0,};
  /* flash init */
  flashInit();
  /* fwinfo read */
  uint16_t len = sizeof(nv_freespace2_group_type);
  uint32_t addr = FLASH_FREE_SPACE2_START_ADDR;

  for(uint8_t i=0; i < 5; i++)
  {
    status = flashRead(addr, (uint8_t*)&info, len);
    if(status)
    {
      break;
    }
  }
  /* 펌웨어가 정상적으로 업데이트되었는지 확인 */
  if(info.new_fw_update_flag == NEW_FWUPDATE_FLAG_MAGICNUMBER)
  {
    if(info.fw_check_flag == FW_CHECK_MAGICNUMBER)
    {
      info.error_cnt++;
      char buf[64];
      sprintf(buf,"firmware update fail, retry start, error_cnt:%d/5\r\n",(int)info.error_cnt);
      Serial_PutString((uint8_t*)buf);
    }
    
    if(info.fw.magic_number == FLASH_CHECK_MAGICNUMBER)
    {
      Serial_PutString((uint8_t*)"firmware update check start\r\n");

      /* error cnt 값 확인 */
      if(info.error_cnt < 5)
      {
        ret = FLASH_APP_START_ADDR;
        /* 펌웨어 업데이트 시작  */
        bool status = false;
        uint8_t* Bank2Addr = (uint8_t*)FLASH_FOTA_BINARY_START_ADDR;
        uint32_t firmware_size = info.fw.binary_total_size;
        uint16_t firmware_crc16 = info.fw.total_crc16;
        status = flashErase(FLASH_APP_START_ADDR, FLASH_APP_SIZE_MAX);
        HAL_Delay(2000);
        iwdg_refresh();
        status = flashWrite(FLASH_APP_START_ADDR, Bank2Addr, firmware_size);
        iwdg_refresh();
        /* 펌웨어 업데이트 끝  */

        /* 데이터 다받음  & crc16 계산 */
        static uint8_t fw_packet[FLASH_PAGE_SIZE_MAX];
        uint8_t* ptr = fw_packet;
        uint16_t crc16 = 0xFFFF;
        len = 0;
        uint32_t remain_len = firmware_size;
        uint16_t idx = 0;
        uint32_t addr = 0;
        while(remain_len)
        {
          addr = FLASH_FOTA_BINARY_START_ADDR + (idx * FLASH_PAGE_SIZE_MAX);  
          memset(ptr, 0xFF, FLASH_PAGE_SIZE_MAX);

          /* length calculation */
          if(remain_len >= FLASH_PAGE_SIZE_MAX)
          {
            len = FLASH_PAGE_SIZE_MAX;
            remain_len = remain_len - FLASH_PAGE_SIZE_MAX;
          }
          else
          {
            len = remain_len;
            remain_len = 0;
          }
          /* read binary data */
          for(uint8_t i=0; i < 5; i++)
          {
            status = flashRead(addr, ptr, len);
            if(status)
            {
              break;
            }
          }
          /* get CRC */
          crc16 = CRC16(crc16, ptr, len);
          idx++;
        }
        if(crc16 == firmware_crc16)
        {
          Serial_PutString((uint8_t*)"firmware update CRC16 complete\r\n");
        }
        else
        {
          Serial_PutString((uint8_t*)"firmware update CRC16 check Fail\r\n");
        }
        /*펌웨어 업데이트 정상 체크 확인용 플레그 설정 */
        info.fw_check_flag = FW_CHECK_MAGICNUMBER;
      }
      else
      {
        /* sleep mode start */
        ret = 0xFFFFFFFF;
      }

      /* 설정 된 값 다시 저장  */
      if(status)
      {
        for(uint8_t i=0; i < 5; i++)
        {
          status = flashErase(addr, FLASH_FREE_SPACE2_SIZE_MAX);
          HAL_Delay(100);
          if(status)
          {
            status = flashWrite(addr, (uint8_t*)&info, len);
          }
          if(status)
          {
            break;
          }
        }
      }
      /* end */
    }
  }
  else
  {
    Serial_PutString((uint8_t*)"firmware update check Pass\r\n");
    ret = FLASH_APP_START_ADDR;
  }
  
  /* 점프할 주소 지정 */
  return ret;
}
