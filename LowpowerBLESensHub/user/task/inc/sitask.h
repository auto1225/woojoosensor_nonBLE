#ifndef TASK_INC_SITASK_H_
#define TASK_INC_SITASK_H_
/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*

							sitask.h

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

    Created on: 2024. 2. 20.
    Author: songkw
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/

/*===========================================================================

								M A C R O

===========================================================================*/
#define SI_DONE_SIG		0x00000090

#define SI_RSP_TIMEOUT_30SEC (30 * 1000)
#define SI_RSP_TIMEOUT_50SEC (50 * 1000)
#define SI_RSP_TIMEOUT_58SEC (58 * 1000)
#define SI_RSP_TIMEOUT_1MIN (60 * 1000)
#define SI_RSP_TIMEOUT_2MIN (120 * 1000)
#define SI_RETRY_COUNT_MAX 5
#define SI_DELAY_RETRY_VERYLONG	(10000)
#define SI_DELAY_RETRY_LONG		(2000)
#define SI_DELAY_RETRY_NORMAL	(1000)
#define SI_DELAY_RETRY_SHORT	(200)

#define SI_EXIST_SEND_DATA_WAIT	(55 * 1000)



#define SI_SENSOR_GROUP_SIZE_MAX (FII_SENS_DATA_MUX_3 - FII_SENS_DATA_MUX_0 + 1)

#define SI_REMS_TK_SIZE_MAX 33
#define SI_CS_OTA_DATA_Q_BUFF_SIZE_MAX 256

#define SI_SENSOR_BACKUP_DATA_NUM_MAX 2
#define SI_SENSOR_BACKUP_DATA_SIZE 256
#define SI_SENSOR_GROUP_SIZE_MAX (FII_SENS_DATA_MUX_3 - FII_SENS_DATA_MUX_0 + 1)
/*=======================================================

					etc

========================================================*/
#define MODEM_ARGC_SIZE_MAX 8
#define MODEM_CMD_DELIM_CHARS ",\r\n"
/*===========================================================================

								T Y P E   D E F

===========================================================================*/
/*=======================================================

					si_thread

========================================================*/
typedef struct {
	q_link_type        link;         	// Queue link 
	q_type             *done_q_ptr;   // Queue to place this cmd on when done 
} si_hdr_q_type;
/* Commands to be sent to the User Interface task */
typedef enum {
	SI_NONE_F,           	/* NONE CMD */
	SI_TEST_F,				/* TEST RTOS */

	SI_THREAD_INIT_F,		/* initialize thread cmd */		
	SI_TIMER_TIMEOUT_E,			/* default Timer event */
	SI_SET_CMD_E,		/*모뎀 통신 커맨드 전송하는 곳 - 메이저 스테이트 안에서만 씀*/
	SI_RECV_WAIT_E,		/* 모뎀 통신 메시지 기다리는 곳 - 메이저 스테이트 안에서만 씀*/
	SI_CMD_RSP_TIMEOUT_E,  /*si 메이저 스테이트 동작 타임아웃 */
	SI_POWER_OFF_E, 				/* 파워 OFF 이벤트  */
	SI_RESPONSE_FROM_NETWORK_F, /* 네트워크에 요청 시 받은 값 들어오는 곳  */
	SI_OTA_REQ_START_E, /* OTA REQ START FLAG*/
	SI_RESPONSE_FROM_MAIN_F, /* MAINTASK에서 이벤트 요청 시 받은 값 들어오는 곳  */
	/* 모뎀 정보  */
	SI_CNUM_F,			// 모뎀 고유 번호 확인
	SI_RSSI_F,			// 감도 확인
	SI_TIME_F,			// 시간 동기화 요청
	SI_NVR_SERIAL_F,	/* modem serial number */
	SI_NUESTATS_F,		// 망 상태 확인
	SI_CGMR_F,			// 네트워크 모듈 버전 확인
	SI_DETACH_F,		// 안테나 OFF 설정
	SI_ATTACH_F,		// 망 상태 확인
	SI_USIM_DEACTIVATION_F,	// usim_deactivation 유심 비활성화 확인
	SI_SOCKET_DATA_SEND_F,		/* TCP, UDP 데이터 전송 */
	SI_REMS_HTTP_DATA_SEND_F,		/* REMS HTTP 데이터 전송 */
	SI_FOTA_F,			/* 펌웨어 업데이트 */
	SI_LGUPLUS_SOCKET_DATA_SEND_F,
	SI_LGUPLUS_DFOTA_F, /* LGU+ NB-IoT 모듈 FOTA */
	/* LoRa */
	SI_LORA_JOIN_F,		/* JOIN까지만 수행 시킴 */
	SI_LORA_RSSI_F,		/* RSSI값 얻어오기 */
	SI_LORA_DATA_SEND_F,		/* LoRaWAN DATA 전송 */
	SI_LORA_INFO_SEND_F,		/* LoRaWAN INFO 전송 */

	/* TEST */
	SI_LORA_RF_TEST_F,		/* LoRaWAN RF 테스트 */
	SI_NBIOT_RF_TEST_F,		/* NB-IoT RF 테스트 */

	SI_NUM_COMMANDS   	/* End of command list (note no comma!)    */
} si_name_type;

