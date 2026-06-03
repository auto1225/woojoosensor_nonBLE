#ifndef DRIVERS_INC_USER_COMMON_H_
#define DRIVERS_INC_USER_COMMON_H_
/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*

                    			user_common.h

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

    Created on: 2023. 6. 21.
    Author: songkw
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/
/*===========================================================================

								header

===========================================================================*/
#include "cmsis_os.h"
#include "main.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <time.h>
#include <math.h>
#include <time.h>

#include "stm32wbxx_ll_lpuart.h"

/* default header */
#include "flash_driver.h"
#include "app_ble.h"

/*===========================================================================

								M A C R O

===========================================================================*/
/* interface define */
#define MAX_RECV_DEBUGMSG_LEN	LPU1_RX_BUF_SIZE_MAX//512			// Debug MSG buffer size MAX 64 byte

/* function obtion*/
#define DEBUG_MSG_USED 1
#define DEBUG_MSG_UART 1
#define DEBUG_MSG_DBGTRACE 0 // freertos용
/*===========================================================================

								FUNCTION

===========================================================================*/
/************************************************
					System
*************************************************/
#define FEATURE_IWDG 1
#define USER_DEBUGGER_SUPPORTED 0// SWD, JTAG...
/************************************************
					FREERTOS
*************************************************/
// #define WPAN_TASK_STACK_SIZE ((size_t)40960)
#define FREERTOS_USED 1
/************************************************
					Wireless
*************************************************/
#define WIRELESS_MODEL_TYPE_NBIoT 1
#define WIRELESS_MODEL_TYPE_RAK3172 2
#define WIRELESS_MODEL WIRELESS_MODEL_TYPE_RAK3172

#define WIRELESS_MODE_RAK3172_TEST_CODE 0 // 반복적인 재전송 하는 기능
#define WIRELESS_MODE_NBIoT_TEST_CODE 0 // 반복적인 재전송 하는 기능

#define NB_IOT_DM_PORT_ENABLE 0
#define NB_IOT_DM_PORT_DISABLE 0
#define NB_IOT_NCONFIG_READ 0
#define NB_IOT_TEST_SET 0
/************************************************
					BluetoothLE
*************************************************/
/*광고할때 쓰이는 패킷은 31바이트가 제한되어 있으며, 
이중 5바이트 이하는 블루투스 이름으로 사용이 가능함. 
"aci_gap_set_limited_discoverable"함수 설명 참고*/
#define BLE_ADV_NAME "WOOJS" // 5byte max//
#define BLE_FUNCTION_TYPE_CUSTOM 1
#define BLE_FUNCTION_TYPE_HEARTRATE 2
#define BLE_FUNCTION_TYPE BLE_FUNCTION_TYPE_CUSTOM
/************************************************
					etc
*************************************************/
#define FEATURE_NETWORK_SEND_FAIL_DATABACKUP 0

#if WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT
#define FEATURE_LED2_ENABLE 1
#define HW_PERI_VER 1// NB: 1, LoRa: 0 // 이부분 수정 된 곳 찾아서 NB-IoT PP버전에 한해서 전류 재측정해야함.
#else
#define FEATURE_LED2_ENABLE 0
#define HW_PERI_VER 0// NB: 1, LoRa: 0 // 이부분 수정 된 곳 찾아서 NB-IoT PP버전에 한해서 전류 재측정해야함.
#endif

#define FEAUTRE_AES128_ENABLE 1
/**********************************************************************************************************************
 * ■ 버전 예시 : CS_FW_V01.100
 * --------------------------------------------------------------------------------------------------------------------
 * 	의미	 | 펌웨어 프로젝트 이름  |     |     |   모델   |		    		정식 배포 버전	   	     				|
 * --------------------------------------------------------------------------------------------------------------------
 * 	계발단계 | 		CS_FW			|  _  |  V  |  0  |  1  |  .  |  1  |          0           |          0            |
 * --------------------------------------------------------------------------------------------------------------------
 * ■ 모델 번호
 * - V01: 주차센서 LoRaWAN
 * - V02: 주차센서 NB-IoT
 * - V03: 주차센서 LoRaWAN + BLE 차량인식 (거주자우선 주차 / 점유시 1회 비콘 스캔)  ← 신규 제품군
 * - V04 ~ V64 : 예비 모델
 *
 * 정식 배포 버전
 *  - V01.100 : 펌웨어버전
 *
 * ※ device 번호(=ver/1000)가 다르면 FOTA 교차 업그레이드 차단됨 → BLE형(V03)과 일반형(V01)은 펌웨어가 서로 섞이지 않음.
***********************************************************************************************************************/
/* ───────────────────────────────────────────────────────────────────────────
 *  제품군 선택: BLE 차량인식 탑재 여부 (양산 라인 분리)
 *    1 = BLE형 (모델 V03, CS_FW_V03.xxx) — 점유 발생시 BLE 1회 스캔→차량 비콘 LoRa 보고
 *    0 = 일반형 (모델 V01, CS_FW_V01.xxx)
 *  └ 이 한 줄로 펌웨어 이름(버전문자열)·버전번호·제품명이 모두 분기됨.
 * ─────────────────────────────────────────────────────────────────────────── */
