#ifndef TASK_INC_MAINTASK_H_
#define TASK_INC_MAINTASK_H_
/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*

							maintask.h

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

    Created on: 2024. 2. 2.
    Author: songkw
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/

/*===========================================================================

								M A C R O

===========================================================================*/

/*===========================================================================

								T Y P E   D E F

===========================================================================*/
typedef enum {
	MM_NONE_F, // 기본 값이며, CLI 까지만 가능하도록 함.
	MM_ALL_LOG_F, // 개발자 디버깅용
	MM_INFO_SLEEP_F, // 인포 메시지까지 볼수있음 슬립은 들어감// LGU+ 기본 인증 모드
	MM_INFO_NONE_SLEEP_F, // 인포 메시지까지 볼수있고, 슬립에 못들어가도록 함. // LGU+ 기본 인증 모드
	MM_REPEAT_DATASEND_NONE_SLEEP_F, // 지속적으로 데이터를 쏘는 기능
	MM_PSM_DISABLED_NONE_SLEEP_F,
	MM_DISABLE_NONE_SLEEP_F,
	MM_AT_CMD_NONE_SLEEP_F, // 모듈 AT+CMD 테스트 할 수 있는 기능
	/* Driving Test */
	// network access and registration test
	// reselection
	// mobile data performance test
	// UICC interworking test
	
	/* Weak Field Test ( 정지) */
	// network access and registration test
	// data performance test
	// UICC interworking test

	MM_MAX_F
} main_mode_type;

typedef enum {
	MF_NONE_F,
	MF_SERIAL_F,
	MF_BLE_F,
	MF_RAK3172_F,
	MF_BC95G_F,

	MF_MAX_F
} main_fwupdate_protocol_type;
typedef enum {
	MLSC_NONE_F,
	MLSC_BLE_ADV_F, // 블루투스 광고 모드상태
	MLSC_BLE_CONN_F, // 블루투스 연결상태
	/* 네트워크 동작 */
	MLSC_NET_DATASEND_F, // 데이터 전송 시, 빨강 LED 점멸 
	MLSC_NET_CONN_FAIL_F,//일시정지,해지(미개통) 상태 일때  빨강 파랑 LED 반복적으로 점멸 0.5초 주기로 20회 반복(10초)
	/* LGU+ NETWORK OTA */
	MLSC_NET_OTA_ERROR_F, // 커맨드 오류, LED 끔
	MLSC_NET_OTA_FAIL_F, // 인터넷 연결실패 oR NoSVC 1분 이후, 빨강 LED 켬
	MLSC_NET_OTA_LOW_RSRP_F, // 약전계, 보라 LED 켬
	MLSC_NET_OTA_HIGH_RSRP_F, // 강전계, 파랑 LED 켬
	MLSC_NET_OTA_USIM_ERROR_F, // USIM ERROR, 빨강 LED 점멸
	MLSC_NET_OTA_USIM_PROVISIONING_F, // USIM 개통 중, 파랑 LED 점멸
	/* LGU+ 동작 시나리오 */
	MLSC_NET_POWER_OFF_F, // 단말 OFF, LED 끔 // 제거함.
	MLSC_NET_POWER_ON_F, // 단말 ON, 빨강 LED 켬
	MLSC_NET_ATTACH_TRY_F, // attach 시도 중..., 빨강 LED 지속적으로 켬
	MLSC_NET_ATTACH_COMPLETE_F, //attach 완료..., 빨강 LED 끔
	MLSC_NET_LWM2M_TRY_FAIL_F,// attach 완료 후, 서버등록 실패시 빨강 파랑 LED 반복적으로 점멸 0.5초 주기로 20회 반복(10초)
	MLSC_NET_LWM2M_TRY_F, // 플랫폼 연동 시도 중..., 빨강 LED 점멸
	MLSC_NET_LWM2M_COMPLETE_F, // 플랫폼 연동 성공, 파란색으로 3초간 점등 유지
	MLSC_NET_DETACH_TRY_F, // Detach 처리 중.
	/* 기본 */
	MLSC_LED_OFF,
	
	MLSC_MAX_F
} main_led_status_ctrl_type;

