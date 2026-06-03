#ifndef TASK_INC_NETWORKTASK_H_
#define TASK_INC_NETWORKTASK_H_
/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*

							networktask.h

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

    Created on: 2024. 2. 20.
    Author: songkw
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/

/*===========================================================================

								M A C R O

===========================================================================*/
#define MODEM_ATTACH_BUFF_MAX	US1_RX_BUF_SIZE_MAX//(256) //(512 + 32)//(512 + 128)//256
#define MODEM_AT_SENDBUFF_MAX	MODEM_ATTACH_BUFF_MAX//256
#define MODEM_COMPARE_BUFF_MAX  64

#define NETWORK_DONE_SIG		0x00000060

#define RSP_TIMEOUT_1SEC	1000
#define RSP_TIMEOUT_2SEC	2000
#define RSP_TIMEOUT_3SEC	3000
#define RSP_TIMEOUT_4SEC	4000
#define RSP_TIMEOUT_5SEC	5000
#define RSP_TIMEOUT_10SEC	10000
#define RSP_TIMEOUT_15SEC	15000
#define RSP_TIMEOUT_18SEC	18000
#define RSP_TIMEOUT_20SEC	20000
#define RSP_TIMEOUT_25SEC	25000
#define RSP_TIMEOUT_30SEC	30000
#define RSP_TIMEOUT_35SEC	(35 * RSP_TIMEOUT_1SEC)
#define RSP_TIMEOUT_40SEC	40000
#define RSP_TIMEOUT_50SEC	50000
#define RSP_TIMEOUT_1MIN	(60 * RSP_TIMEOUT_1SEC)
#define RSP_TIMEOUT_2MIN	(2 * RSP_TIMEOUT_1MIN)
#define RSP_TIMEOUT_3MIN	(3 * RSP_TIMEOUT_1MIN)
#define RSP_TIMEOUT_4MIN	(4 * RSP_TIMEOUT_1MIN)

#define NETWORK_POWER_ON_RETRY_COUNT_MAX (6 + 6)
#define NETWORK_AT_RETRY_COUNT_MAX 5
#define NETWORK_RETRY_COUNT_MAX 6
#define NETWORK_SW_ATTACH_RETRY_COUNT_MAX 25
#define NETWORK_HW_ATTACH_RETRY_COUNT_MAX 180
#define NETWORK_ATTACH_SW_RESET_CNT_MAX 4
#define NETWORK_DELAY_RETRY_VERYLONG	(10000)
#define NETWORK_DELAY_RETRY_LONG	(2000)
#define NETWORK_DELAY_RETRY_NORMAL	(1000)
#define NETWORK_DELAY_RETRY_SHORT	(200)

/*modem RF test */
#define NETWORK_MODEM_RF_TEST_TIMER_MS (1000)
/* modem fota */
#define NETWORK_MODEM_FTOA_TIMER_MS (5000)
#define NETWORK_MODEM_FTOA_TIMER_MS_MAX (1000 * 60 * 10) // 10 min
/* uart idle timer */
#define NETWORK_IDLE_TIMER_TIMEOUT_MS 300 // maximum 응답시간 300ms
#define NETWORK_IDLE_LONG_TIMER_TIMEOUT_MS 400
#define NETWORK_IDLE_VERYLONG_TIMER_TIMEOUT_MS 600
/*===========================================================================

								T Y P E   D E F

===========================================================================*/
typedef bool (*resp_func_type)(char *recvdata, char* inout);		// cb function
typedef bool (*evt_resp_func_type)(char* recvdata, char* inout);		// cb function

