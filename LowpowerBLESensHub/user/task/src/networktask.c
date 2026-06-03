/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*

							networktask.c

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

    Created on: 2024. 2. 20.
    Author: songkw
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/
#include "user_common.h"
/*===========================================================================

								M A C R O

===========================================================================*/
#define NETWORKTASK_FLAG 0x00000009U
#define NETWORK_MESSAGE_Q_BUFF_SIZE_MAX 5
/*===========================================================================

								T Y P E   D E F

===========================================================================*/
/*===========================================================================

								Local Variable

===========================================================================*/
static uint8_t retry_cnt = 0;
static int prev_cmd = 0;
static 	modem_used_type modem_type = NODEM_TYPE_BC95;
static uint16_t recv_len = 0;
static bool network_init_status;

uint8_t bug_test_cnt,bug_test_cnt1;

bool rf_test_set;
uint8_t rf_test_state;
/*===========================================================================

								Variable

===========================================================================*/
uint8_t network_dma_uart_buf[US1_RX_BUF_SIZE_MAX];
nw_state_var_type net;
/*===========================================================================

								callback Func.

===========================================================================*/
/*===========================================================================
FUNCTION NetworkTimerCb

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void NetworkTimerCb(void *argument)
{
  /* USER CODE BEGIN NetworkTimerCb */
	NetworkTask_common_messageput(NETWORK_TIMER_F);
  /* USER CODE END NetworkTimerCb */
}
/*===========================================================================

								Local Func.

===========================================================================*/
/*===========================================================================
FUNCTION sensor_idle_timer_cb

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void network_idle_timer_cb(void *argument)
{
	messageput_network_common(NETWORK_RECV_F, false);
	////NETWORK_MSG_DEBUG("idle_timer_timeout\r\n", MSG_NONE, MSG_NONE, MSG_NONE);
}

/*===========================================================================
FUNCTION network_resendcmd_cb

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void network_resendcmd_cb  (void *argument)
{
	messageput_network_common(NETWORK_SET_CMD_E, false);
	net.modem_resp.check_func = NULL;
	bug_test_cnt1++;
}
/*===========================================================================
FUNCTION network_rsp_timeout_cb

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void network_rsp_timeout_cb  (void *argument)
{
	messageput_network_common(NETWORK_CMD_RSP_TIMEOUT_E, false);
	net.modem_resp.check_func = NULL;
	bug_test_cnt++;
	// DBG_PRINT(TT_C_GREEN,"NETWORK_CMD_RSP_TIMEOUT_E:%d",bug_test_cnt);
}
/*===========================================================================
FUNCTION network_rsp_timeout_cb

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void network_timer_modem_fota_cb(void *argument)
{
}
/*===========================================================================
FUNCTION bc95_event_check

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool bc95_event_check(char* recvdata, char* inout)
{
	char* ptr = NULL;
	// char buf[16]={0,};
	uint8_t modem_argc = 0;
	char **argv;
	if ((ptr = nextptr_strstr(recvdata, BC95_NSONMI)) != NULL)
	{
		/* +NSONMI:1,4*/
		modem_resp_parsing(":\r\n", (char*)ptr, &modem_argc, &argv, NULL, 0);
		if(inout != NULL)
		{
			// DBG_PRINT(TT_C_MAGENTA,"socket_nsomi_recv:%s",argv[0]);
			/* read receive server data */
			if(modem_argc >=1)
			{
				messageput_network_cmd_reqeust(NETWORK_SERVER_SOCKET_DATA_RECV_WAIT_F,argv[0],NULL);
			}
		}
	}
	else
	if (strstr(recvdata, BC95_NSOCLI))
	{
		//teraterm_debugPrintf(DBG_LV_NORMAL,__FILE__,__LINE__,NULL,"BC95_NSOCLI!!!");//,MSG_NONE,MSG_NONE,MSG_NONE);
		messageput_network_cmd_reqeust(NETWORK_SERVER_SOCKET_CLOSE_E,NULL,NULL);
	}
	else
	if ((ptr = nextptr_strstr(recvdata, BC95_QCOTA)) != NULL)
	{
		/* 
		+QCOTA: 0 -> OTA inprogressing 
		+QCOTA: 4 -> OTA complete
		*/
		modem_resp_parsing(" :\r\n", (char*)ptr, &modem_argc, &argv, NULL, 0);
		if(modem_argc >=1)
		{
			uint8_t ota_number = (uint8_t)argv[0][0] - '0';
			if(ota_number == 0)
			{
				/* 개통 진행 중. */
				MainTask_led_status_ctrl_messageput(MLSC_NET_OTA_USIM_PROVISIONING_F);
			}
		}
		messageput_network_cmd_reqeust(NETWORK_SERVER_SOCKET_CLOSE_E,NULL,NULL);
	}
	else
	if ((nextptr_strstr(recvdata, BC95_QLWEVTIND)) != NULL)
	{
		/* +QLWEVTIND: 수신 확인 */
		messageput_network_cmd_reqeust(NETWORK_WAIT_MSG_E,NULL,NULL);
		memcpy(inout, recvdata, strnlen_s(recvdata));
		// EVT_PRINT("QLWEVTIND msg:%s",recvdata);
	}
	else
	if ((nextptr_strstr(recvdata, BC95_DFOTA_MSG)) != NULL)
	{
		/* FIRMWARE 수신 확인 */
		messageput_network_cmd_reqeust(NETWORK_WAIT_MSG_E,NULL,NULL);
		memcpy(inout, recvdata, strnlen_s(recvdata));
	}
	else
	if ((nextptr_strstr(recvdata, BC95_PIN_ENABLE)) != NULL)
	{
		/* +NUSIM: PIN REQUIRED 수신 확인 */
		MainTask_pin_check_messageput(NULL, PIN_CP_RES_PIN_REQUIRED, 0);
		/* 디버그 메시지 비활성화 */
		// NET_PRINT(TT_C_MAGENTA,"PIN ENABLE!!!");
	}
	else
	if ((nextptr_strstr(recvdata, BC95_PUK_REQUIRED)) != NULL)
	{
		/* +NUSIM: PIN REQUIRED 수신 확인 */
		MainTask_pin_check_messageput(NULL, PIN_CP_RES_PIN_BLOCKED, 0);
		/* 디버그 메시지 비활성화 */
		// NET_PRINT(TT_C_MAGENTA,"PIN BLOCK!!!");
	}	
	else
	if ((nextptr_strstr(recvdata, BC95_PUK_BLOCK)) != NULL)
	{
		/* +NUSIM: PIN REQUIRED 수신 확인 */
		MainTask_pin_check_messageput(NULL, PIN_CP_RES_PUK_BLOCKED, 0);
		/* 디버그 메시지 비활성화 */
		// NET_PRINT(TT_C_MAGENTA,"PUK BLOCK!!!");
	}	
	else
	if ((nextptr_strstr(recvdata, BC95_NPIN)) != NULL)
	{
		if(net.pin_enabled)
		{
			messageput_network_cmd_reqeust(NETWORK_PIN_CHECK_RESULT_F,NULL,NULL);
			memcpy(inout, recvdata, strnlen_s(recvdata));
		}
	}
	else
	if ((nextptr_strstr(recvdata, BC95_CMD_ANSWER_ERROR)) != NULL)
	{
		if(net.pin_enabled)
		{
			messageput_network_cmd_reqeust(NETWORK_PIN_CHECK_RESULT_F,NULL,NULL);
			memcpy(inout, recvdata, strnlen_s(recvdata));
		}
	}
	else
	if ((nextptr_strstr(recvdata, "+CEREG:0")) != NULL)
	{
		network_disable_status_set(true);
	}								
	return true;
}
/*===========================================================================
FUNCTION rak3172_event_check

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool rak3172_event_check(char* recvdata, char* inout)
{
	char* ptr = NULL;
	uint8_t modem_argc = 0;
	char **argv;
	if ((ptr = nextptr_strstr(recvdata, RAK3172_EVT_RX)) != NULL)
	{	
		modem_resp_parsing(":\r\n", (char*)ptr, &modem_argc, &argv, NULL, 0);		
		// DBG_PRINT(TT_C_BLACK,"rak3172_event_check:%s, rx cnt:%d",argv[5],modem_argc);
		/* read receive server data */
		if(modem_argc >=6)
		{
			if(inout != NULL)
			{
				/* 이벤트콜백함수는 두번째로 파싱해서 데이터를 저장하기때문에 기존에 있는 데이터를 덮어 씌울 수 있음. */
				safe_strncpy(inout, argv[5]);
				messageput_network_cmd_reqeust(NETWORK_LORAWAN_DATA_RECV_CB_E,NULL,NULL);
			}
			
		}
	}
	// else if ((ptr = nextptr_strstr(recvdata, RAK3172_EVT_LINK_CHECK)) != NULL)
	// {
	// 	modem_resp_parsing(":,\r\n", (char*)ptr, &modem_argc, &argv, NULL, 0);		
	// 	if(modem_argc >=5)
	// 	{
	// 		if(inout != NULL)
	// 		{
	// 			/* 보낼필요없이 첫번째 파라메터가 0이 아닐 경우에는 다시 조인하도록 설정 함. */
	// 			net.lora_join = false;
	// 			DBG_PRINT(TT_C_MAGENTA,"linkcheck->cnt:%d,para:%s,%s,%s,%s,%s,%s",modem_argc,argv[0],argv[1],argv[2],argv[3],argv[4]);
	// 		}
			
	// 	}
	// }
	return true;
}
/*===========================================================================
FUNCTION network_timer_modem_fota_start

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void network_timer_modem_fota_start(uint32_t timeout)
{
	osStatus_t status;
	status = osTimerStart(network_timer_modem_fota_Handle, timeout);       // start timer
	if (status != osOK)
	{
		// Timer could not be started
		FreeRTOS_exceptionCb();
	}
}
/*===========================================================================
FUNCTION network_timer_modem_fota_stop

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void network_timer_modem_fota_stop(uint32_t timeout)
{
	osStatus_t status;
	status = osTimerStop(network_timer_modem_fota_Handle);       // start timer
	if (status != osOK)
	{
		// Timer could not be started
		FreeRTOS_exceptionCb();
	}
}
/*===========================================================================
FUNCTION pin_check_process

DESCRIPTION
실제 커맨드 처리하는 함수
data1 : PIN1 or PUK
data2 : PIN2 
DEPENDENCIES


SIDE EFFECTS

===========================================================================*/
bool pin_check_process(pin_check_process_def state, char* data1, char* data2)
{
	bool status = false;
#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT)
	char attach_msg[32] = {0,};
	/* si, network task가 일하고 있는 지 확인하고, 일하고 있으면 스킵 처리하고 BUSY 메시지 전달함. */
	// if(get_siTask_working_status() || net.stmachine_run)
	// {
	// 	PIN_PRINT("BUSY\r\n");
	// }
	// else
	switch(state)
	{
		case PIN_CP_VERIFY:
		{
			/* PIN 입력 - AT+NPIN=0,0000 */
			snprintf(attach_msg,32,"0,%s",data1);
		}
		break;
		case PIN_CP_CHANGE:
		{
			/* PIN1, PIN2 입력 */
			/* 
				AT+NPIN=1,0000,
				ERROR
				AT+NPIN=1,0000,1234
				OK
				+NPIN: OK				
				*/
			snprintf(attach_msg,32,"1,%s,%s",data1,data2);
		}
		break;
		case PIN_CP_ENABLE:
		{
			/* 활성화에 성공하였다면 모뎀 리셋한번 해줘야 함, "AT+CPIN?"으로 상태값을 읽을 경우 리셋해야만 상태가 바뀜 */

			/* PIN 입력 */
			/* 
				AT+NPIN=2,0000
				OK
				+NPIN: PIN already enabled		

				AT+NPIN=2,0000
				OK
				+NPIN: OK
				*/		
			snprintf(attach_msg,32,"2,%s",data1);		
		}
		break;
		case PIN_CP_DISABLE:
		{
			/* 비활성화 할때는 리셋 필요 없음 */

			/* PIN 입력 */

			/* 
				AT+NPIN=3,0000
				OK
				+NPIN: OK

				AT+NPIN=3,0000
				OK
				+NPIN: ERROR PIN disabled				
				*/
			snprintf(attach_msg,32,"3,%s",data1);
		}
		break;
		case PIN_CP_UNBLOCK:
		{
			/* PUK, 신규PIN 입력  */
			/* 
				AT+NPIN=4,23211001,0000
				OK
				+NPIN: ERROR wrong PUK (9)

				AT+NPIN=4,23211001,0000
				OK
				+NPIN: ERROR wrong PUK (8)

				AT+NPIN=4,23211000,0000
				OK
				+NPIN: OK
				*/
			snprintf(attach_msg,32,"4,%s,%s",data1,data2);
			/* Detach를 풀어주기 위해서는 강제 하드웨어 리셋 해야 함. */
			network_modem_rst();
			osDelay(3000);
			network_uart_init();	
		}
		break;
		case PIN_CP_RESET:
		{
			send_at_cmd(NETWORK_PIN_CHECK_F, MODEM_CMD_BC95_NRB, AT_DIR_NORMAL, NULL, NULL);
		}
		break;
		case PIN_CP_ATTACH:
		{
			send_at_cmd(NETWORK_PIN_CHECK_F, MODEM_CMD_BC95_CFUN, AT_DIR_WRITE, "1", NULL);
		}
		break;
		default:
		break;	
	}

	if((state != PIN_CP_RESET) && (state != PIN_CP_ATTACH))
	{
		status = send_at_cmd(NETWORK_PIN_CHECK_F, MODEM_CMD_BC95_NPIN, AT_DIR_WRITE, attach_msg, NULL);
	}

#elif (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172)
#endif
	return status;
}
/*===========================================================================

								Shared Func.

===========================================================================*/
/*===========================================================================
FUNCTION network_modem_reset_flag_set

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void network_modem_reset_flag_set(bool flag)
{
	net.modem_reset = flag;
}
/*===========================================================================
FUNCTION network_modem_reset_flag_set

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool network_modem_reset_flag_get(void)
{
	return net.modem_reset;
}
/*===========================================================================
FUNCTION network_idle_timer_start

DESCRIPTION

DEPENDENCIES0

SIDE EFFECTS

===========================================================================*/
void network_idle_timer_start(uint32_t timeout)
{
	osStatus_t status;
	status = osTimerStart(network_idle_timer_Handle, timeout);       // start timer
	if (status != osOK)
	{
		// Timer could not be started
		FreeRTOS_exceptionCb();
	}
}
/*===========================================================================
FUNCTION messageput_network_common

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void messageput_network_common(network_name_type name, bool isr_used)
{
	network_cmd_type msg = {0,};
	msg.hdr.cmd = name;
	/* Send message */
	if(isr_used)
	{
		osMessageQueuePut(Network_MsgQueueHandle, &msg, 0, 0);
	}
	else
	{
		osMessageQueuePut(Network_MsgQueueHandle, &msg, 0, osWaitForever);
	}
}
/*===========================================================================
FUNCTION messageput_network_cmd_reqeust

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void messageput_network_cmd_reqeust(network_name_type name, char* attach_msg, char* compare_msg)
{
	network_cmd_type msg;
	msg.hdr.cmd = name;

	memset(net.compare_msg,0,sizeof(net.compare_msg));
	if(attach_msg != NULL)
	{
		safe_strncpy(net.attach_buff,attach_msg);
	}
	if(compare_msg != NULL)
	{
		safe_strncpy(net.compare_msg,compare_msg);
	}
	/* Send message */
	osMessageQueuePut(Network_MsgQueueHandle, &msg, 0, osWaitForever);
}
/*===========================================================================
FUNCTION modem_cmd_delay_timer_stop

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void modem_cmd_delay_timer_stop(void)
{
	osStatus_t status;
	status = osTimerStop(network_resendcmd_Handle);       // start timer
	if((status != osOK) && (status != osErrorResource))
	{
		// Timer could not be started
		FreeRTOS_exceptionCb();
	}
}

/*===========================================================================
FUNCTION modem_cmd_delay_retry

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool modem_cmd_delay_retry(int cmd,uint32_t ms, uint32_t max_retry_cnt)
{
	at_rsp_timer_stop();	// No response set timer stop

	if(prev_cmd != cmd)
	{
		prev_cmd = cmd;
		retry_cnt = 0;
	}
	retry_cnt++;

	if(retry_cnt > max_retry_cnt)	return false;

	osStatus_t status;
	status = osTimerStart(network_resendcmd_Handle, ms);       // start timer
	if (status != osOK)
	{
		// Timer could not be started
		FreeRTOS_exceptionCb();
		return false;
	}
	//teraterm_debugPrintf(DBG_LV_NORMAL,__FILE__,__LINE__,NULL,"TIMER START : id_timer_networkresend [%d]ms",ms);
	// DBG_PRINT(TT_C_BLACK,"TIMER START : id_timer_networkresend [%d]ms",(int)ms);
	return true;
}
/*===========================================================================
FUNCTION set_rsp_timer

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void set_rsp_timer(uint32_t ms)
{
	osStatus_t status;
	status = osTimerStart(network_rsp_timeout_Handle, ms);
	if (status != osOK)
	{
		FreeRTOS_exceptionCb();
	}
}
/*===========================================================================
FUNCTION at_rsp_timer_stop

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void at_rsp_timer_stop(void)
{
	osStatus_t status;
	status = osTimerStop(network_rsp_timeout_Handle);       // start timer
	if((status != osOK) && (status != osErrorResource))
	{
		// Timer could not be started
		FreeRTOS_exceptionCb();
	}
}

/*===========================================================================
FUNCTION network_state_timer_stop

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void network_state_timer_stop(void)
{
	modem_cmd_delay_timer_stop();
	at_rsp_timer_stop();
}

/*===========================================================================
FUNCTION get_modem_type

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
modem_used_type get_modem_type(void)
{
	modem_used_type type;
	type = modem_type;

	return type;
}
/*===========================================================================
FUNCTION set_modem_event_cb

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void set_modem_event_cb(modem_used_type type)
{
	modem_used_type modem_type;

	modem_type = type;
	switch(modem_type)
	{
		case NODEM_TYPE_BC95:
		{
			#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT)
			net.event_cb_func = bc95_event_check;
			#endif /* (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT) */				
		}
			break;
		case NODEM_TYPE_RAK3172:
		{
			#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172)
			net.event_cb_func = rak3172_event_check;
			#endif /* (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172) */	
		}
			break;
		default:
		break;
	}
}
/*===========================================================================
FUNCTION response_for_SI_req

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void response_for_SI_req(uint8_t* ptr, int len, network_name_type cmd, network_process_result result)
{
	if(ptr == NULL)
	{
		return;
	}
	si_cmd_type mptr;
	mptr.hdr.cmd = SI_RESPONSE_FROM_NETWORK_F;
	mptr.si.resp_ptr = ptr;
	memcpy(mptr.si.resp_buffer, ptr, len);
	mptr.si.resp_len = len;
	mptr.si.net_cmd = cmd;
	mptr.si.result = result;
	osMessageQueuePut(Si_MsgQueueHandle, &mptr, 0, osWaitForever);
	memset(ptr, 0, len);
	//int temp_cmd = result;
	switch(result)
	{
		case NETWORK_PROCESS_OK:			// Results Successful for Requested Command
			//teraterm_debugPrintf(DBG_LV_NORMAL,__FILE__,__LINE__,NULL,"Report to SI (cmd=%d, result=OK)", cmd);
			break;

		case NETWORK_PROCESS_FAIL:		// Results Failure for Requested Command
			// teraterm_debugPrintf(DBG_LV_NORMAL,__FILE__,__LINE__,NULL,"Report to SI (cmd=%d, result=FAIL)", temp_cmd);
			break;

		case NETWORK_PROCESS_BUSY:		// Can't not process for Requested Command, because busy (other processing now)
			// teraterm_debugPrintf(DBG_LV_NORMAL,__FILE__,__LINE__,NULL,"Report to SI (cmd=%d, result=BUSY)", temp_cmd);
			break;

		case NETWORK_PROCESS_WAIT:		// Requires time for Requested Command, Network send the result again soon.
			// teraterm_debugPrintf(DBG_LV_NORMAL,__FILE__,__LINE__,NULL,"Report to SI (cmd=%d, result=WAIT)", temp_cmd);
			break;

		case NETWORK_PROCESS_INVALID:	// Can't not process for Requested Command, because invalid state
			// teraterm_debugPrintf(DBG_LV_NORMAL,__FILE__,__LINE__,NULL,"Report to SI (cmd=%d, result=INVALID)", temp_cmd);
			break;

		default:
			// teraterm_debugPrintf(DBG_LV_NORMAL,__FILE__,__LINE__,NULL,"Report to SI (cmd=%d, Known Result)", temp_cmd);
			break;
	}

}
/*===========================================================================
FUNCTION value2hexastring

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
char value2hexastring(uint8_t value)
{
	value &= 0xF;

	if(value <= 9) //if((value>=0)&&(value<=9))
	{
		return (value+'0');
	}
	else /* 10~15 */
	{
		return (value+'A'-10);
	}
}
/*===========================================================================
FUNCTION hexastring2value

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
uint8_t hexastring2value(char hexa_str)
{
	if((hexa_str>='0')&&(hexa_str<='9'))
	{
		return (hexa_str-'0');
	}
	else if((hexa_str>='A')&&(hexa_str<='F'))
	{
		return (hexa_str-'A'+10);
	}
	else if((hexa_str>='a')&&(hexa_str<='f'))
	{
		return (hexa_str-'a'+10);
	}
	else
	{
		/* Case ERROR!!!! */
		return 0;
	}
}
/*===========================================================================
FUNCTION bin2ascii

DESCRIPTION
	핵사값을 핵사스트링으로 변환 
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
uint32_t bin2ascii(uint8_t *src_ptr, char *dest_ptr, uint16_t length)
{
	int idx;

	for(idx=0; idx < length ; idx++)
	{
		dest_ptr[idx*2]	= value2hexastring((src_ptr[idx]>>4) & 0x0F);
		dest_ptr[idx*2+1]= value2hexastring(src_ptr[idx] & 0x0F);
	}
	dest_ptr[idx*2] = 0x00;
	return (idx*2);
}
/*===========================================================================
FUNCTION ascii2bin

DESCRIPTION
	핵사스트링을 핵사값으로 변환 
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
uint32_t ascii2bin(char *src_ptr, uint8_t *dest_ptr)
{
	int length = strnlen_s(src_ptr);
	int idx,idx_dest;

	for(idx=0,idx_dest=0; idx < length ; idx+=2,idx_dest++)
	{
		dest_ptr[idx_dest] = (hexastring2value(src_ptr[idx])<<4) | (hexastring2value(src_ptr[idx+1])&0x0F);
	}
	return idx_dest;
}
/*===========================================================================
FUNCTION BSWAP_U16

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS
===========================================================================*/
uint16_t BSWAP_U16(uint16_t in)
{
	uint16_t ret = 0;
	ret = ((in & 0x00FF) << 8) | ((in & 0xFF00) >> 8);
	return ret;
}
/*===========================================================================
FUNCTION BSWAP_U32

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS
===========================================================================*/
uint32_t BSWAP_U32(uint32_t in)
{
	uint32_t ret = 0;
	ret = ((in & 0x00FF0000) >> 8) | ((in & 0x0000FF00) << 8) | ((in & 0xFF000000) >> 24) | ((in & 0x000000FF) << 24);
	return ret;
}
/*===========================================================================
FUNCTION BSWAP_U64

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS
64비트는 포인터 쓰면 안됨.. hardfault 발생 함.
이유는 포인터가 4바이트여서 메모리 침범때문에 그런 듯.
전역변수로 크게 잡으면 문제 되진 않겠지만 지역변수여서 난리 나는듯..
===========================================================================*/
uint64_t BSWAP_U64(uint64_t inout)
{
	uint64_t ret = 0;
	uint64_t backup = inout;
	//0x12 34 56 78 12 34 56 78   -> 0x 78 56 34 12 78 56 34 12
	ret |= ((backup & 0x000000FF00000000) >> 8);  // 0x 00 00 00 [78] 00 00 00 00 -> 0x 00 00 00 00 [78] 00 00 00
	ret |= ((backup & 0x00000000FF000000) << 8);  // 0x 00 00 00 00 [12] 00 00 00 -> 0x 00 00 00 [12] 00 00 00 00
	ret |= ((backup & 0x0000FF0000000000) >> 24); // 0x 00 00 [56] 00 00 00 00 00 -> 0x 00 00 00 00 00 [56] 00 00
	ret |= ((backup & 0x0000000000FF0000) << 24); // 0x 00 00 00 00 00 [34] 00 00 -> 0x 00 00 [34] 00 00 00 00 00
	ret |= ((backup & 0x00FF000000000000) >> 40); // 0x 00 [34] 00 00 00 00 00 00 -> 0x 00 00 00 00 00 00 [34] 00
	ret |= ((backup & 0x000000000000FF00) << 40); // 0x 00 00 00 00 00 00 [56] 00 -> 0x 00 [56] 00 00 00 00 00 00
	ret |= ((backup & 0xFF00000000000000) >> 56); // 0x [12] 00 00 00 00 00 00 00 -> 0x 00 00 00 00 00 00 00 [12]
	ret |= ((backup & 0x00000000000000FF) << 56); // 0x 00 00 00 00 00 00 00 [78] -> 0x [78] 00 00 00 00 00 00 00

	return ret;
}
/*===========================================================================
FUNCTION binaryStringToByte

DESCRIPTION
"01000001" 8바이트의 문자열을 0b01000001 이진수로 변경
DEPENDENCIES

SIDE EFFECTS
===========================================================================*/
uint8_t binaryStringToByte(char* binaryString) 
{
    uint8_t result = 0;
    for (int i = 0; i < 8; i++) 
	{
        if (binaryString[i] == '1') 
		{
            result |= (1 << (7 - i));
        }
    }
    return result;
}
/*===========================================================================
FUNCTION system_reset_count_print

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void system_reset_count_print(uint32_t Delay)
{
  uint32_t tickstart = HAL_GetTick();
  uint32_t wait = Delay;
  uint32_t remain_ms = HAL_GetTick() - tickstart;
  uint32_t ms;
	char buf[64];
  /* Add a freq to guarantee minimum wait */
  if (wait < HAL_MAX_DELAY)
  {
    wait += (uint32_t)(uwTickFreq);
  }

  while (remain_ms < wait)
  {
    remain_ms = HAL_GetTick() - tickstart;
    if((remain_ms % 1000) == 0)
    {
		ms = (wait - remain_ms)/1000;
		snprintf(buf, sizeof(buf), "system reset count:%d[sec]\r\n",(int)ms);
		// debugPrintf(buf);
		HAL_Delay(1);// 1000ms -> 1001ms가 될동안 9번 출력하므로 방지하고자 1ms 딜레이 추가함.
    }
  }
}
/*===========================================================================
FUNCTION NetworkTask_init

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void network_modem_rst(void)
{
	/* modem reset */
	#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT)
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	GPIO_InitStruct.Pin = MCU_RF_RST_Pin;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;//GPIO_MODE_INPUT;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	HAL_GPIO_Init(MCU_RF_RST_PORT, &GPIO_InitStruct);
	HAL_GPIO_WritePin(MCU_RF_RST_PORT, MCU_RF_RST_Pin, GPIO_PIN_RESET);
	HAL_Delay(200);
	HAL_GPIO_WritePin(MCU_RF_RST_PORT, MCU_RF_RST_Pin, GPIO_PIN_SET);
	HAL_Delay(200);
	HAL_GPIO_WritePin(MCU_RF_RST_PORT, MCU_RF_RST_Pin, GPIO_PIN_RESET);
	// teraterm_debugPrintf(DBG_LV_INFO,__FILE__,__LINE__,TT_C_BLUE,"NBIoT rst wait 12s");
	//HAL_Delay(12000); // booting time 4.3sec
	// HAL_Delay(5000 + 6000);
	GPIO_InitStruct.Pin = MCU_RF_RST_Pin;
	GPIO_InitStruct.Mode = GPIO_MODE_INPUT;//GPIO_MODE_INPUT;
	GPIO_InitStruct.Pull = GPIO_PULLDOWN;
	HAL_GPIO_Init(MCU_RF_RST_PORT, &GPIO_InitStruct);
	HAL_GPIO_DeInit(MCU_RF_RST_PORT,MCU_RF_RST_Pin);
	// DBG_PRINT(TT_C_BLUE,"NBIoT rst end");
	#elif (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172)
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	GPIO_InitStruct.Pin = MCU_RF_RST_Pin;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;//GPIO_MODE_INPUT;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	HAL_GPIO_Init(MCU_RF_RST_PORT, &GPIO_InitStruct);
	HAL_GPIO_WritePin(MCU_RF_RST_PORT, MCU_RF_RST_Pin, GPIO_PIN_SET);
	HAL_Delay(200);
	HAL_GPIO_WritePin(MCU_RF_RST_PORT, MCU_RF_RST_Pin, GPIO_PIN_RESET);
	HAL_Delay(200);
	HAL_GPIO_WritePin(MCU_RF_RST_PORT, MCU_RF_RST_Pin, GPIO_PIN_SET);
	HAL_Delay(200);
	GPIO_InitStruct.Pin = MCU_RF_RST_Pin;
	GPIO_InitStruct.Mode = GPIO_MODE_INPUT;//GPIO_MODE_INPUT;
	GPIO_InitStruct.Pull = GPIO_PULLDOWN;
	HAL_GPIO_Init(MCU_RF_RST_PORT, &GPIO_InitStruct);
	// HAL_GPIO_DeInit(MCU_RF_RST_PORT,MCU_RF_RST_Pin);
	// teraterm_debugPrintf(DBG_LV_INFO,__FILE__,__LINE__,TT_C_BLUE,"modem reset, boot end");
	#endif
}
/*===========================================================================
FUNCTION network_uart_init

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void network_uart_init(void)
{
	#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT)
	network_goto_sleep();
	HAL_Delay(200);
	user_device_mode_set(UDM_PARKING_NBIOT); 
	uartInit(DEF_USART1,NETWORK_UART_BAUDRATE_NBIOT);
	#elif (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172)
	user_device_mode_set(UDM_PARKING_LORAWAN);
	uartInit(DEF_USART1,NETWORK_UART_BAUDRATE_RAK3172);
	#endif
	network_uart_init_status_set(true);
}
/*===========================================================================
FUNCTION NetworkTask_init

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/

void NetworkTask_init(void)
{
	/* modem type set */
	#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT)
	modem_type = NODEM_TYPE_BC95;
	set_modem_event_cb(modem_type);
	#elif (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172)
	modem_type = NODEM_TYPE_RAK3172;
	set_modem_event_cb(modem_type);
	#endif
	/* modem reset */
	network_idle_timer_set(NETWORK_IDLE_TIMER_TIMEOUT_MS);
	network_modem_rst();
	net.modem_pwr_on = true;
	network_uart_init();
}
/*===========================================================================
FUNCTION network_goto_sleep

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void network_goto_sleep(void)
{
	/* 인터럽트 비활성화 */
	uartdeInit(DEF_USART1);

	#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT)
	/* NB-IoT는 Floating 해야 함 */
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	GPIO_InitStruct.Pin =  USART1_TX_PIN;
	GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
	GPIO_InitStruct.Pull = GPIO_PULLUP;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(USART1_TX_GPIO_Port, &GPIO_InitStruct);

	GPIO_InitStruct.Pin =  USART1_RX_PIN;
	GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(USART1_RX_GPIO_Port, &GPIO_InitStruct);
	#elif (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172)
	/* 풀업 - LoRa RX관련 */
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	GPIO_InitStruct.Pin = USART1_RX_PIN | USART1_TX_PIN;
	GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
	GPIO_InitStruct.Pull = GPIO_PULLUP;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(USART1_RX_GPIO_Port, &GPIO_InitStruct);
	#endif
	network_uart_init_status_set(false);
}
/*===========================================================================
FUNCTION network_wakeup

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void network_wakeup(void)
{
	network_uart_init();
	
	// DBG_PRINT(TT_C_BLACK,"NetworkTask_init, s:%d",(int)network_init_status);
}
/*===========================================================================
FUNCTION network_uart_init_status

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool network_uart_init_status(void)
{
	return network_init_status;
}
/*===========================================================================
FUNCTION network_uart_init_status_set

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void network_uart_init_status_set(bool set)
{
	network_init_status = set;
}
/*===========================================================================
FUNCTION network_idle_timer_set

DESCRIPTION

DEPENDENCIES
SIDE EFFECTS

===========================================================================*/
void network_idle_timer_set(uint32_t ms)
{
	net.idle_timer_ms = ms;
}
/*===========================================================================
FUNCTION network_idle_timer_get

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
uint32_t network_idle_timer_get(void)
{
	return net.idle_timer_ms;
}
/*===========================================================================
FUNCTION NetworkTask_common_messageput

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void NetworkTask_common_messageput(network_name_type cmd)
{
	network_cmd_type msg = {0,};
	msg.hdr.cmd = cmd;
	osMessageQueuePut(Network_MsgQueueHandle, &msg, 0, osWaitForever);
}
/*===========================================================================
FUNCTION network_usim_status

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void network_usim_status(bool* Termination, bool* suspension)
{
	if(Termination != NULL) *Termination = net.usim_Termination;
	if(suspension != NULL) *suspension = net.usim_suspension;
}
/*===========================================================================
FUNCTION NetworkTask_pin_check_messageput

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void NetworkTask_pin_check_messageput(pin_check_process_def req, char* data1, char* data2)
{
	network_cmd_type msg = {0,};
	msg.pin.hdr.cmd = NETWORK_PIN_CHECK_F;
	msg.pin.req = req;

	if(data1 != NULL)
	{
		safe_strncpy(msg.pin.data1, data1);
	}

	if(data2 != NULL)
	{
		safe_strncpy(msg.pin.data2, data2);
	}

	osMessageQueuePut(Network_MsgQueueHandle, &msg, 0, osWaitForever);
}
/*===========================================================================
FUNCTION network_pin_write

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void NetworkTask_pin_write(char* newpin)
{
	si_info_var_type get_si = {0,};
	nv_setting_value_type setval={0,};
	uint32_t setval_size = sizeof(nv_setting_value_type);
	uint32_t addr = FLASH_SETTING_VALUE_START_ADDR;

	if(nv_flash_read(addr, (uint8_t *)&setval, setval_size))
	{
		safe_strncpy(setval.lg.pin_number, newpin);
		if(nv_flash_write(addr, (uint8_t *)&setval, setval_size))
		{
			get_si_info_var(&get_si);
			safe_strncpy(get_si.lg.pin_number, newpin);
			set_si_info_var(get_si);
			UART_PRINT("PIN WRITE:%s\r\n",get_si.lg.pin_number)
		}
		else
		{
			/* PIN WRITE ERROR */
			UART_PRINT("PIN WRITE ERROR\r\n")
		}
	}
}
/*===========================================================================
FUNCTION NetworkTask_atcmd_bypass_messageput

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void NetworkTask_atcmd_bypass_messageput(char* ptr)
{
	network_cmd_type msg = {0,};
	msg.atcmd.hdr.cmd = NETWORK_ATCMD_PYPASS_F;
	if(ptr != NULL)
	{
		strncpy(msg.atcmd.data, ptr, 128);
	}
	osMessageQueuePut(Network_MsgQueueHandle, &msg, 0, osWaitForever);
}
/*===========================================================================
FUNCTION network_disable_status_get


DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool network_disable_status_get(void)
{
	return net.disable_network;
}
/*===========================================================================
FUNCTION network_disable_status_set

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void network_disable_status_set(bool status)
{
	net.disable_network = status;
}
/*===========================================================================
FUNCTION NetworkTask

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void NetworkTask(void *argument)
{
	network_cmd_type msg_ptr = {0,};
	osStatus_t status;
	// NetworkTask_common_messageput(NETWORK_THREAD_INIT_F);
	NetworkTask_init();
	for(;;)
	{
		status = osMessageQueueGet(Network_MsgQueueHandle, &msg_ptr, NULL, osWaitForever);   // wait for message
		if (status == osOK)
		{
			switch (msg_ptr.hdr.cmd)
			{
				case NETWORK_THREAD_INIT_F:
					NetworkTask_init();
					break;
				case NETWORK_ATCMD_PYPASS_F:
				{
					if(msg_ptr.atcmd.data[0] != 0)
					{
						uint16_t len = strnlen_s(msg_ptr.atcmd.data);
						/* 모뎀 종류에 맞춰서 데이터 전송 */
						uart_tx(DEF_USART1, DEF_CP_TTL, (uint8_t*)msg_ptr.atcmd.data, len);
						NET_PRINT(TT_C_BLUE,"modemTx->%s",msg_ptr.atcmd.data);
					}
				}
				break;
				case NETWORK_SEND_F:
					break;
				case NETWORK_IDLE_RECV_F:
					/*timer start*/
					network_idle_timer_start(network_idle_timer_get());
					break;
				case NETWORK_RECV_F:
				{
					memset(network_dma_uart_buf,0,US1_RX_BUF_SIZE_MAX);
					recv_len = 0;
					if(uart_data_process(DEF_USART1, network_dma_uart_buf, &recv_len))
					{
						/* 정상 */
						if(recv_len < MAX_RECV_DEBUGMSG_LEN) 
						{
							NET_PRINT(TT_C_BLUE,"%s",network_dma_uart_buf);
						}
						else
						{
							char diff_buffer[32];
							strncpy(diff_buffer,(char*)network_dma_uart_buf,32);
							NET_PRINT(TT_C_BLUE,"data overflow limit %dbyte, %s\r\n",MAX_RECV_DEBUGMSG_LEN, diff_buffer);
						} 
						/* 모뎀에서 받은 메시지 확인하는 곳 */
						if(net.modem_resp.check_func)
						{
							/* 커맨드 요청에 의한  메시지  */
							net.modem_resp.check_func((char*)network_dma_uart_buf, net.at_buff);
						}
						net.need_stateM = true;
						net.event_check = true;
					}
					else
					{
						/*MCU에서 다른쪽으로 데이터를 HAL드라이버로 전송 중에  DMA를 끄고 다시 설정하는 부분이 있는데
						DMA로 데이터가 들어오는 과정에서 DMA의 레지스터 중 CCRx 0,1,2,3 bit가 clear 되어 
						에러가 발생하여 비정상적인 동작이 발생하므로 uart, dma를 다시 설정을 해줘서 다음에 들어오는 데이터부터는 정상적인 동작을 수행하도록 함
						*/
						//network_uart_init();
	//					teraterm_debugPrintf(DBG_LV_NORMAL,__FILE__,__LINE__,TT_C_BLUE,"uart error");
					}			
				}
					break;
				case NETWORK_PIN_CHECK_F:
				{
					/* MainTask -> NetworkTask  */	
					if(get_siTask_working_status() || net.stmachine_run || (net.pin_enabled == true))
					{
						PIN_PRINT("BUSY\r\n");
					}
					else
					{
						bool status = pin_check_process(msg_ptr.pin.req, msg_ptr.pin.data1, msg_ptr.pin.data2);
						if(status)
						{
							net.pin_enabled = true;
						}
					}
				}
				break;
				case NETWORK_PIN_CHECK_RESULT_F:
				{
					#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT)
					/* NetworkTask -> MainTask */
					uint8_t count = 0;
					// NET_PRINT(TT_C_RED, "pin check str:%s",net.RxEvt_buff);
					pin_check_process_res_def res = bc95_npin_check_process(net.RxEvt_buff, &count);
					// NET_PRINT(TT_C_RED, "pin check result:%d",(int)res);
					MainTask_pin_check_messageput(NULL, res, count);
					memset(net.RxEvt_buff, 0, sizeof(net.RxEvt_buff));
					net.pin_enabled = false;
					#endif
				}
				break;
				case NETWORK_POWER_ON_F:
				case NETWORK_MODEM_DETACH_E:
				case NETWORK_MODEM_ATTACH_E:
				case NETWORK_LWM2M_DFOTA_E:
				{
					if(!net.stmachine_run)
					{	
						/* FALSE means network state initialized (first or new entry) */
						net.stmachine_run = true;  
						net.need_stateM = true;
					}
					if(net.netw_acqu == true)
					{
						response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX,NETWORK_POWER_ON_F, NETWORK_PROCESS_OK);

					}
					else
					{
						response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX,NETWORK_POWER_ON_F, NETWORK_PROCESS_WAIT);
					}
					// DBG_PRINT(TT_C_GREEN,"NETWORK_POWER_ON_F,stateM:%d,run:%d,cmd:%d",net.need_stateM,net.stmachine_run, msg_ptr.hdr.cmd);
					break;
				}
				/* power */
				case NETWORK_POWER_OFF_F:
				case NETWORK_POWER_RESET_F:
				/* BC95 */
				case NETWORK_CNUM_F:
				case NETWORK_RSSI_F:
				case NETWORK_TIME_F:
				case NETWORK_NUESTATS_F:
				case NETWORK_CGMR_F:
				case NETWORK_SERVER_SOCKET_F:
				case NETWORK_SERVER_DISABLE_IoT_RD:
				case NETWORK_SERVER_DISABLE_IoT:
				case NETWORK_SERVER_SOCKET_SCAN_F:
				case NETWORK_SERVER_SOCKET_CR_F: 			
				case NETWORK_SERVER_SOCKET_OPEN_F: 			
				case NETWORK_SERVER_SOCKET_TCP_DATA_SEND_F: 
				case NETWORK_SERVER_SOCKET_UDP_DATA_SEND_F:
				case NETWORK_SERVER_SOCKET_DATA_RECV_WAIT_F:		
				case NETWORK_SERVER_SOCKET_CLOSE_F:			
				case NETWORK_SERVER_SOCKET_CLOSE_E:
				case NETWORK_SERVER_HTTP_F: 					
				case NETWORK_SERVER_HTTP_CONF_SET_F:			
				case NETWORK_SERVER_HTTP_RAW_FILE_MODE_F:	
				case NETWORK_SERVER_HTTP_START_F:
				/* LoRa */
				case NETWORK_LORAWAN_F:
				case NETWORK_LORAWAN_RSSI_F:
				case NETWORK_LORAWAN_SNR_F:
				case NETWORK_LORAWAN_DATA_SEND_F:
				case NETWORK_LORAWAN_DATA_RECV_F:
				case NETWORK_LORAWAN_DATA_RECV_CB_E:
				/* common */
				case NETWORK_DATA_RECEIVE_E:
				case NETWORK_RESET_MODEM_E:
				case NETWORK_CMD_PROCESS_OK_E:
				case NETWORK_CMD_PROCESS_NOTOK_E:
				case NETWORK_CMD_PROCESS_BUSY_E:
				case NETWORK_SET_CMD_E:
				case NETWORK_CMD_RSP_TIMEOUT_E:
				case NETWORK_WAIT_MSG_E:
				{
					if(net.stmachine_run)
					{
						net.need_stateM = true;
					}
					else
					{	
						/* Can't Process because Modem was powered off state */
						invalid_si_req(msg_ptr.hdr.cmd);
					}
					break;
				}
				/* Test */
				case NETWORK_LORAWAN_RF_TEST_F:
				{
					break;
				}
				default:
					break;
			}
			if(net.modem_fota_start == false)
			{
				if(net.need_stateM)
				{
					net.need_stateM = false;
					if(net.stmachine_run)		
					{
						nw_do_event(msg_ptr.hdr.cmd);
					}
				}
			}
			/* EVENT 메시지 확인 */							
			// +WSOEVT:0,DIS_IND : 서버와 소켓통신 중에서 서버에서 일방적으로 연결을 끊엇을 경우 
			if(net.event_check)
			{
				net.event_check = false;
				if(net.event_cb_func)
				{
					net.event_cb_func((char*)network_dma_uart_buf, net.RxEvt_buff);
				}				
			}						
		}
	}
  /* USER CODE END NetworkTask */
}
