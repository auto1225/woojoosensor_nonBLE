#ifndef TASK_INC_IOTASK_H_
#define TASK_INC_IOTASK_H_
/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*

							iotask.h

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

    Created on: 2024. 1. 23.
    Author: songkw
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/
/*===========================================================================

								T Y P E   D E F

===========================================================================*/
typedef enum{
	DBG_LV_NORMAL, // 전부 보여 줌
	DBG_LV_FATAL,  // 치명적인 에러만 보여줌
	DBG_LV_INFO,  // 센서 정보와 같은 어떤 상태인 지만 알려줌
	DBG_LV_EVT,  // EVT정보
	DBG_LV_CLI,  // CLI만 출력되도록 함.
	DBG_LV_DISABLE, // 비활성화
	DBG_LV_ATCMD, // AT+CMD BYPASS 모드, 네트워크 모듈 커맨드 날릴 때 사용

	DBG_LV_MAX
}debug_level;
extern debug_level debug_level_set;
/*===========================================================================

						special Shared Func.

===========================================================================*/
extern void teraterm_debugPrintf(debug_level dbg_lv, char *file_path, int line, const char* color, const char *fmt, ...);
extern char* except_dirpath_str(char* file_path);
/*===========================================================================

								M A C R O

===========================================================================*/
#define DEBUG_FREE_RTOS_USE 1 // 메모리 누수에 의하여 기존 함수에 있는 vsnprintf같은 newlib 같은거 사용 불가함.. 사용하려면 스텍 크기 늘리던가 해야하는데 아직까진 잔 버그가 엄청 많아서 불안정한듯.. 걍 사용 안함.

#define MAX_DEBUGMSG_LEN	128			// Debug MSG buffer size MAX 64 byte

#define COMPENSATE_VBAT_DIVIDER                   3         /* the converted digital value is on third of the VBAT voltage */
#define VDD_REFINT                     ((uint32_t) 1200)    /* Value of VrefInt            (unit: mV) */
#define RANGE_12BITS                   ((uint32_t) 4095)    /* Max value with a full range of 12 bits */
#define COMPUTATION_VDD_USING_VREFINT_12BITS_TO_VOLTAGE(ADC_DATA)                        \
  ( ((VDD_REFINT) * RANGE_12BITS) / ADC_DATA)

#define ADC_RES_MAX 146.0 // 3.6V
#define ADCRES2VOLTAGE(RAW) ((RAW/ADC_RES_MAX) * 100)

#if DEBUG_FREE_RTOS_USE
extern char msg_buf[MAX_RECV_DEBUGMSG_LEN];

#define ENABLE_DEBUG
#ifdef ENABLE_DEBUG
#define DBG_PRINT(color, ...)\
{\
	if(debug_level_set <= DBG_LV_NORMAL)\
	{\
		int len;\
		if(color != NULL)\
		{\
			len = snprintf(msg_buf, sizeof(msg_buf), "[D]%s, %d:\t%s", except_dirpath_str(__FILE__), (int)__LINE__, (char*)color);\
			len += snprintf(&msg_buf[len], (sizeof(msg_buf)/2), __VA_ARGS__);\
			snprintf(&msg_buf[len], sizeof(msg_buf), "%s\r\n",TT_C_BLACK);\
			osThreadId_t id = osThreadGetId();\
			if(id == _IoTaskHandle) uart_debugPrintf(msg_buf);\
			else IoTask_uartprint_messageput(msg_buf);\
		}\
	}\
	else osDelay(1);\
}
#else
#define DBG_PRINT(color, ...) do { UNUSED(color); } while (0)
#endif

#define BLE_PRINT(...)\
{\
	do\
	{\
		if(BLETask_connect_status_get()) \
		{\
			snprintf(msg_buf, sizeof(msg_buf),  __VA_ARGS__);\
			BLETask_send_messageput((uint8_t*)msg_buf,strnlen_s(msg_buf));\
		}\
	}\
	while(0);\
}