/*===========================================================================

                         network_thread

===========================================================================*/
/* Commands to be sent to the User Interface task */
typedef enum {
	NETWORK_NONE_F,           	/* NONE CMD */
	NETWORK_TEST_F,				/* TEST RTOS */
	NETWORK_THREAD_INIT_F,		/* initialize thread cmd */
	NETWORK_TIMER_F,			/* default Timer event */
	NETWORK_ATCMD_PYPASS_F, // AT+CMD BYPASS용도
	/* power */
	NETWORK_POWER_ON_F, 		/* MODEM Power ON */
	NETWORK_POWER_OFF_F, 		/* MODEM Power Off */
	NETWORK_POWER_RESET_F, 		/* MODEM RESET */

	/* ready */
	NETWORK_READY_F,		/* 부팅이 되고 준비 상태일때 들어오는 곳 */
	/* data */
	NETWORK_SEND_F,			/* send data */ 
	NETWORK_IDLE_RECV_F,			/* receive data from DMA IDLE IRQ */
	NETWORK_RECV_F,			/* receive data from DMA IRQ */
	/* 기타 기능 */
	NETWORK_PIN_CHECK_F,
	NETWORK_PIN_CHECK_RESULT_F,
	/* 모뎀 정보  */
	NETWORK_CNUM_F,			/* 모뎀 고유 번호 확인  ex)  모뎀번호,  로라모뎀  Device_eui 등  */
	NETWORK_RSSI_F,			/* 감도 확인  */
	NETWORK_TIME_F,			/* 시간 동기화 정보   */
	NETWORK_NUESTATS_F,    // Query UE Statistics
	NETWORK_CGMR_F,  		/* network module version info */

	/* TCP & UDP */
	NETWORK_SERVER_SOCKET_F, // SOCKET 통신 시작
	NETWORK_SERVER_DISABLE_IoT_RD, // iot 플랫폼 설정 비활성화 상태 조회
	NETWORK_SERVER_DISABLE_IoT, // iot 플랫폼 설정 비활성화
	NETWORK_SERVER_SOCKET_SCAN_F, // 소켓 상태 조회
	NETWORK_SERVER_SOCKET_CR_F, // 소켓 생성
	NETWORK_SERVER_SOCKET_OPEN_F, // 소켓 연결
	NETWORK_SERVER_SOCKET_TCP_DATA_SEND_F, // 소켓 데이터 전송
	NETWORK_SERVER_SOCKET_UDP_DATA_SEND_F,
	NETWORK_SERVER_SOCKET_DATA_RECV_WAIT_F, // 소켓 데이터 전송
	NETWORK_SERVER_SOCKET_CLOSE_F, // 소켓 연결 종료
	NETWORK_SERVER_SOCKET_CLOSE_E, // 소켓 연결 종료 이벤트

	/* HTTP/HTTPS */
	NETWORK_SERVER_HTTP_F, //HTTP 통신 시작
	NETWORK_SERVER_HTTP_CONF_SET_F,	 /* HEAD, DATA 등 각종 METHOD 값 설정 및 파일 전송모드 등 설정  */
	NETWORK_SERVER_HTTP_RAW_FILE_MODE_F,/* /tmp/transmit_raw 파일 생성/삭제  */
	NETWORK_SERVER_HTTP_START_F,		/* HTTP/HTTPS 통신 시작 */
	/* network 커맨드 처리  */
	NETWORK_STATE_CMD_START_IDX,	// Start cmd IDX


	NETWORK_STATE_CMD_END_IDX,		// End cmd IDX
	/* FOTA */

	/* LORA */
	NETWORK_LORAWAN_F,
	NETWORK_LORAWAN_RSSI_F,
	NETWORK_LORAWAN_SNR_F,
	NETWORK_LORAWAN_DATA_SEND_F,
	NETWORK_LORAWAN_DATA_RECV_F,
	NETWORK_LORAWAN_DATA_RECV_CB_E,

	/* TEST */
	NETWORK_LORAWAN_RF_TEST_F,

	/* 네트워크 state machine 내부에서 사용 중인 커맨드 리스트  */
	NETWORK_DATA_RECEIVE_E,			// NETWORK_DATA_RECV_I convert State Event by callback func. (because need to quickly return rx buffer)

	NETWORK_RESET_MODEM_E,			// Reset Modem (Restart)
	NETWORK_CMD_PROCESS_OK_E,		// Modem Response after send cmd to modem
	NETWORK_CMD_PROCESS_NOTOK_E,
	NETWORK_CMD_PROCESS_BUSY_E,
	NETWORK_SET_CMD_E,				// request send cmd in state
	NETWORK_CMD_RSP_TIMEOUT_E,		// expire time to response  after AT CMD sent
	NETWORK_WAIT_MSG_E,				// 커맨드를 보내서 메시지 응답을 기다리는 것이 아닌, 부팅메시지와 같은 것을 기다리는 곳

	NETWORK_MODEM_FOTA_TIMER_E,
	NETWORK_MODEM_DETACH_E, // modem Detach event start
	NETWORK_MODEM_ATTACH_E, // modem attach event start
	NETWORK_LWM2M_DFOTA_E, // module FOTA

	NETWORK_NUM_COMMANDS   	/* End of command list (note no comma!)    */
} network_name_type;

