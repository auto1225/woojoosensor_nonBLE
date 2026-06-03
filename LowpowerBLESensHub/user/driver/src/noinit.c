

/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*


					NOINIT    C O D E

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
#include "user_common.h"

extern noinit_data_type noinit_var;
/*===========================================================================

                            M A C R O 

===========================================================================*/
#define NOINIT_MEMSZIE_MAX 64
#define NOINIT_DATASIZE_MAX 8
/*===========================================================================

                            T Y P E   D E F

===========================================================================*/
/*
scatter 파일 설정 
LR_IROM1 0x08000000 0x0007F000  {    ; load region size_region
  ER_IROM1 0x08000000 0x0007F000  {  ; load address = execution address
   *.o (RESET, +First)
   *(InRoot$$Sections)
   .ANY (+RO)
   .ANY (+XO)
  }
  RW_IRAM1 0x20000000 0x0000FFC0  {  ; RW data
   .ANY (+RW +ZI)
  }
  RW_IRAM2 0x2000FFC0 UNINIT 0x00000040  {
		*(NoInit)
  }
}

LR_IROM2 0x0807F000 0x00001000  {
  ER_IROM2 0x0807F000 0x00001000  {  ; load address = execution address
   .ANY (+RO)
  }
}
*/
/*===========================================================================

                            Variable

===========================================================================*/
__attribute__((section(".noinit"))) noinit_data_type noinit_data; // 0x2002ffc0 ~ 0x2002ffff // 64Byte
/*===========================================================================

                            Private function

===========================================================================*/


/*===========================================================================

                            Local Func.

===========================================================================*/

/*===========================================================================

                            share Func.

===========================================================================*/
/*===========================================================================
FUNCTION noinit_init

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void noinit_init(void)
{
  memset(&noinit_data,0, NOINIT_DATASIZE_MAX);
}

/*===========================================================================
FUNCTION noinit_init

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void noinit_data_get(void)
{
  memset(&noinit_data,0,sizeof(noinit_data_type));
}

/*===========================================================================
FUNCTION system_init_check_set

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void system_init_check_set(system_init_check_def def, bool status)
{
	switch(def)
	{
		case SYSINIT_NV:
		{
			noinit_data.sysinit.nv = status;
			break;
		}
		case SYSINIT_SENS:
		{
			noinit_data.sysinit.sensor = status;
			break;
		}		
		case SYSINIT_BLE:
		{
			noinit_data.sysinit.ble = status;
			break;
		}
    case SYSINIT_ADC:
		{
			noinit_data.sysinit.adc = status;
			break;
		}
    case SYSINIT_NETWORK:
		{
			noinit_data.sysinit.network = status;
			break;
		}
		default:
		break;		
	}
}
bool system_init_check(void)
{
  bool status = false;
  status = noinit_data.sysinit.nv & noinit_data.sysinit.sensor & noinit_data.sysinit.ble & noinit_data.sysinit.adc & noinit_data.sysinit.network;
  DBG_PRINT(TT_C_GREEN,"sysinit nv:%d,sens:%d,ble:%d,adc:%d,net:%d",noinit_data.sysinit.nv,noinit_data.sysinit.sensor,noinit_data.sysinit.ble,noinit_data.sysinit.adc,noinit_data.sysinit.network);
  return status;
}
bool system_init_necessary_check(void)
{
  bool status = false;
  status = noinit_data.sysinit.nv & noinit_data.sysinit.sensor & noinit_data.sysinit.ble & noinit_data.sysinit.network;
//   DBG_PRINT(TT_C_GREEN,"sysinit nv:%d,sens:%d,ble:%d,adc:%d,net:%d",noinit_data.sysinit.nv,noinit_data.sysinit.sensor,noinit_data.sysinit.ble,noinit_data.sysinit.network);
  return status;
}

bool system_reset_check(void)
{
  return noinit_data.nvic_system_reset_occur;
}

void system_reset_check_set(bool set)
{
  noinit_data.nvic_system_reset_occur = set;
}

// 리셋 코드 설정 함수 (비트 단위)
void set_system_reset_code_bit(system_rst_resetcode_def code) 
{
    if (code >= 0 && code < SYSRST_MAX) // 범위 체크 (0 <= code < 16)
    {  
      noinit_data.reset_code = (1 << code);  // 해당 비트를 설정
    } 
}

// 2바이트 리셋 코드를 반환하는 함수
uint16_t get_full_system_resetcode(void) 
{
    return noinit_data.reset_code;
}

// 리셋 코드 초기화 함수
void reset_system_resetcode(void) 
{
    noinit_data.reset_code = 0;  // 모든 비트를 초기화
}

// 리셋 코드 저장 함수
void system_reset_with_resetcode(system_rst_resetcode_def code) 
{
    // 리셋 코드 설정
    set_system_reset_code_bit(code);
    // 시스템 리셋 호출
    HAL_NVIC_SystemReset();
}