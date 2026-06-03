#ifndef TASK_INC_NVTASK_H_
#define TASK_INC_NVTASK_H_
/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*

							nvtask.h

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

    Created on: 2024. 2. 20.
    Author: songkw
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/

/*===========================================================================

								M A C R O

===========================================================================*/

#define NV_DONE_SIG		0x00000050
/*####################################
			internal flash 
######################################*/
#define FLASH_FREE_SPACE1_START_ADDR 0x08007000
#define FLASH_FREE_SPACE1_SIZE_MAX (4*1024)

#define FLASH_APP_START_ADDR 0x08008000
#define FLASH_APP_SIZE_MAX (236*1024)

#define FLASH_FOTA_BINARY_START_ADDR 0x08043000
#define FLASH_FOTA_BINARY_SIZE_MAX (236*1024)

#define FLASH_FREE_SPACE2_START_ADDR 0x0807E000
#define FLASH_FREE_SPACE2_SIZE_MAX (4*1024)

#define FLASH_SETTING_VALUE_START_ADDR 0x0807f000
#define FLASH_SETTING_VALUE_SIZE_MAX (4*1024)

#define FLASH_CHECK_MAGICNUMBER 0xAABB2544
#define NEW_FWUPDATE_FLAG_MAGICNUMBER 0xBBCC2544
#define FW_CHECK_MAGICNUMBER 0xCCDD2544
#define MAGICNUMBER_CLR 0xFFFFFFFF
/*####################################
			setting value
######################################*/
#define FLASH_SV_HEADER 0x25
/*general*/
#define FLASH_GENERAL_GROUP_CHECK_SIZE	4
#define FLASH_GENERAL_GROUP_ACTIVATION_SIZE	4

/*network*/
#define FLASH_NETWORK_GROUP_HOST_SIZE 64
#define FLASH_NETWORK_GROUP_PORT_SIZE 8
#define FLASH_TELECOM_GROUP_SERVICE_CODE_SIZE 6
#define FLASH_TELECOM_GROUP_DEVICE_NAME_SIZE 16
#define FLASH_TELECOM_GROUP_PIN_NUMBER_SIZE 16
#define FLASH_TELECOM_GROUP_ICCID_SIZE 32
/*LoRa data */
#define FLASH_LORA_GROUP_DEVEUI_SIZE 20
#define FLASH_LORA_GROUP_APPEUI_SIZE 20
#define FLASH_LORA_GROUP_APPKEY_SIZE 40
/*####################################
				etc
######################################*/
/*===========================================================================

                        T Y P E   D E F

===========================================================================*/
typedef struct {
	uint32_t check;
	user_deivce_mode_type mode;
	uint32_t act_magic_num;// 활성화, 비활성화용
} nv_general_group_type;

typedef struct {
	char host[FLASH_NETWORK_GROUP_HOST_SIZE];
	char port[FLASH_NETWORK_GROUP_PORT_SIZE];
} nv_network_group_type;

typedef struct {
	char deveui[FLASH_LORA_GROUP_DEVEUI_SIZE];
	char appeui[FLASH_LORA_GROUP_APPEUI_SIZE];
	char appkey[FLASH_LORA_GROUP_APPKEY_SIZE];
} nv_lora_group_type;

typedef struct {
	uint16_t thresh_hold; // 30 ~ 400
	uint16_t period;//second 1 ~ 300
} nv_sensor_a121_group_type; 

typedef struct {
	nv_sensor_a121_group_type a121;
} nv_sensor_group_type;

typedef struct {
	nv_network_group_type qr; //quality	report
	nv_network_group_type lwm2m; //module FOTA
	char service_code[FLASH_TELECOM_GROUP_SERVICE_CODE_SIZE]; // LGUPLUS_LWM2M_SERVICE_CODE
	char device_name[FLASH_TELECOM_GROUP_DEVICE_NAME_SIZE]; // LGUPLUS_LWM2M_DEVICE_NAME
	char pin_number[FLASH_TELECOM_GROUP_PIN_NUMBER_SIZE]; // 핀번호 저장해서 NB-IoT 활성화 할때 필요, // AES128로 암호화 해야함
	char iccid[FLASH_TELECOM_GROUP_ICCID_SIZE]; // 만약 유심이 변경 되었을 경우 핀번호를 다시 지정하라고 시키기 위한 정보
	uint8_t mode; 
	/* 
	0: 사용안함(기본 기능), 
	1: debug(debug level 0으로 함), 
	2: Test(슬립에 안들어가도록 함), 
	3: Tracking Test( NB-IoT PSM 모드 OFF, 슬립에 안들어가도록 함 ) 
	4: power saving mode 동작 확인 시험 
	*/
} nv_lguplus_group_type;

typedef struct {
	nv_general_group_type	gen;
	nv_network_group_type net;
	nv_lora_group_type lora;
	nv_sensor_group_type sens;
	nv_lguplus_group_type lg;
} nv_setting_value_type;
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

typedef enum {
	NST_INTERNAL_FLASH,
	NST_I2C_EEPROM,
	NST_SPI_EEPROM
} nv_storage_type;
/*================================================
	Main
==================================================*/
/* Commands to be sent to the User Interface task */
typedef enum {
	NV_NONE_F,           	/* NONE CMD */
	NV_TEST_F,				/* TEST RTOS */

	NV_THREAD_INIT_F,		/* initialize thread cmd */
	NV_TIMER_F,			/* default Timer event */
	NV_EEPROM_WRITE_F,
	NV_EEPROM_READ_F,
	NV_EEPROM_ERASEALL_F,
	NV_INTERNAL_FLASH_WRITE_F,
	NV_INTERNAL_FLASH_BURST_WRITE_F,
	NV_INTERNAL_FLASH_READ_F,
	NV_INTERNAL_FLASH_ERASEALL_F,
	NV_NUM_COMMANDS   	/* End of command list (note no comma!)    */
} nv_name_type;
typedef struct {
	nv_name_type              cmd;
	osThreadId_t id;
} nv_hdr_type;

typedef struct {
	nv_hdr_type hdr;
	uint8_t* ptr;
} nv_common_type;

typedef struct {
	nv_hdr_type hdr;
	uint32_t addr;
	uint8_t* ptr;
	uint32_t len;
	bool* status;
} nv_req_type;

typedef union nv_cmd_u {
	/* protect */
	nv_hdr_type hdr;
	/* add */
	nv_common_type	common;
	nv_req_type req;
} nv_cmd_type;
/*===========================================================================

								Local Variable

===========================================================================*/

/*===========================================================================

								Variable

===========================================================================*/
/*===========================================================================

								callback Func.

===========================================================================*/
/*===========================================================================

								Local Func.

===========================================================================*/
void NvTask(void *argument);
/*===========================================================================

								Shared Func.

===========================================================================*/
extern bool nv_write(nv_storage_type type, bool erase, uint32_t addr, uint8_t *data, uint32_t length);
extern bool nv_read(nv_storage_type type, uint32_t addr, uint8_t *data, uint32_t length);
extern bool nv_eraseall(nv_storage_type type, uint32_t addr, uint32_t length);
extern bool nv_flash_erase(uint32_t addr, uint32_t len);
extern bool nv_flash_read(uint32_t addr, uint8_t* ptr, uint32_t len);
extern bool nv_flash_write(uint32_t addr, uint8_t* ptr, uint32_t len);
extern bool nv_flash_burst_write(uint32_t addr, uint8_t* ptr, uint32_t len);
extern bool nv_flash_init(void);
#endif /* TASK_INC_NVTASK_H_ */