#define FATAL_PRINT(...)\
{\
	if(debug_level_set <= DBG_LV_FATAL)\
	{\
		do\
		{\
			int len;\
			len = snprintf(msg_buf, sizeof(msg_buf), "%sFATAL:",TT_C_RED);\
			len += snprintf(&msg_buf[len], (sizeof(msg_buf)/2), __VA_ARGS__);\
			snprintf(&msg_buf[len], sizeof(msg_buf), "%s\r\n",TT_C_BLACK);\
			osThreadId_t id = osThreadGetId();\
			if(id == _IoTaskHandle) uart_debugPrintf(msg_buf);\
			else IoTask_uartprint_messageput(msg_buf);\
			if(BLETask_connect_status_get())  BLETask_send_messageput((uint8_t*)msg_buf,strnlen_s(msg_buf));\
		}\
		while(0);\
	}\
	else osDelay(1);\
}

#define SCH_PRINT(...)\
{\
	if(debug_level_set <= DBG_LV_EVT)\
	{\
		do\
		{\
			int len;\
			len = snprintf(msg_buf, sizeof(msg_buf), "%sSCH:",TT_C_YELLOW);\
			len += snprintf(&msg_buf[len], (sizeof(msg_buf)/2), __VA_ARGS__);\
			snprintf(&msg_buf[len], sizeof(msg_buf), "%s\r\n",TT_C_BLACK);\
			osThreadId_t id = osThreadGetId();\
			if(id == _IoTaskHandle) uart_debugPrintf(msg_buf);\
			else IoTask_uartprint_messageput(msg_buf);\
			if(BLETask_connect_status_get())  BLETask_send_messageput((uint8_t*)msg_buf,strnlen_s(msg_buf));\
		}\
		while(0);\
	}\
	else osDelay(1);\
}

#define CLI_PRINT(...)\
{\
	if(debug_level_set <= DBG_LV_CLI)\
	{\
		do\
		{\
			snprintf(msg_buf, sizeof(msg_buf),  __VA_ARGS__);\
			osThreadId_t id = osThreadGetId();\
			if(id == _IoTaskHandle) uart_debugPrintf(msg_buf);\
			else IoTask_uartprint_messageput(msg_buf);\
			if(BLETask_connect_status_get())  BLETask_send_messageput((uint8_t*)msg_buf,strnlen_s(msg_buf));\
			if(SiTask_socket_ota_status_get()) SiTask_socket_ota_send((uint8_t*)msg_buf,strnlen_s(msg_buf), CM2SM_NONE);\
		}\
		while(0);\
	}\
	else osDelay(1);\
}

#define NET_PRINT(color, ...)\
{\
	int len;\
	if((debug_level_set <= DBG_LV_INFO) || (debug_level_set == DBG_LV_ATCMD))\
	{\
		do\
		{\
			len = snprintf(msg_buf, sizeof(msg_buf), "%s", color);\
			len += snprintf(&msg_buf[len], (sizeof(msg_buf)/2), __VA_ARGS__);\
			snprintf(&msg_buf[len], sizeof(msg_buf), "%s\r\n",TT_C_BLACK);\
			IoTask_uartprint_messageput(msg_buf);\
			if(BLETask_connect_status_get())  BLETask_send_messageput((uint8_t*)msg_buf,strnlen_s(msg_buf));\
		}\
		while(0);\
	}\
	else osDelay(1);\
}

#define HEX_PRINT(ptr, len)\
{\
	if(debug_level_set <= DBG_LV_NORMAL)\
	{\
		do\
		{\
				osThreadId_t id = osThreadGetId();\
				if(id == _IoTaskHandle) uart_hexPrintf(ptr, len);\
				else IoTask_uart_hex_messageput(ptr, len);\
		}\
		while(0);\
	}\
	else osDelay(1);\
}