typedef enum {
	MAIN_NONE_F,
	MAIN_MSG_TEST_F,
	MAIN_TIMER_TIMEOUT_E,
	MAIN_ETC_TIMER_TIMEOUT_E,
	MAIN_SLIDE_SW_E,
	MAIN_EVEVT_KEY_E,
	MAIN_SYSINIT_CHECK_F,
	MAIN_CLI_F,
	MAIN_MODE_F,
	MAIN_PIN_CHECK_F,
	MAIN_ACTIVATION_F,
	MAIN_SCHDULE_EVT_SET_F,
	MAIN_SENSREAD_START_SET_F,
	MAIN_SENSREAD_PROCESS_F,
	MAIN_NETWORK_CHECK_F,
	MAIN_NETWORK_SEND_F,
	MAIN_NETWORK_INFO_SEND_F,
	MAIN_NETWORK_SEND_RESULT_F,
	MAIN_NETWORK_RSSI_F,
	MAIN_NETWORK_RSSI_RESULT_F,
	MAIN_NETWORK_NUESTATS_F,
	MAIN_NETWORK_NUESTATS_RESULT_F,
	MAIN_NETWORK_LED_STATUS_CTRL_F,
	MAIN_NETWORK_SUSPENSION_INIT_F, //usim_suspension
	MAIN_NETWORK_SUSPENSION_CHECK_F, //usim_suspension
	MAIN_NETWORK_TERMINATION_INIT_F, 
	MAIN_NETWORK_DETACH_RESULT_F, //Detach event
	MAIN_LGUPLUS_QUALITYREPORT_SEND_F,
	MAIN_FWUPDATE_INIT_F,
	MAIN_FWUPDATE_F,
	MAIN_DFWUPDATE_INIT_F,
	MAIN_DFWUPDATE_F,
	MAIN_MAX_F
} main_name_type;

typedef struct {
	main_name_type              cmd;
	osThreadId_t id;
} main_hdr_type;


typedef struct {
	main_hdr_type	hdr;
	bool status;
	uint32_t data;
} main_common_type;

typedef struct {
	main_hdr_type	hdr;
	bool sync;
	uint8_t	data[MAX_RECV_DEBUGMSG_LEN];
	uint8_t* ptr;
	bool* status;

} main_cli_type;

typedef struct {
	main_hdr_type	hdr;
	main_fwupdate_protocol_type	pt;
	uint8_t	data[MAX_RECV_DEBUGMSG_LEN];
	uint8_t* ptr;
	uint32_t len;
} main_fwupdate_type;

typedef struct {
	main_hdr_type	hdr;
	uint8_t evt_cmd;
	bool result;
	void* ptr; // data ptr
	bool init_flag; // 센서 처리하기 전에 한번 먼가 초기화 기능 수행할 때 필요한 기능.. 필요하면 쓰세요~
} main_evt_result_type;

typedef struct {
	main_hdr_type	hdr;
	bool suspension; //일시정지 상태 값 , true: 일시정지 상태 , false: 정상
} main_network_type;
typedef struct {
	main_hdr_type	hdr;
	main_led_status_ctrl_type status; 
} main_led_status_type;

typedef struct {
	main_hdr_type	hdr;
	schedule_evt_id_def id;
	bool used;
	uint32_t sec;
} main_schdule_evt_type;

typedef struct {
	main_hdr_type	hdr;
	uint8_t	data[MAX_RECV_DEBUGMSG_LEN];
	uint8_t* ptr;
	pin_check_process_res_def res;
	uint8_t count;
} main_pin_check_type;

typedef union main_cmd_u {
	main_hdr_type              hdr;
	main_common_type	common;
	main_cli_type 		cli;
	main_fwupdate_type	fwu;
	main_evt_result_type evt;
	main_network_type 	net;
	main_led_status_type led;
	main_schdule_evt_type sch;
	main_pin_check_type pin;
} main_cmd_type;
/*===========================================================================

								Local Variable

===========================================================================*/

/*===========================================================================

								Variable

===========================================================================*/

/*===========================================================================

								Local Func.

===========================================================================*/
void MainTask(void *argument);
void MainTaskTimerCb(void *argument);
void main_etc_TimerCb(void *argument);
void main_slide_sw_TimerCb(void *argument);
/*===========================================================================

								Shared Func.

===========================================================================*/
extern void FreeRTOS_exceptionCb(void);
extern void user_device_mode_set(user_deivce_mode_type mode);
extern user_deivce_mode_type user_device_mode_get(void);
extern void MainTask_common_test_messageput(uint32_t cnt);
extern void MainTask_common_messageput(main_name_type cmd);
extern void MainTask_common_data_messageput(main_name_type cmd, bool status, uint32_t data);
extern void MainTask_common_isr_messageput(main_name_type cmd);
extern void MainTask_cli_messageput(char* ptr, bool sync, bool* cli_status);
extern void MainTask_fw_update_messageput(uint8_t* ptr, uint16_t len);
extern void MainTask_evt_messageput(main_name_type cmd, uint8_t evt_cmd, bool result, bool init_flag, void* data_ptr);
extern void system_init_check_set(system_init_check_def def, bool status);
extern void MainTask_net_usim_suspension_messageput(bool suspension);
extern void MainTask_led_status_ctrl_messageput(main_led_status_ctrl_type stat);
extern void MainTask_sch_evt_messageput(schedule_evt_id_def id, bool used, uint32_t time);
extern uint32_t lguplus_distributed_time_get(void);
extern void MainTask_pin_check_messageput(char* ptr, pin_check_process_res_def res, uint8_t count);
extern bool first_boot_send_get(void);
extern void first_boot_send_set(void);
#endif /* TASK_INC_MAINTASK_H_ */