#define PRODUCT_BLE_VEHICLE_ID 0
#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT)
#define CS_FIRMWARE_VERSION_FIRST "CS_FW_V" // 7바이트
#define CS_FIRMWARE_VERSION_LAST_PACKET "02.101"// 6바이트,  CS_FIRMWARE_VERSION_LAST * 1000 == 01.000 * 1000 = 1
// #define CS_FIRMWARE_VERSION_LAST_PACKET "02.999"// FOTA 테스트버전
#define CS_PRODUCT_NAME "WJC-PARK-NB"                  // 제품명(NB-IoT형)
#elif (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172)
  #if PRODUCT_BLE_VEHICLE_ID
    /* ■ BLE 차량인식형 (모델 V03) — 점유시 BLE 1회 스캔→비콘 LoRa 보고. 일반형과 device 분리(FOTA 교차 차단) */
    #define CS_FIRMWARE_VERSION_FIRST "CS_FW_V"        // 7바이트
    #define CS_FIRMWARE_VERSION_LAST_PACKET "03.001"   // 6바이트, V03 BLE형 최초. (01.031 기능 + 점유트리거 BLE 차량인식)
    #define CS_PRODUCT_NAME "WJC-PARK-BLE"             // 제품명(BLE형)
  #else
    /* ■ 일반 주차센서형 (모델 V01) */
    #define CS_FIRMWARE_VERSION_FIRST "CS_FW_V" // 7바이트
    #define CS_FIRMWARE_VERSION_LAST_PACKET "01.031"//6바이트, 01.030 + A121 공식 GROUND preset 정합(threshold10→15,period7→10)·obstruction 온도(±20°C)재캘. (벤치검증 필요)
    #define CS_PRODUCT_NAME "WJC-PARK"                 // 제품명(일반형)
  #endif
#else
#define CS_FIRMWARE_VERSION_FIRST "CS_FW_V" // 7바이트
#define CS_FIRMWARE_VERSION_LAST_PACKET "01.009"// 6바이트,  CS_FIRMWARE_VERSION_LAST * 1000 == 01.000 * 1000 = 1
#define CS_PRODUCT_NAME "WJC-PARK"
#endif

/* JEJU 내 PC */
#define CS_SERVER_HOST "49.50.163.116"//"csadmin.iptime.org"
#define CS_SERVER_PORT "5000"//"18899"//"1111"
/* LGU+ oneM2M */
#define LGUPLUS_SERVER_HOST "10.120.182.10"
#define LGUPLUS_SERVER_PORT "50000"
#define LGUPLUS_LWM2M_SERVER_HOST "106.103.233.155"
#define LGUPLUS_LWM2M_SERVER_PORT "5783"
#define LGUPLUS_LWM2M_SERVICE_CODE "PE95"
#define LGUPLUS_LWM2M_DEVICE_NAME "PEN95-01"
#define LGUPLUS_LWM2M_PIN_DEFAULT "0000"
/* general */
#define CS_ACTIVATION_MAGICNUMBER 0xCCDD2544
/* TASK */
#define TASK_RTC_MAX_TIME_MS (24*60*60*1000)
// #define TASKLOCK_TIMEOUT_MS_MAX ((1 * 60) * 1000)//((24 * 60 * 60) * 1000) 
#define TASKLOCK_TIMEOUT_MS_MAX ((24 * 60 * 60) * 1000) 
#define TASKLOCK_SLEEP_MS_MAX (25 * 1000)
#define TASK_HANG_CHECK_MAX ( (26 * 60 * 60) * 1000 )//26 hour
/* SENSOR */
/*LoRA */
#define CS_LORA_DEVEUI "aabbccddeeffaabb"
#define CS_LORA_APPEUI "aabbccddeeffaabb"
#define CS_LORA_APPKEY "aabbccddeeffaabb1122334455667788"
#define CS_LORA_DEVEUI_SIZE 16
#define CS_LORA_APPEUI_SIZE 16
#define CS_LORA_APPKEY_SIZE 32