#define EVT_PRINT(...)\
{\
	if(debug_level_set <= DBG_LV_EVT)\
	{\
		do\
		{\
			int len;\
			len = snprintf(msg_buf, sizeof(msg_buf), "%sEVT:",TT_C_CYAN);\
			len += snprintf(&msg_buf[len], (sizeof(msg_buf)/2), __VA_ARGS__);\
			snprintf(&msg_buf[len], sizeof(msg_buf), "%s\r\n",TT_C_BLACK);\
			osThreadId_t id = osThreadGetId();\
			if(id == _IoTaskHandle) uart_debugPrintf(msg_buf);\
			else IoTask_uartprint_messageput(msg_buf);\
			if(BLETask_connect_status_get())  BLETask_send_messageput((uint8_t*)msg_buf,strnlen_s(msg_buf));\
		}\
		while(0);\
	}\
	else osDelay(1);\
}
#define PIN_PRINT(...)\
{\
	if(debug_level_set <= DBG_LV_DISABLE)\
	{\
		do\
		{\
			snprintf(msg_buf, sizeof(msg_buf),  __VA_ARGS__);\
			osThreadId_t id = osThreadGetId();\
			if(id == _IoTaskHandle) uart_debugPrintf(msg_buf);\
			else IoTask_uartprint_messageput(msg_buf);\
			if(BLETask_connect_status_get())  BLETask_send_messageput((uint8_t*)msg_buf,strnlen_s(msg_buf));\
		}\
		while(0);\
	}\
	else osDelay(1);\
}
#define UART_PRINT(...)\
{\
	if(debug_level_set <= DBG_LV_MAX)\
	{\
		do\
		{\
			snprintf(msg_buf, sizeof(msg_buf),  __VA_ARGS__);\
			osThreadId_t id = osThreadGetId();\
			if(id == _IoTaskHandle) uart_debugPrintf(msg_buf);\
			else IoTask_uartprint_messageput(msg_buf);\
		}\
		while(0);\
	}\
	else osDelay(1);\
}
#define HARDFAULT_UART_PRINT(...)\
{\
	do\
	{\
		snprintf(msg_buf, sizeof(msg_buf),  __VA_ARGS__);\
		uart_debugPrintf(msg_buf);\
	}\
	while(0);\
}
#define ENABLE_LGUPLUS_TEST_DEBUG 0 
#if ENABLE_LGUPLUS_TEST_DEBUG 
#define LGUPLUS_TEST_PRINT(...)\
{\
	if(debug_level_set <= DBG_LV_EVT)\
	{\
		do\
		{\
			int len;\
			len = snprintf(msg_buf, sizeof(msg_buf), "%sTEST_EVT:",TT_C_MAGENTA);\
			len += snprintf(&msg_buf[len], (sizeof(msg_buf)/2), __VA_ARGS__);\
			snprintf(&msg_buf[len], sizeof(msg_buf), "%s\r\n",TT_C_BLACK);\
			osThreadId_t id = osThreadGetId();\
			if(id == _IoTaskHandle) uart_debugPrintf(msg_buf);\
			else IoTask_uartprint_messageput(msg_buf);\
			if(BLETask_connect_status_get())  BLETask_send_messageput((uint8_t*)msg_buf,strnlen_s(msg_buf));\
		}\
		while(0);\
	}\
	else osDelay(1);\
}
#else
#define LGUPLUS_TEST_PRINT(...) do { } while (0)
#endif /* ENABLE_LGUPLUS_TEST_DEBUG */

#define SENS_PRINT CLI_PRINT
#else
#define DBG_PRINT teraterm_debugPrintf
#endif /* DEBUG_FREE_RTOS_USE */

#define IO_LED_BLINK_TIMER_MS 500
#define IO_LED_TIMER_FOREVER_MS 0xFFFFFFFF
/*===========================================================================

								T Y P E   D E F

===========================================================================*/
typedef bool (*resp_func_type)(char *recvdata, char* inout);		// cb function
typedef bool (*evt_resp_func_type)(char* recvdata, char* inout);		// cb function