typedef enum{
	MODEM_TYPE_NONE,		// Not Used
	NODEM_TYPE_BC95,
	NODEM_TYPE_RAK3172,

	MODEM_TYPE_MAX
} modem_used_type;
	typedef enum{
	NETWORK_PROCESS_FAIL,		// Results Failure for Requested Command
	NETWORK_PROCESS_WAIT,		// Requires time for Requested Command, Network send the result again soon.
	NETWORK_PROCESS_BUSY,		// Can't not process for Requested Command, because busy (other processing now)
	NETWORK_PROCESS_INVALID,	// Can't not process for Requested Command, because invalid state
	NETWORK_PROCESS_OK,			// Results Successful for Requested Command
	NETWORK_PROCESS_TERMINATION,// usim_Termination
	NETWORK_PROCESS_SUSPENSION,	// usim_suspension
	NETWORK_PROCESS_DETACH,	// detach
	NETWORK_PROCESS_MAX
} network_process_result;

/*===========================================================================

                         nwstate

===========================================================================*/
#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT)
typedef enum {
	/* BC95 */
	MODEM_CMD_BC95_AT, // UART 확인
	MODEM_CMD_BC95_ATE0, //모뎀 echo 끔
	MODEM_CMD_BC95_CFUN, //
	MODEM_CMD_BC95_NCCID, //모뎀 유심정보 확인
	MODEM_CMD_BC95_NRB, //모뎀 리셋
	MODEM_CMD_BC95_CEREG_SET, //네트워크 등록 설정
	MODEM_CMD_BC95_CEREG, //네트워크 등록상태 확인
	MODEM_CMD_BC95_CGATT, //네트워크 활성화 확인 // 30초정도 걸린다고함
	MODEM_CMD_BC95_CSQ, // RSSi, BER
	MODEM_CMD_BC95_CIMI, //USIM카드 번호 확인
	MODEM_CMD_BC95_CCLK, //시간 값 읽어오기
	MODEM_CMD_BC95_CGSN, //IMEI 번호 확인
	MODEM_CMD_BC95_NCONFIG, // 네트워크 연결 자동화 활성화/비활성화 설정
	MODEM_CMD_BC95_NBAND,
	MODEM_CMD_BC95_NNUESTATS,
	MODEM_CMD_BC95_CGDCONT,
	/* BC95 TCP/UDP */
	MODEM_CMD_BC95_QREGSWT, //IoT 플랫폼 비활성화 ex) AT+QREGSWT=2
	MODEM_CMD_BC95_CGPADDR, //모뎀 IP 확인 ex) AT+CGPADDR
	MODEM_CMD_BC95_NSOCR, //모뎀 IP 확인 ex) AT+NSOCR=STREAM,6,0,1
	MODEM_CMD_BC95_NSOCO, // 모뎀 소켓 연결 ex) AT+NSOCO=1,220.180.239.212,8009
	MODEM_CMD_BC95_NSOSD, // 모뎀 데이터 전송
	MODEM_CMD_BC95_NSOST, // 모뎀 데이터 전송
	MODEM_CMD_BC95_NSONMI, // 모뎀 데이터 수신 알람
	MODEM_CMD_BC95_NSORF, // 모뎀 데이터 수신 확인
	MODEM_CMD_BC95_NSOCL, // 모뎀 소켓연결 종료
	MODEM_CMD_BC95_CSCON, // URC  보고 플래그 설정 ex) AT+CSCON=1
	MODEM_CMD_BC95_NSOSTF, // UDP 데이터 전송 ex) AT+NSOSTF=0,220.180.239.212,8052,0x400,2,AB30
	/* BC95 ETC */
	MODEM_CMD_BC95_NLOGLEVEL, //DM 포트 활성화/비활성화
	MODEM_CMD_BC95_CPSMS,
	MODEM_CMD_BC95_CGMR,
	MODEM_CMD_BC95_NPIN,
	MODEM_CMD_BC95_CPIN,
	/* LWM2M */
	MODEM_CMD_BC95_QLWSERVERIP,
	MODEM_CMD_BC95_QLWEPNS,
	MODEM_CMD_BC95_QLWMBSPS,
	MODEM_CMD_BC95_QBOOTSTRAPHOLDOFF,
	MODEM_CMD_BC95_QGMR, // 모듈 펌웨어 버전 확인

	MAX_MODEM_CMD
} MODEM_CMD_LIST;
#elif (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172)
typedef enum {
	/* 기본 */
	MODEM_CMD_RAK3172_AT, //UART 상태 확인
	/* 기본설정 */
	MODEM_CMD_RAK3172_NWM, //LoRaWAN 설정
	MODEM_CMD_RAK3172_NJM, //OTAA 설정
	MODEM_CMD_RAK3172_CFM, //Confirm Mode 설정
	MODEM_CMD_RAK3172_CLASS, //class 설정
	MODEM_CMD_RAK3172_BAND, //band 설정
	MODEM_CMD_RAK3172_DR, // data rate 설정
	MODEM_CMD_RAK3172_LPM, // 저전력 모드 진입 설정
	MODEM_CMD_RAK3172_LPMLVL, //저전력 모드 레벨 설정(STOP2로 설정)
	MODEM_CMD_RAK3172_ADR, // ADR 설정
	MODEM_CMD_RAK3172_TXP, // TXP 설정
	MODEM_CMD_RAK3172_LBT, // LBT 설정
	/* key 설정 */
	MODEM_CMD_RAK3172_DEVEUI, //device eui 확인/설정
	MODEM_CMD_RAK3172_APPEUI, //application eui 확인/설정
	MODEM_CMD_RAK3172_APPKEY, //application key 확인/설정
	/* network */
	MODEM_CMD_RAK3172_NJS, // join 상태 확인
	MODEM_CMD_RAK3172_JOIN, // join 설정
	MODEM_CMD_RAK3172_RSSI, // RSSI
	MODEM_CMD_RAK3172_SNR, //SNR
	MODEM_CMD_RAK3172_SEND, // 데이터 전송
	MODEM_CMD_RAK3172_SEND_RECV, // 데이터 전송 후 받기 
	/* test */
	MODEM_CMD_RAK3172_CW, //Send a continuous wave
	/* event */
	MODEM_CMD_RAK3172_EVT_RX, // 데이터 수신 확인
	MODEM_CMD_RAK3172_BOOT, //booting message 확인


	MAX_MODEM_CMD
} MODEM_CMD_LIST;
#endif