#define TICK_MAX_MS      0xFFFFFFFFU
/* teraterm setting */
// 참고 : https://m.blog.naver.com/chu2_1/120152511989
#define TT_C_BLACK "\033[0m"
#define TT_C_RED "\033[1;31m"
#define TT_C_GREEN "\033[1;32m"
#define TT_C_YELLOW "\033[1;33m"
#define TT_C_BLUE "\033[1;34m"
#define TT_C_MAGENTA "\033[1;35m"
#define TT_C_CYAN "\033[1;36m"
#define TT_C_WHITE "\033[1;37m"
#define TT_C_NONE ""

#define CID_SIZE_MAX 16
#define DRIT_ID_BUF_SIZE_MAX 4    // 최대 4개 
/*===========================================================================

								user header

===========================================================================*/
/* user custom header */
#include "user_queue.h"
#include "uart.h"
#include "user_crc.h"
#include "bc95.h"
#include "rak3172.h"
//#include "acc_integration.h"
#include "user_a121.h"
#include "user_fota.h"
#include "cs_protocol.h"
#include "noinit.h"
#include "ex_eeprom.h"
#include "app_conf.h"
#include "dbg_trace.h"
#include "user_lowpower.h"
#include "user_flash.h"
#include "user_crc.h"
#include "schdule_events.h"
#include "user_ble_app.h"
#include "ref_app_parking_main.h"
#include "user_calendar.h"
#include "user_battery.h"
#include "user_encrypt.h"
/*===========================================================================

								T Y P E   D E F

===========================================================================*/
typedef enum {
   THREAD_OP_OK,
   THREAD_OP_COMMON_ERROR,
   THREAD_OP_BUSY,
   
   /* ... */
   THREAD_OP_MAX
} thread_ack_type;

typedef struct {
	q_link_type        link;         	// Queue link 
	q_type             *done_q_ptr;   // Queue to place this cmd on when done 
} q_hdr_type;

struct tmrTimerControl; /* The old naming convention is used to prevent breaking kernel aware debuggers. */
typedef struct tmrTimerControl * TimerHandle_t;
typedef TimerHandle_t TimerId;
typedef void (*timer_cb_func_type)(void);		// cb function



typedef enum {
	UDM_NOT_USED,
	UDM_PARKING_LORAWAN,
	UDM_PARKING_NBIOT,
	UDM_PARKING_LORAWAN_RF_TEST,
	UDM_PARKING_NBIOT_RF_TEST,
	UDM_BLE_RF_TEST,
	UDM_FWUPDATE_TEST,
	/* num MAX */
	UDM_MAX,
} user_deivce_mode_type;	


typedef struct {
	bool server_status;
	bool sensor_status;
	bool time_update_check;
	bool forced_server_send;
	bool server_send_error_status;
	uint32_t bk_forced_server_send_ms;
	uint32_t of_forced_server_send_ms;
	uint32_t bk_server_rst_ms;
	uint32_t of_server_rst_ms;	
	uint32_t bk_sensor_ms;
	uint32_t of_sensor_ms;

	uint32_t act_magic_num; // magic number : CCDD2544
	system_init_check_type sysinit;
} common_state_var_type;

typedef enum {
	CSE_NONE,
	CSE_SENSOR,
	CSE_FORCED_SERVER_SEND,
	CSE_SERVER_SEND_ERR,
	/* max */
	CSE_MAX
} common_schedule_event_type;