typedef enum
{
	/* LED1:파랑, LED2:빨강 LED12:보라 */
	IO_LED12_ALTERNATE_BLINK,
	IO_LED12_CTRL_BLINK,
	IO_LED1_CTRL_BLINK,
	IO_LED2_CTRL_BLINK,	

	IO_LED12_CTRL_ON,
	IO_LED1_CTRL_ON,
	IO_LED2_CTRL_ON, 


	IO_LED12_CTRL_OFF,

	IO_LED_CTRL_MAX
}io_led_ctrl_def;

typedef enum
{
	IO_UART_RX_ASCII,
	IO_UART_RX_HEX,

	IO_UART_RX_MAX
}io_uart_rx_def;
typedef enum
{
	IO_UART_TX_ASCII,
	IO_UART_TX_HEX,

	IO_UART_TX_MAX
}io_uart_tx_def;
typedef enum {
	IO_NONE_F,
	IO_PRIORITY_TEST_E,

	IO_TIMER_TIMEOUT_E,
	IO_LED_TIMER_TIMEOUT_E,
	IO_ADC_TIMER_TIMEOUT_E,
	IO_UART_PIN_MODE_E,
	IO_THREAD_INIT_F,		/* initialize thread cmd */
	IO_LED_CTLR_F,       /* LED */
	IO_BATTERY_READ_F, 	/* BATTERY */
	IO_UARTPRINT_F,			// Display string via UART
	IO_UARTHEX_F,			// hex
	IO_TIMER_F,			/* default Timer event */
	IO_PWR_CTLR_F,       /* 전원 컨트롤 */
	IO_IDLE_RECV_F,
	IO_RECV_F,
	IO_MAX_F
} io_name_type;
typedef struct {
	io_name_type              cmd;
	osThreadId_t id;
} io_hdr_type;
typedef struct {
	io_hdr_type	hdr;
	char				msg[MAX_RECV_DEBUGMSG_LEN]; 	// maybe needs 2 times margin for format changing in sprintf
	uint16_t len;
} io_msgdebug_type;
typedef struct {
	io_hdr_type              hdr;
	uint8_t						data[8];
	uint8_t* ptr;
	uint32_t cnt;
} io_common_type;

typedef struct {
	io_hdr_type              hdr;
	io_led_ctrl_def 		ctrl;
	uint32_t 				delay_ms;
	uint32_t 				timeout_ms;
} io_led_type;

typedef union io_cmd_u {
	io_hdr_type              hdr;
	io_common_type	common;
	io_msgdebug_type dbg;
	io_led_type led;

} io_cmd_type;

/*===========================================================================

								Local Variable

===========================================================================*/

/*===========================================================================

								Variable

===========================================================================*/
extern ADC_HandleTypeDef hadc1;
/*===========================================================================

								Local Func.

===========================================================================*/
void io_idle_timer_cb(void *argument);
void IoTaskTimerCb(void *argument);
void IoTask(void *argument);
void io_led_timer_cb(void *argument);
void io_adc_timer_cb(void *argument);
/*===========================================================================

								Shared Func.

===========================================================================*/
extern void uart_hexPrintf(uint8_t* ptr, uint16_t len);
extern void uart_debugPrintf(char* ptr);
extern void IoTask_uartprint_messageput(char* ptr);
extern void IoTask_uart_hex_messageput(uint8_t* ptr, uint16_t len);
extern void messageput_io_common(io_name_type name, bool isr_used);
extern uint16_t battery_percent_get(void);
extern void state_led1(bool on);
extern void state_led2(bool on);
extern void IoTask_uart_rx_mode_set(io_uart_rx_def mode);
extern void IoTask_uart_tx_mode_set(io_uart_tx_def mode);
extern void io_led_timer_start(io_led_ctrl_def ctrl, uint32_t delay_ms, uint32_t timeout);
extern void io_led_timer_stop(void);
extern void io_adc_timer_start(uint32_t timeout);
extern void messageput_io_led_ctrl(io_led_ctrl_def ctrl, uint32_t delay_ms, uint32_t timeout_ms);
extern void MX_ADC1_Init(void);
#endif /* TASK_INC_IOTASK_H_ */