typedef enum {
	AT_DIR_NONE,

	AT_DIR_READ,
	AT_DIR_WRITE,
	AT_DIR_TEST,
	AT_DIR_NORMAL,
	AT_DIR_READ_SELF,// 특수한 경우에 사용되는 것으로, 커맨드를 READ할 떄 입력한 커맨드로 응답값을 받고 싶을 떄 사용 ex) AT+RSSI? -> +RSSI=12 일때 +RSSI를 기다리는 기능

	AT_DIR_MAX
} modem_at_cmd_direction;

typedef struct {
	network_name_type state_cmd;//network_name_type state_cmd;		// Sent CMD
	int at_cmd;							// at cmd type (ITU or 3GPP, or Teladin, ...)
	modem_at_cmd_direction dir;			// read/write/test
	resp_func_type check_func;			// check response function ptr (different for every cmd)
	char notify;			// 알림 발생 번호
} modem_resp_info;

typedef struct {
	bool modem_reset;						// 모뎀 리셋
	network_name_type event;								// XX_E enum type
	bool stmachine_run;						// State Machine running or not / TRUE : On / FALSE: Off(network state init)
	bool need_stateM;						// TRUE is neede to process in state machine
	char at_buff[MODEM_AT_SENDBUFF_MAX];	// at커맨드 요청하여 받은 응답값의 정보를 저장하는 곳, 또는 서버로 부터 받은 데이터 저장하는 곳
	char RxEvt_buff[MODEM_AT_SENDBUFF_MAX];	// RX 이벤트 값을 파싱한 걸 저장하는 곳
	char attach_buff[MODEM_ATTACH_BUFF_MAX]; // si에서 AT 커맨드 사용 시 write 할 내용을 저장 하는 곳
	char compare_msg[MODEM_COMPARE_BUFF_MAX]; // 모뎀에서 찾아야 하는 메시지
	bool netw_acqu;
	modem_resp_info modem_resp;				// information for Receive response from Modem
	evt_resp_func_type event_cb_func;			// 모뎀에서 명령없이 들어오는 특수한 이벤트 값을 처리하는 함수를 등록 하는 곳
	bool modem_fota_start;
	uint8_t modem_fota_step;
	uint32_t modem_fota_timer_max;
	bool modem_fota_system_reset;
	bool event_check;

	bool modem_pwr_on;
	uint32_t idle_timer_ms;
	bool module_default_init;
	bool module_init;
	bool lora_join;
	bool usim_Termination;// 유심 해지 
	bool usim_suspension; // 유심 일시정지 
	bool detach_evt; // 단말전원 OFF 이벤트
	bool module_lwm2m_init;
	bool pin_enabled; // PIN 활성화
	bool reset_check; // 리셋 여부 확인
	bool disable_network;//CEREG:0 일경우
} nw_state_var_type;