typedef enum { // 0: default, 1: FOTA, 2~ : ETC
	CM2SM_NONE,  // CS protocol 사용하는 모드
	CM2SM_FOTA, // FOTA사용하기 위한 모드

	CM2SM_MAX  
} common_main2si_mode_def;
/*===========================================================================

								Variable

===========================================================================*/
extern common_state_var_type common;
/* osTask */
extern osThreadId_t _MainTaskHandle;
extern const osThreadAttr_t _MainTask_attributes;
extern osThreadId_t _IoTaskHandle;
extern const osThreadAttr_t _IoTask_attributes;
extern osThreadId_t _NetworkTaskHandle;
extern const osThreadAttr_t _NetworkTask_attributes;
extern osThreadId_t _SiTaskHandle;
extern const osThreadAttr_t _SiTask_attributes;
extern osThreadId_t _BLETaskHandle;
extern const osThreadAttr_t _BLETask_attributes;
extern osThreadId_t _SensorTaskHandle;
extern const osThreadAttr_t _SensorTask_attributes;
extern osThreadId_t _AlarmTaskHandle;
extern const osThreadAttr_t _AlarmTask_attributes;
extern osThreadId_t _WakeupTaskHandle;
extern const osThreadAttr_t _WakeupTask_attributes;
extern osThreadId_t _NvTaskHandle;
extern const osThreadAttr_t _NvTask_attributes;
/* osMessageQueue */
extern osMessageQueueId_t Main_MsgQueueHandle;
extern const osMessageQueueAttr_t Main_MsgQueue_attributes;
extern osMessageQueueId_t Io_MsgQueueHandle;
extern const osMessageQueueAttr_t Io_MsgQueue_attributes;
extern osMessageQueueId_t Network_MsgQueueHandle;
extern const osMessageQueueAttr_t Network_MsgQueue_attributes;
extern osMessageQueueId_t Si_MsgQueueHandle;
extern const osMessageQueueAttr_t Si_MsgQueue_attributes;
extern osMessageQueueId_t BLE_MsgQueueHandle;
extern const osMessageQueueAttr_t BLE_MsgQueue_attributes;
extern osMessageQueueId_t Sensor_MsgQueueHandle;
extern const osMessageQueueAttr_t Sensor_MsgQueue_attributes;
extern osMessageQueueId_t Alarm_MsgQueueHandle;
extern const osMessageQueueAttr_t Alarm_MsgQueue_attributes;
extern osMessageQueueId_t Wakeup_MsgQueueHandle;
extern const osMessageQueueAttr_t Wakeup_MsgQueue_attributes;
extern osMessageQueueId_t Nv_MsgQueueHandle;
extern const osMessageQueueAttr_t Nv_MsgQueue_attributes;
extern osMessageQueueId_t WPAN_MsgQueueHandle;
extern const osMessageQueueAttr_t WPAN_MsgQueue_attributes;
/* osTimer */
/* MAIN */
extern osTimerId_t MainTaskTimerHandle;
extern const osTimerAttr_t MainTaskTimer_attributes;
extern osTimerId_t main_etc_TimerHandle;
extern osTimerId_t main_slide_sw_TimerHandle;
/* IO */
extern osTimerId_t IoTaskTimerHandle;
extern const osTimerAttr_t IoTaskTimer_attributes;
extern osTimerId_t io_idle_timer_Handle;
extern osTimerId_t io_led_timer_Handle;
extern osTimerId_t io_adc_timer_Handle;
/* network */
extern osTimerId_t NetworkTimerHandle;
extern const osTimerAttr_t NetworkTimer_attributes;
extern osTimerId_t network_idle_timer_Handle;
extern osTimerId_t network_resendcmd_Handle;
extern osTimerId_t network_rsp_timeout_Handle;
extern osTimerId_t network_timer_modem_fota_Handle;
/* si */
extern osTimerId_t SiTaskTimerHandle;
extern const osTimerAttr_t SiTaskTimer_attributes;
extern osTimerId_t si_rsp_timeout_Handle;
extern osTimerId_t si_recv_wait_timeout_Handle;
/* BLE */
extern osTimerId_t BLETaskTimerHandle;
extern const osTimerAttr_t BLETaskTimer_attributes;
extern osTimerId_t SensorTaskTimerHandle;
extern const osTimerAttr_t SensorTaskTimer_attributes;
extern osTimerId_t AlarmTaskTimerHandle;
extern osTimerId_t alarm_1sec_Handle;;
extern osTimerId_t alarm_sensor_read_Handle;
extern osTimerId_t alarm_network_send_Handle;
extern const osTimerAttr_t AlarmTaskTimer_attributes;
extern osTimerId_t WakeupTaskTimerHandle;
extern const osTimerAttr_t WakeupTaskTimer_attributes;

/* semaphore */
extern osSemaphoreId_t SemSensorId;
extern osSemaphoreId_t SemNvId;
/* mutex */
extern osMutexId_t myMutexId;
/*===========================================================================

								Task Sub Header

===========================================================================*/
#include "cli.h"
/*===========================================================================

								Task Header

===========================================================================*/

#include "maintask.h"
#include "alarmtask.h"
#include "iotask.h"
#include "networktask.h"
#include "nvtask.h"
#include "sensortask.h"
#include "sitask.h"
#include "bletask.h"
#include "wakeuptask.h"
/*===========================================================================

								Local Variable

===========================================================================*/


/*===========================================================================

								Local Func.

===========================================================================*/

/*===========================================================================

								Shared Func.

===========================================================================*/
extern bool TimerStart(TimerId* id, uint32_t ms);
extern bool TimerStop(TimerId* id);
extern bool TimerCreate(TimerId* id, void (*timer_callback)(void) );
extern uint32_t sensor_time_check_end(void);
extern void rtc_set_periodic_wakeup(uint32_t ms);
extern void go_to_sleep(void);
extern void taskhang_cnt(void);
extern void taskhang_cnt_add(uint32_t add);
#endif /* DRIVERS_INC_USER_COMMON_H_ */
