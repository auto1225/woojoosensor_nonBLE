#ifndef NOINIT_H
#define NOINIT_H
/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*

   	NOINIT_H   H  E  A  D  E  R    F  I  L  E

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

  Copyright (c) 2022 by Kevinlab INCORPORATED.
  All Rights Reserved.
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/
#include <stdint.h>
#include <stdbool.h>
/*===========================================================================

						M A C R O

===========================================================================*/
#define NOINIT_FOTA_MAGICNUMBER 0xCCDD1111

/*===========================================================================

                        T Y P E   D E F

===========================================================================*/
typedef enum 
{
	SYSINIT_NV,
	SYSINIT_SENS,
	SYSINIT_BLE,
	SYSINIT_ADC,
	SYSINIT_NETWORK,

	SYSINIT_MAX
}system_init_check_def;
typedef enum 
{
	SYSRST_WDT,
	SYSRST_HARDFAULT,
	SYSRST_FREERTOS_EXCEPT,
	SYSRST_SYSINITCHECK_FAIL,
	SYSRST_SENSREAD_MUTEX_ERR,
	SYSRST_SERVERSEND_TIMEOUT,
	SYSRST_SENSREAD_TIMEOUT,
	SYSRST_FWUPDATTE,
	SYSRST_CLI_RST,
	SYSRST_CLI_MODESET,
	SYSRST_RESERVE1,
	SYSRST_RESERVE2,
	SYSRST_RESERVE3,
	SYSRST_RESERVE4,
	SYSRST_RESERVE5,
	SYSRST_RESERVE6,
	SYSRST_MAX = 16
}system_rst_resetcode_def;
typedef struct 
{
	bool nv;
	bool sensor; // 센서 초기화가 잘 되는 지 확인 
	bool ble; // 블루투스 비활성화 되는 지 확인.
	bool adc; // 3.3V 기준 3.3V가 읽히는 지 확인 
	bool network;// network module 정상 확인
	bool remain1;
	bool remain2;
	bool remain3;
}system_init_check_type;
typedef struct 
{
	bool success;
	uint8_t retry;
}fwupdate_check_type;

typedef struct
{
    system_init_check_type sysinit;
	fwupdate_check_type fw;
	bool nvic_system_reset_occur;
	uint16_t reset_code;// resetcode
} noinit_data_type;
/*===========================================================================

						STATE MACHINE

===========================================================================*/
/*===========================================================================

						Shared Variable.

===========================================================================*/
extern noinit_data_type noinit_data;
/*===========================================================================

						Shared Func.

===========================================================================*/
extern void noinit_init(void);
extern bool system_init_check(void);
extern bool system_init_necessary_check(void);
extern void system_init_check_set(system_init_check_def def, bool status);
extern void system_reset_check_set(bool set);
extern bool system_reset_check(void);
extern void set_system_reset_code_bit(system_rst_resetcode_def code); 
extern uint16_t get_full_system_resetcode(void); 
extern void reset_system_resetcode(void); 
extern void system_reset_with_resetcode(system_rst_resetcode_def code);

#endif /* NOINIT_H */
