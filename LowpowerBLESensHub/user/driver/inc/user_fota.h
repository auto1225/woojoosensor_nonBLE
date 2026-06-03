#ifndef USER_FOTA_H
#define USER_FOTA_H
/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*

   	USER_FOTA   H  E  A  D  E  R    F  I  L  E

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

  Copyright (c) 2022 by Kevinlab INCORPORATED.
  All Rights Reserved.
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/
// #include "thread_prototype.h"
#include <stdint.h>
/*===========================================================================

						M A C R O

===========================================================================*/
#define FOTA_MAGICNUMBER 0xAABB1234
#define FOTA_RETRY_UPDATE_CNT_MAX 2

#define FLASH_PAGE_SIZE_MAX 512//0x800
#define FOTA_DATA_SIZE_MAX 512 // Byte
#define FLASH_SIZE_MAX  0x00080000U
#define FLASH_START_ADDR  0x08040000U
//#define FLASH_END_ADDR  (0x08080000U) // 0x0807FFFF

#define FLASH_BOOTLOADER_START_ADDR 0x00000000U
#define FLASH_BOOTLOADER_END_ADDR (0x00008000U)

#define FLASH_MAIN_START_ADDR 0x08008000U
#define FLASH_MAIN_END_ADDR 0x08040000U

#define FLASH_FOTA_SIZE_MAX 0x00040000U
#define FLASH_FOTA_START_ADDR 0x08040800U
#define FLASH_FOTA_END_ADDR FLASH_END_ADDR

#define FLASH_FOTA_HEADER_START_ADDR 0x08040000U
#define FLASH_FOTA_HEADER_SIZE 0x00000020U // 32byte

#define FOTA_UPDATE_PAGE_SIZE_MAX FLASH_PAGE_SIZE_MAX

/*===========================================================================

                        T Y P E   D E F

===========================================================================*/
/* old */
typedef uint32_t (*fota_write_func_type)(uint32_t start_addr, uint8_t* ptr, uint32_t len);		// cb function
typedef uint32_t (*fota_read_func_type)(uint32_t start_addr, uint8_t* ptr, uint32_t len);		// cb function

typedef enum{
  FOTA_DW_ERASE_CHECK,
  FOTA_DW_READY,
  FOTA_DW_WRTIE,
  FOTA_DW_CRC_CALC,
}fota_download_def;

typedef enum{
  FOTA_UP_READ,
  FOTA_UP_WRTIE,
  FOTA_UP_CRC_CALC,
  FOTA_UP_MAX,
}fota_update_def;

typedef enum{
  FOTA_STATUS_OK,
  FOTA_STATUS_FAIL,
  FOTA_STATUS_READY,
  FOTA_STATUS_CRC_FAIL,
  FOTA_STATUS_COMPLETE,
  FOTA_STATUS_ERROR,
}fota_status_def;

typedef enum {
	FOTA_RW_TYPE_NONE,
	FOTA_RW_TYPE_FLASH,
	FOTA_RW_TYPE_SPIFLASH,
	FOTA_RW_TYPE_MAX
} fota_rw_type;
typedef struct 
{
	fota_rw_type type;
	fota_write_func_type wr_func;		
	fota_read_func_type rd_func;
} fota_type;

typedef struct 
{
	uint32_t magic_number;
	uint16_t fw_version;
	uint32_t binary_total_size;
	uint16_t binary_total_crc16;
} fota_data_list_type;


typedef enum
{
  FUD_NONE,
  FUD_START,
  FUD_REQUEST,
  FUD_RESPONSE,
  FUD_END_REQ,
  FUD_END_RES,


  FUD_MAX
}firmware_update_def;
typedef struct 
{
  uint16_t fw_ver;
  uint32_t req_idx;
  uint16_t req_data_len;
  uint32_t binary_total_size;
  uint16_t binary_total_crc16;
}fw_update_type;
/*===========================================================================

						STATE MACHINE

===========================================================================*/


/*===========================================================================

						Shared Func.

===========================================================================*/
/* new */
extern bool NewFirmware_check(void);
extern void fw_update_init_info_get(fw_update_type* inout);
extern void fw_update_init(void);
extern bool fw_update_start_packet_wait(uint8_t* ptr, uint16_t len);
extern bool fw_update_process(uint8_t* inout_ptr, uint32_t* inout_len, firmware_update_def* out_state, bool* out_success);
extern uint16_t firmware_ver_atoi(void);
extern bool firmware_ver_check(uint16_t new_ver);
extern void fw_update_datalen_set(uint16_t length);
#endif /* USER_FOTA_H */