typedef struct {
	si_hdr_q_type hdr;
	bool alarm_req_check;							// alarm에서 요청 했는 지 확인 용
	bool ui_req_check;							// ui에서 요청 했는 지 확인 용
	si_name_type req_cmd;					// ui, alarm에서 요청 한 커맨드 저장 
	uint8_t id_index;						
} si_request_info_type;
typedef struct 
{
	si_hdr_q_type hdr;
    uint32_t timeout_set_sec;
    def_sensor_info data;
} si_timeout_data_type;
typedef enum {
	SI_SOCKET_TCP,  
	SI_SOCKET_UDP,

	SI_SOCKET_MAX   	/* End of command list (note no comma!)    */
} si_socket_type;
typedef struct {
	bool alarm_req_check;							// alarm에서 요청 했는 지 확인 용
	bool ui_req_check;							// ui에서 요청 했는 지 확인 용
	si_name_type req_cmd;					// ui, alarm에서 요청 한 커맨드 저장 
	si_name_type event;						// si에서 들어온 command 저장
	bool need_stateM;						// TRUE is neede to process in state machine
	bool stmachine_run;						// si 메이저 스테이트 동작 중.
	si_request_info_type reqest_info; 		// si statemachine queue
	uint8_t *resp_ptr;							//모뎀에서 받은 데이터의 포인터
	uint8_t resp_buffer[MODEM_ATTACH_BUFF_MAX]; //모뎀에서 받은 데이터 버퍼
	int len;									//모뎀에서 받은 데이터의 길이 
	network_name_type net_cmd;	// command response via network thread
	network_process_result 	nw_result;		// netowrk thread's result code
	common_main2si_mode_def main2si_mode;
	bool modem_reset; // 리셋 조건여부
	uint8_t modem_reset_count; // max 2회
	bool sensor_backup_data_clear_flag;		// 저장 된 센서 데이터 초기화 용 플래그
	bool ota_req_start; // si_thread에서 시간업데이트 할때 플레그가 변경 되도록 함.
	bool timeupdate;
	uint64_t cmd_idx;
	uint8_t id_idx;  // 일반적으로 0이며, mux 1개의 채널에 다수가 연결되어 있다면 그에 해당하는 id의 버퍼 index를 가리킴.
	uint8_t rssi;
	uint8_t ber;
	int lora_rssi;
	int lora_snr;
	char cimi[16];//450061222991318 // Query the IMSI(International Mobile Subscriber Identity) number. // IMSI는 각 모바일 사용자를 전 세계적으로 고유하게 식별하기 위해 사용되는 번호입니다.
	char imei[16];//450061222990140 // International Mobile Equipment Identity 모듈 고유번호(MAC address 같은거 )
	char nccid[32]; //8982068086013942833 // 유심 일련번호
	RTC_DateTypeDef date;
	RTC_TimeTypeDef time;
	bool time_update;
	bool data_send_ready;
	bool data_send_success;
	uint8_t data_send_retry_cnt;
	bool socket_close;
	bool task_working;
	uint32_t send_conut;
	uint32_t error_conut;
	bool timeout_data_send_status;
	si_socket_type socket_type;
	bool socket_ota_active;
	bool data_resend_flag;
	uint8_t data_resend_cnt;
	bool fw_update_mode;
	si_name_type backup_cmd;
} si_state_var_type;

typedef struct {	
	uint8_t ota_req_type;
	nv_network_group_type net;
	nv_lora_group_type lora;
	nv_lguplus_group_type lg;
} si_info_var_type;

/*=======================================================

                        sistate

========================================================*/
typedef enum {
	SI_NOSTATE_S,				// no state, used for state stack
	SI_POP_S,					// pop the state stack

	SI_POWER_ON_S,					// start, ui, alarm에서 받은 이벤트 처리하여 메이저 스테이트 변경 하는 곳  
	
	SI_GETINFO_S,				// Get phone_number, Date_time, RSSI, etc.
	SI_SOCKET_SEND2SERVER_S,	// TCP, UDP 데이터 전송
	SI_REMS_HTTP_SEND2SERVER_S,		// REMS HTTP/HTTPS 데이터 전송 
	SI_OTAPROCESS_S,			// FOTA processing
	/* LoRa */
	SI_LORA_SEND2SERVER_S,			// LORA 데이터 전송 
	/* test */
	SI_TEST_S,			// RF_TEST, ETC test
	/* POWER off */
	SI_POWER_OFF_S,				// end 
} si_maj_type;

/*=======================================================

                         common

========================================================*/
typedef struct {
	si_name_type              cmd;
	osThreadId_t id;
} si_hdr_type;

typedef struct {
	si_hdr_type	hdr;
	bool ui;
	bool alarm;
	uint8_t id_index; // 일반적으로 0이며, mux 1개의 채널에 다수가 연결되어 있다면 그에 해당하는 id의 버퍼 index를 가리킴.
} si_data_req_info_type;