/*
NW_OFF_S	<->	NW_START_UP_S	<->	NW_IDLE_S	<->	NW_PPP_S
                                                <-> NW_SMS_S
*/
typedef enum {
	NW_NOSTATE_S,                // no state, used for state stack
	NW_POP_S,                    // pop the state stack
	NW_START_UP_S,				 // 각종 모뎀 초기화 및 모뎀전원 on 하는 곳
	NW_IDLE_S,					// can be receive cmd from other thread
	NW_SOCKET_S,				// TCP & UDP Connect
	NW_HTTP_S,					// HTTP/HTTPS Connect
	NW_MQTT_S,					// MQTT/MQTTS(TLS) Connect
	NW_SMS_S,					// Send SMS
	NW_LORAWAN_S,				// LORAWAN send

  	NW_OFF_S,					// Entry & Final state

} nw_maj_type;

typedef enum{
	AT_FMT_NORMAL,		// in normal Spec
	AT_FMT_DEFAULT,		// special rule :  AT 커맨드 종류 중 "AT" 또는 "ATE0"와 비슷한 것만 보낼 때만 쓰는 룰
	AT_FMT_TX_EXCEPT,	// special rule : TX
	AT_FMT_RX_EXCEPT,	// special rule : RX
	AT_FMT_BOTH_EXCEPT,	// special rule : RX, TX
	AT_FMT_RX_NONE,		// special rule : response none cmd (for CNS Router)
	AT_FMT_READ_PTR,

	AT_FMT_MAX
} at_cmd_format;

typedef enum {
	RESP_NONE,			// This string is dummy.  (ignore msg)
	RESP_OK,
	RESP_ERROR,
	RESP_BUSY,
	RESP_MAX
} response_type;

typedef struct {
	const char *cmd_str;
	at_cmd_format fmt;
	const char *resp_str;
	const char *resp_2nd_str;
	const char *resp_fail_str;
	const char *resp_etc_fail_str;
} at_cmd_info_type;
/*===========================================================================

								Local Variable

===========================================================================*/
typedef struct {
	network_name_type              cmd;
	osThreadId_t id;
} network_hdr_type;

typedef struct {
	network_hdr_type	hdr;
	char*	ptr; // 모뎀에 요청 할때 붙이는 설정 값;
	uint16_t len;
} si2network_type;
typedef struct {
	network_hdr_type	hdr;
	pin_check_process_def req;
	char data1[16]; // PIN1 or PUK
	char data2[16]; // PIN2
} network_pin_check_type;
typedef struct {
	network_hdr_type	hdr;
	char data[128];
} network_atcmd_bypass_type;
/* Union of all command types.  The header is always present and it        */
/* specifies the command type and attributes.  If the command has          */
/* arguments they follow in the union.                                     */
typedef union network_cmd_u {
	network_hdr_type	hdr;
	si2network_type		net;
	network_pin_check_type pin;
	network_atcmd_bypass_type atcmd;
} network_cmd_type;


/* UI Grobal Variable */


/*===========================================================================

								Variable

===========================================================================*/
extern nw_state_var_type net;
extern const at_cmd_info_type AT_CMD[MAX_MODEM_CMD];
/*===========================================================================

								callback Func.

===========================================================================*/
/*===========================================================================

								Local Func.

===========================================================================*/
void network_idle_timer_cb(void *argument);
void network_resendcmd_cb  (void *argument);
void network_rsp_timeout_cb  (void *argument);
void network_timer_modem_fota_cb(void *argument);
void NetworkTimerCb(void *argument);
void NetworkTask(void *argument);
/*===========================================================================

								Shared Func.

===========================================================================*/
extern response_type check_normal_fmt_response(char* raw_data, char* inout, int at_cmd, modem_at_cmd_direction dir);
extern void NetworkTask_common_messageput(network_name_type cmd);
extern void NetworkTask_init(void);
extern char value2hexastring(uint8_t value);
extern uint32_t bin2ascii(uint8_t *src_ptr, char *dest_ptr, uint16_t length);
extern uint8_t hexastring2value(char hexa_str);
extern uint32_t ascii2bin(char *src_ptr, uint8_t *dest_ptr);
extern void network_message_q_put(network_cmd_type* data);
extern void messageput_network_common(network_name_type name, bool isr_used);
extern void nw_do_event(int in_event);
extern nw_maj_type nwstate_startup(void);
extern void at_rsp_timer_stop(void);
extern void network_state_timer_stop(void);
extern void network_response2state(int cmd);
extern char* nextptr_strstr(char* src_ptr, const char* cmp_str);
extern modem_used_type get_modem_type(void);
extern void invalid_si_req(int cmd);
extern void set_modem_response(network_name_type cmd, resp_func_type check_fun, int at_cmd, modem_at_cmd_direction direction, uint8_t notify);
extern void set_rsp_timer(uint32_t ms);
extern bool normal_rsp_msg_handler(char* recvdata, char* inout);
extern bool send_at_cmd(network_name_type requested_cmd, int at_cmd, modem_at_cmd_direction dir, char* attach_msg, resp_func_type response_fun);
extern bool modem_cmd_delay_retry(int cmd,uint32_t ms, uint32_t max_retry_cnt);
extern nw_maj_type nwstate_idle(void);
extern nw_maj_type nwstate_socket(void);
extern void response_for_SI_req(uint8_t* ptr, int len, network_name_type cmd, network_process_result result);
extern bool whttp_rsp_msg_cb(char* recvdata, char* inout);
extern nw_maj_type nwstate_http(void);
extern nw_maj_type nwstate_off(void);
extern void messageput_network_cmd_reqeust(network_name_type name, char* attach_msg, char* compare_msg);
extern char value2hexastring(uint8_t value);
extern uint32_t bin2ascii(uint8_t *src_ptr, char *dest_ptr, uint16_t length);
extern uint8_t hexastring2value(char hexa_str);
extern uint32_t ascii2bin(char *src_ptr, uint8_t *dest_ptr);
extern void network_modem_reset_flag_set(bool flag); 
extern bool network_modem_reset_flag_get(void);
extern bool socket_recv_msg_handler(char* recvdata, char* inout);
extern uint16_t BSWAP_U16(uint16_t in);
extern uint32_t BSWAP_U32(uint32_t in);
extern uint64_t BSWAP_U64(uint64_t in);
extern void network_goto_sleep(void);
extern void network_wakeup(void);
extern void network_modem_rst(void);
extern void system_reset_count_print(uint32_t Delay);
extern void network_idle_timer_set(uint32_t ms);
extern uint32_t network_idle_timer_get(void);
extern void network_uart_init(void);
extern nw_maj_type nwstate_startup_lora(void);
extern nw_maj_type nwstate_idle_lora(void);
extern bool event_rsp_msg_handler(char* recvdata, char* inout);
extern nw_maj_type nwstate_lorawan(void);
extern bool network_uart_init_status(void);
extern void network_uart_init_status_set(bool set);
extern uint8_t binaryStringToByte(char* binaryString);
extern void network_usim_status(bool* Termination, bool* suspension);
extern void NetworkTask_pin_check_messageput(pin_check_process_def req, char* pin, char* puk);
extern pin_check_process_res_def bc95_npin_check_process(char* data, uint8_t* count_ptr);
extern void NetworkTask_pin_write(char* newpin);
extern void NetworkTask_atcmd_bypass_messageput(char* ptr);
extern void psm_mode_set(uint8_t on);
extern void network_disable_status_set(bool status);
extern bool network_disable_status_get(void);
#endif /* TASK_INC_NETWORKTASK_H_ */