typedef struct {
	si_hdr_type	hdr;
	uint8_t*   resp_ptr; // 모뎀에 요청하여 받은 값
	uint8_t   resp_buffer[MODEM_ATTACH_BUFF_MAX]; // 모뎀에 요청하여 받은 값
	uint16_t resp_len;
	network_name_type net_cmd;
	network_process_result result;
} network2si_type;

typedef struct {
	si_hdr_type	hdr;
	uint8_t*   resp_ptr; // 모뎀에 요청하여 받은 값
	uint8_t   resp_buffer[MODEM_ATTACH_BUFF_MAX]; // 모뎀에 요청하여 받은 값
	uint16_t resp_len;
	common_main2si_mode_def mode; 
} main2si_type;

/* Union of all command types.  The header is always present and it        */
/* specifies the command type and attributes.  If the command has          */
/* arguments they follow in the union.                                     */
typedef union si_cmd_u {
	si_hdr_type	hdr;
	network2si_type si;
	si_data_req_info_type req;
	main2si_type main;
} si_cmd_type;
/*===========================================================================

								Local Variable

===========================================================================*/

/*===========================================================================

								Variable

===========================================================================*/
extern si_state_var_type si; // si와 관련된 곳에서만 사용해야 함.
extern si_info_var_type si_info;
/*===========================================================================

								callback Func.

===========================================================================*/
void si_rsp_timeout_cb(void *argument);
void si_recv_wait_timeout_cb(void *argument);
/*===========================================================================

								Local Func.

===========================================================================*/
void SiTaskTimerCb(void *argument);
void SiTask(void *argument);
/*===========================================================================

								Shared Func.

===========================================================================*/
extern void SiTask_common_messageput(si_name_type cmd);
extern void SiTask_init(void);
extern void si_do_event(int in_event);
extern si_maj_type si_getinfo(void);  
extern si_maj_type si_rems_http_send2server(void);
extern si_maj_type si_otaprocess(void);
extern si_maj_type si_socket_send2server(void);
extern si_maj_type si_power_on(void);
extern si_maj_type si_power_off(void);
extern void si_rsp_timeout_timer_start(uint32_t timeout);
extern void si_rsp_timeout_timer_stop(void);
extern bool si_data_request(si_name_type cmd, bool ui, bool alarm, uint8_t id);
extern void set_si_state_var(si_state_var_type in);
extern void get_si_state_var(si_state_var_type* inout);
extern void set_si_info_var(si_info_var_type in);
extern void get_si_info_var(si_info_var_type* inout);
extern void exist_next_send_update(bool flag);
//extern bool si_retry_sensor_modbus_read(modbus_mode_type mode, def_rtc_irq_sub_sensor_type type, modbus_tcp_req_type* tcp, modbus_rtu_req_type* rtu, char* inout);
extern void si_sensor_backup_data_clear(void);
extern void si_sensor_backup_data_set(uint32_t timestamp, uint8_t* ptr, uint16_t len);
extern bool si_sensor_backup_data_get(uint32_t* timestamp, uint8_t* ptr, uint16_t* len, uint8_t idx);
extern void si_recv_wait_timeout_timer_start(uint32_t timeout);
extern void si_recv_wait_timeout_timer_stop(void);
extern void buffer_shift(uint8_t* inout,uint16_t buffer_size, uint16_t len, uint16_t shift);
extern void si_socket_data_send(uint8_t* socket_number, uint8_t* ptr, uint16_t ptr_size);
extern void modem_resp_parsing(const char* delimiter, char* in, uint8_t* argc, char*** argv, char** out_argv, uint8_t out_argv_size);
extern void si_message_q_put(si_cmd_type* data);

extern si_maj_type si_lora_power_on(void);
extern si_maj_type si_lora_power_off(void);
extern si_maj_type si_lora_send2server(void);
extern si_maj_type si_lora_getinfo(void);

extern bool si_timeout_data_q_put(si_timeout_data_type data);
extern bool si_timeout_data_q_peek(si_timeout_data_type* ptr);
extern bool si_timeout_data_q_remove(void);
extern void si_timeout_data_send_status_set(bool set);
extern bool si_timeout_data_send_status_get(void);
extern bool timeout_data_get(sensor_protocol_set_type protocol_type, def_sensor_info* inout);
extern void SiTask_socket_ota_status_set(bool active);
extern bool SiTask_socket_ota_status_get(void);
extern void SiTask_data_resend_status_set(bool flag);
extern bool SiTask_data_resend_status_get(void);
extern void SiTask_socket_ota_send(uint8_t* ptr, uint16_t len, common_main2si_mode_def mode);
extern void SiTask_fwupdate_mode_set(bool mode);
extern bool SiTask_fwupdate_mode_get(void);
extern void set_lguplus_qualityreport(lguplus_qualityreport_type in);
extern void get_lguplus_qualityreport(lguplus_qualityreport_type* inout);
extern bool get_siTask_working_status(void);
#endif /* TASK_INC_SITASK_H_ */

