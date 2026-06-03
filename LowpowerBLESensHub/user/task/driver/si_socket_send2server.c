/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*


					SI_SOCKET_SEND2SERVER    C O D E

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

  Copyright (c) 2022 by CS INCORPORATED.
  All Rights Reserved.
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/



/* <EJECT> */
/*===========================================================================
						EDIT HISTORY FOR MODULE


when           who     what, where, why
--------     ---     ----------------------------------------------------------

===========================================================================*/


/*===========================================================================
                        EDIT HISTORY FOR MODULE

$Header:   thtimer.h

when      who   what, where, why
--------  ---   ----------------------------------------------------------
00/00/00  aaa   bbb
===========================================================================*/

/*===========================================================================

                     INCLUDE FILES FOR MODULE

===========================================================================*/
/* Every thread including : except main thread body file */
#include "user_common.h"
/*===========================================================================

                         M A C R O

===========================================================================*/
#define SI_CMD_BUF_SIZE_MAX 16
#define SI_NETWORK_ORIGIN_BUF_SIZE_MAX 512

#define SI_RECV_WAIT_TIMEOUT_MS (40 * 1000)// LGU+ 재전송 시나리오 권고사항 40초 임.
#define SI_RECV_WAIT_TIMER_TIMEOUT 1000
#define SI_MODEM_RSET_REQ_COUNT_MAX 3

#define SI_SOCKET_CREATE_NUM_MAX 6

#define NBIoT_DATA_SEND_RETRY_CNT_MAX 2

#define OTA_STORE_DATA_WAIT_MS 1000//500
#define OTA_BUFF_MAX 64
/*===========================================================================

                         T Y P E   D E F

===========================================================================*/

/* minor states */
typedef enum
{
  	NONE_S,
  	ENTER_S,

	DISABLE_IoT_RD,
	DISABLE_IoT,
	SOCKET_SCAN,		
  	SOCKET_CREATE,		
	SOCKET_OPEN,			

	DATA_SEND,	
	DATA_RECV_WAIT,		
	FOTA_S,	
  	SOCKET_CLOSE,


  	EXIT_S
} min_type;


typedef enum
{
  	OTA_WAIT_DATA,
  	OTA_SEND_READY,
	OTA_SENDING,
} ota_store_type;

typedef enum
{
	CS_PROTOCOL_TYPE,
	LGUPLUS_PROTOCOL_TYPE
} socket_pt_type;
/*===========================================================================

                         Global Variable

===========================================================================*/

/*===========================================================================

                         Local Variable

===========================================================================*/
static min_type state = ENTER_S;   	// entry state
static min_type new_state;          // new state if any
static si_maj_type ret_state;      	// return state
static bool exist_socket_next_send;
static uint32_t recv_wait_ms, recv_wait_timeout_ms;
static uint8_t retry_count;
static uint8_t socket_number;
static uint8_t send_pkt[MODEM_ATTACH_BUFF_MAX];
static uint8_t common_buf[MODEM_ATTACH_BUFF_MAX * 2];
static cs_pt_send_def send_def;
static cs_pt_resp_def resp_def;
static si_cs_pt_status_type cs_pt_status;
static si_socket_type socket_type;
static uint8_t sequence;
static uint8_t data_send_retry_count;
static char ota_buffer[OTA_BUFF_MAX];
static uint16_t ota_buffer_len;
static uint32_t ota_tickstart;
static ota_store_type ota_stroe_status;
static uint8_t fota_busy_check_cnt;
static socket_pt_type protocol_type;
static bool fwupdate_check = false;
/*===========================================================================

                         Prototype

===========================================================================*/
void exist_socket_next_send_update(bool flag);
bool exist_socket_next_send_check(void);
/*===========================================================================

                         TIMER Define

===========================================================================*/

/*===========================================================================

                         TIMER Callback Func.

===========================================================================*/



/*===========================================================================

                        Local Func.

===========================================================================*/

/*===========================================================================
FUNCTION si_recv_wait_local_timer_refresh

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
static void si_recv_wait_local_timer_refresh(void)
{
	recv_wait_ms = HAL_GetTick();
}
/*===========================================================================
FUNCTION get_si_recv_wait_local_timer

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
static uint32_t get_si_recv_wait_local_timer(void)
{
	return recv_wait_ms;
}
/*===========================================================================
FUNCTION si_recv_wait_local_timer_set

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
static void si_recv_wait_local_timer_set(uint32_t timeout)
{
	recv_wait_timeout_ms = timeout;
}

/*===========================================================================
FUNCTION exist_next_send_update

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void exist_socket_next_send_update(bool flag)
{
	exist_socket_next_send = flag;
}
/*===========================================================================
FUNCTION exist_next_send_check

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool exist_socket_next_send_check(void)
{
	return exist_socket_next_send;
}
/*===========================================================================
FUNCTION cs_protocol_recv_event_process

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
static void cs_protocol_recv_event_process(cs_pt_send_def* send_def, uint8_t* recv_ptr, si_cs_pt_status_type* cs_status)
{
	cs_pt_send_def send = *send_def;
	static uint8_t resend_cnt = 0;

	switch(send)
	{	
		case CS_PT_S_SEND2SERVER:
		{
			/*  전송 된 데이터가 이상하다는 것이 발견되어 재전송 시도 */
			if(resend_cnt < 3)
			{
				new_state = DATA_SEND;
				si.event = SI_SET_CMD_E;			
				resend_cnt++;
			}
			else
			{
				new_state = DATA_RECV_WAIT;
				si.event = SI_SET_CMD_E;			
				resend_cnt = 0;
			}
			// DBG_PRINT(TT_C_MAGENTA,"retry S2S"); //retry send to server
		}
		break;
		case CS_PT_S_END:
		{
			si.data_send_success = true;
			new_state = SOCKET_CLOSE;
			si.event = SI_SET_CMD_E;
			DBG_PRINT(TT_C_MAGENTA,"Fin S2S");	 //Fin send to server									
		}
		break;
		case CS_PT_S_WAIT_OTA_RESP2SENSOR:
		{
			*send_def = CS_PT_S_OTA_WAIT_E;
			si.data_send_success = true;
			/* OTA data 기다림 */
			new_state = DATA_RECV_WAIT;
			si.event = SI_SET_CMD_E;
			// DBG_PRINT(TT_C_MAGENTA,"wait OTA");
		}
		break;

		case CS_PT_S_PARSING_OTA_DATA_E:
		{
			uint8_t modem_argc = 0;
			char **argv;
			bool status = false;
			uint8_t error_cnt = 0 ;
			/* CS cmd parsing 시작 */
			modem_resp_parsing("\r", (char*)recv_ptr, &modem_argc, &argv, NULL, 0);
			/* parsing 종료 */
			/* CS cmd 처리 시작 */
			fwupdate_check = false;
			for(uint8_t idx = 0; idx < modem_argc; idx++)
			{
				SiTask_socket_ota_status_set(true);
				MainTask_cli_messageput(argv[idx], false, NULL);//				status = cliMain(argv[idx]);
				if(status == false)
				{
					error_cnt++;
				}
				/* 펌웨어 업데이트 확인 */
				if(strstr(argv[idx],"CS+FWUPDATE"))
				{
					fwupdate_check = true;
					break;
				}
			}
			if(error_cnt)
			{
				status = false;
			}
			/* 끝 */		

			/* finish data 전송 */
			cs_status->fin_send_stat = true;
			cs_status->fin_send_ota_stat = (uint8_t)status;
			*send_def = CS_PT_S_OTA_WAIT_E;

			new_state = DATA_RECV_WAIT; // new_state = DATA_SEND;
			si.event = SI_SET_CMD_E; // si.event = SI_SET_CMD_E;
			// DBG_PRINT(TT_C_MAGENTA,"recv OTA status:%d",cs_status->fin_send_ota_stat);
		}
		break;
		default:
		{
			/* 처리 완료 후 다시 기다림 */
			new_state = DATA_RECV_WAIT;
			si.event = SI_RECV_WAIT_E;
		}
		break;
	}
	/* 받은 데이터 분석 후 버퍼 초기화  */
	si.len = 0;

}
/*===========================================================================
FUNCTION send2server_next_state_set

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
static void send2server_next_state_set(cs_pt_send_def send_def)
{
	switch(send_def)
	{	
		case CS_PT_S_SEND2SERVER:
		{
			/* 센서 데이터를 보내고 잘 받았는 지 서버로부터 응답 기다림. */
			new_state = DATA_RECV_WAIT;
			si.event = SI_SET_CMD_E;			
		}
		break;
		case CS_PT_S_OTA_SEND2SERVER:
		{
			/* 센서 데이터를 보내고 잘 받았는 지 서버로부터 응답 기다림. */

			/* 만약 펌웨어 업데이트가 아닐 경우에는 바로 소켓 끊도록 함. */
			if(fwupdate_check)
			{
				new_state = DATA_RECV_WAIT;
				si.event = SI_SET_CMD_E;
			}
			else
			{
				new_state = SOCKET_CLOSE;
				si.event = SI_SET_CMD_E;
			}
		}
		break;
		case CS_PT_S_SKIP_E:
		{
			new_state = DATA_RECV_WAIT;
			si.event = SI_SET_CMD_E;			
		}
		break;
		default:
		break;
	}
}
/*===========================================================================
FUNCTION ota_store_data

DESCRIPTION

DEPENDENCIES


SIDE EFFECTS

===========================================================================*/
static void ota_store_data_init(void)
{
	memset(ota_buffer,0, OTA_BUFF_MAX);
	ota_stroe_status = OTA_WAIT_DATA;
}
/*===========================================================================
FUNCTION ota_store_data

DESCRIPTION

DEPENDENCIES


SIDE EFFECTS

===========================================================================*/
static ota_store_type ota_store_data(char* ptr, uint16_t len, char** out_ptr, uint16_t* out_len)
{
	ota_store_type ret = OTA_WAIT_DATA;

	if(ota_stroe_status == OTA_SEND_READY)
	{
		return OTA_SENDING;
	}
	if(len != 0)
	{
		if(strnlen_s(ota_buffer))
		{
			strncat(ota_buffer, ptr, len);
		}
		else
		{
			strncpy(ota_buffer, ptr, len);
			ota_buffer_len = 0;
			ota_tickstart = HAL_GetTick();
		}
		ota_buffer_len += len;
	}

	*out_len = ota_buffer_len;
	*out_ptr = ota_buffer;
	if((HAL_GetTick() - ota_tickstart) >= OTA_STORE_DATA_WAIT_MS)
	{
		ret = OTA_SEND_READY;
		ota_stroe_status = ret;
	}

	return ret;
}

/*===========================================================================
FUNCTION protocol_select

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
static socket_pt_type protocol_select(si_name_type event) 
{
	socket_pt_type ret = CS_PROTOCOL_TYPE;
	switch (event)
	{
	case SI_SOCKET_DATA_SEND_F:
		ret = CS_PROTOCOL_TYPE;
		break;
	case SI_LGUPLUS_SOCKET_DATA_SEND_F:
		ret = LGUPLUS_PROTOCOL_TYPE;
		break;
	default:
		break;
	}

	return ret;
}
/*===========================================================================

                        Shared Func.

===========================================================================*/

/*===========================================================================
FUNCTION si_socket_send2server

DESCRIPTION
	Minor State
DEPENDENCIES


SIDE EFFECTS

===========================================================================*/
si_maj_type si_socket_send2server(void)
{
	uint8_t modem_argc = 0;
	char **argv;
	static uint32_t old_ms;
	uint32_t ms;
	uint32_t remain_ms;

	ret_state = SI_NOSTATE_S;      //don't assume a return state
	new_state = state;
	while (new_state != NONE_S)
	{
		state = new_state;
		new_state = NONE_S;
		switch (state)
		{
			//######################################################
			case ENTER_S:
			//######################################################
//				DBG_PRINT(TT_C_BLACK,"ENTER_S");
				messageput_network_common(NETWORK_SERVER_SOCKET_F, false);
				retry_count = 0;
				send_def = CS_PT_S_SEND2SERVER; 
				resp_def = CS_PT_R_NONE;
				new_state = DISABLE_IoT_RD;
				si.event = SI_SET_CMD_E;
				si.data_send_success = false;
				socket_type = SI_SOCKET_UDP;//SI_SOCKET_TCP;//SI_SOCKET_UDP;//si.socket_type;
				sequence = 1;
				data_send_retry_count = 0;
				/* 데이터 형식 관련 */
				protocol_type = protocol_select(si.req_cmd);
				/*cs protocol 관련 */
				cs_pt_status.resp_stat = 0 ;
				cs_pt_status.resp_ota_f = 0;
				cs_pt_status.fin_send_stat = 0;
				cs_pt_status.fin_send_ota_stat = 0;
				SiTask_socket_ota_status_set(false);
				ota_store_data_init();
				break;
			//######################################################
			case DISABLE_IoT_RD:
			//######################################################
			{
				switch (si.event)
				{
					case SI_SET_CMD_E:
					{
						messageput_network_cmd_reqeust(NETWORK_SERVER_DISABLE_IoT_RD, NULL, NULL);
					}
						break;
					case SI_RESPONSE_FROM_NETWORK_F:
						switch(si.nw_result)
						{
							case NETWORK_PROCESS_BUSY:
							case NETWORK_PROCESS_WAIT:
								break;
							case NETWORK_PROCESS_INVALID:
							case NETWORK_PROCESS_FAIL:
							{
								if(retry_count < SI_MODEM_RSET_REQ_COUNT_MAX)
								{
									new_state = DISABLE_IoT_RD;
									si.event = SI_SET_CMD_E;
									retry_count++;
								}
								else
								{
									ret_state = SI_POWER_OFF_S;
									state = EXIT_S;
									si.event = SI_NONE_F;											
									retry_count = 0;
									si.modem_reset = true;
								}	
							}
								break;

							case NETWORK_PROCESS_OK:
							{
								/* 
								AT+QREGSWT?
								+QREGSWT:1  // 0 or 1 or 2
								OK 
								*/
								uint8_t number = 0;		
								modem_resp_parsing(":\r\n", (char*)si.resp_buffer, &modem_argc, &argv, NULL, 0);		

								if(modem_argc >= 1)
								{		
									number = strtol(argv[1], NULL, 10);
								}					

								if(number == 2)
								{
									new_state = SOCKET_SCAN;
									si.event = SI_SET_CMD_E;
								}
								else
								{
									new_state = DISABLE_IoT;
									si.event = SI_SET_CMD_E;
								}			
								retry_count = 0;
							}
								break;
							default:
								break;
						}
						break;
					case SI_CMD_RSP_TIMEOUT_E:
						ret_state = SI_POWER_OFF_S;
						state = EXIT_S;
						si.event = SI_NONE_F;
						break;				
					default:
						break;
				}
			}
				break;						
			//######################################################
			case DISABLE_IoT:
			//######################################################
			{
				switch (si.event)
				{
					case SI_SET_CMD_E:
					{
						// DBG_PRINT(TT_C_BLACK,"DISABLE_IoT");
						/* AT+QREGSWT=2\r */
						messageput_network_cmd_reqeust(NETWORK_SERVER_DISABLE_IoT,"2",NULL);
					}
						break;
					case SI_RESPONSE_FROM_NETWORK_F:
						switch(si.nw_result)
						{
							case NETWORK_PROCESS_BUSY:
							case NETWORK_PROCESS_WAIT:
								break;
							case NETWORK_PROCESS_INVALID:
							case NETWORK_PROCESS_FAIL:
							{
								if(retry_count < SI_MODEM_RSET_REQ_COUNT_MAX)
								{
									new_state = DISABLE_IoT;
									si.event = SI_SET_CMD_E;
									retry_count++;
								}
								else
								{
									ret_state = SI_POWER_OFF_S;
									state = EXIT_S;
									si.event = SI_NONE_F;											
									retry_count = 0;
									si.modem_reset = true;
								}									
							}
								break;

							case NETWORK_PROCESS_OK:
							{
								new_state = SOCKET_SCAN;
								si.event = SI_SET_CMD_E;
								retry_count = 0;
							}
								break;
							default:
								break;
						}
						break;
					case SI_CMD_RSP_TIMEOUT_E:
						ret_state = SI_POWER_OFF_S;
						state = EXIT_S;
						si.event = SI_NONE_F;
						break;				
					default:
						break;
				}
			}
				break;			
			//######################################################
			case SOCKET_SCAN:
			//######################################################
			{
//				DBG_PRINT(TT_C_BLACK,"SOCKET_SCAN:%d/%d",si.event, si.nw_result);
				switch (si.event)
				{
					case SI_SET_CMD_E:
					{
						/* AT+WSOSS */
						messageput_network_common(NETWORK_SERVER_SOCKET_SCAN_F, false);
					}
						break;
					case SI_RESPONSE_FROM_NETWORK_F:
						switch(si.nw_result)
						{
							case NETWORK_PROCESS_BUSY:
							case NETWORK_PROCESS_WAIT:
								break;
							case NETWORK_PROCESS_INVALID:
							case NETWORK_PROCESS_FAIL:
								if(retry_count < SI_MODEM_RSET_REQ_COUNT_MAX)
								{
									new_state = SOCKET_SCAN;
									si.event = SI_SET_CMD_E;
									retry_count++;
									// DBG_PRINT(TT_C_RED,"SOCKET_SCAN FAIL, COUNT:%d", retry_count);
								}
								else
								{
									ret_state = SI_POWER_OFF_S;
									state = EXIT_S;
									si.event = SI_NONE_F;											
									retry_count = 0;
									si.modem_reset = true;
									// DBG_PRINT(TT_C_RED,"SOCKET_SCAN FAIL, COUNT MAX");
								}									
								break;

							case NETWORK_PROCESS_OK:
							{
								retry_count = 0;
								new_state = SOCKET_CREATE;
								si.event = SI_SET_CMD_E;
							}
								break;
							default:
								break;
						}
						break;
					case SI_CMD_RSP_TIMEOUT_E:
						ret_state = SI_POWER_OFF_S;
						state = EXIT_S;
						si.event = SI_NONE_F;
						break;				
					default:
						break;
				}
			}
				break;	
			//######################################################
			case SOCKET_CREATE:
			//######################################################
			{
//				DBG_PRINT(TT_C_BLACK,"SOCKET_CREATE:%d/%d",si.event, si.nw_result);
				switch (si.event)
				{
					case SI_SET_CMD_E:
					{
						if(socket_type == SI_SOCKET_TCP)
						{
							/*AT+NSOCR=STREAM,6,0,1*/
							safe_strncpy((char*)common_buf,"STREAM,6,0,1");
						}
						else if(socket_type == SI_SOCKET_UDP)
						{
							/* AT+NSOCR=DGRAM,17,0,1 */
							safe_strncpy((char*)common_buf,"DGRAM,17,0,1");
						}
						messageput_network_cmd_reqeust(NETWORK_SERVER_SOCKET_CR_F,(char*)common_buf,NULL);
					}
						break;
					case SI_RESPONSE_FROM_NETWORK_F:
						switch(si.nw_result)
						{
							case NETWORK_PROCESS_BUSY:
							case NETWORK_PROCESS_WAIT:
								break;
							case NETWORK_PROCESS_INVALID:
							case NETWORK_PROCESS_FAIL:
							{
								/* 리셋해서 소켓생성 초기화 시키는 구조로 가야 함.*/
								if(retry_count < SI_MODEM_RSET_REQ_COUNT_MAX)
								{
									new_state = SOCKET_CREATE;
									si.event = SI_SET_CMD_E;
									retry_count++;
									// DBG_PRINT(TT_C_RED,"SOCKET_CREATE FAIL, COUNT:%d", retry_count);
								}
								else
								{
									ret_state = SI_POWER_OFF_S;
									state = EXIT_S;
									si.event = SI_NONE_F;											
									retry_count = 0;
									si.modem_reset = true;
									// DBG_PRINT(TT_C_RED,"SOCKET_CREATE FAIL, COUNT MAX");
								}								
							}
							break;
							case NETWORK_PROCESS_OK:
							{
								retry_count = 0;
								socket_number = 0;
								modem_resp_parsing("\r\n", (char*)si.resp_buffer, &modem_argc, &argv, NULL, 0);		

								if(modem_argc >= 1)
								{				
									socket_number = strtol(argv[0], NULL, 10);
									if((socket_number >= 0) && (socket_number <= 9) )
									{
										if(socket_type == SI_SOCKET_TCP)
										{
											new_state = SOCKET_OPEN;
											si.event = SI_SET_CMD_E;
										}
										else if(socket_type == SI_SOCKET_UDP)
										{
											new_state = DATA_SEND;
											si.event = SI_SET_CMD_E;
										}
									}
									else
									{
										ret_state = SI_POWER_OFF_S;
										state = EXIT_S;
										si.event = SI_NONE_F;
									}
								}
							}
								break;
							default:
								break;
						}
						break;
					case SI_CMD_RSP_TIMEOUT_E:
					{
						if(retry_count < SI_MODEM_RSET_REQ_COUNT_MAX)
						{
							new_state = SOCKET_CREATE;
							si.event = SI_SET_CMD_E;
							retry_count++;
							// DBG_PRINT(TT_C_RED,"SOCKET_CREATE FAIL, COUNT:%d", retry_count);
						}
						else
						{
							ret_state = SI_POWER_OFF_S;
							state = EXIT_S;
							si.event = SI_NONE_F;											
							retry_count = 0;
							// DBG_PRINT(TT_C_RED,"SOCKET_CREATE FAIL, COUNT MAX");
						}	
					}
						break;
					default:
						break;
				}
			}
				break;
			//######################################################
			case SOCKET_OPEN:
			//######################################################
			{
//				DBG_PRINT(TT_C_BLACK,"SOCKET_OPEN:%d/%d",si.event, si.nw_result);
				switch (si.event)
				{
					case SI_SET_CMD_E:
					{
						////AT+NSOCO=1,www.naver.com,2222
						snprintf((char*)common_buf,sizeof(common_buf),"%d,%s,%s",socket_number, si_info.net.host, si_info.net.port);
						messageput_network_cmd_reqeust(NETWORK_SERVER_SOCKET_OPEN_F,(char*)common_buf,NULL);//1,180.231.2.208,2222
						network_idle_timer_set(NETWORK_IDLE_LONG_TIMER_TIMEOUT_MS);
					}
					break;
					case SI_RESPONSE_FROM_NETWORK_F:
					{
						switch(si.nw_result)
						{
							case NETWORK_PROCESS_BUSY:
							case NETWORK_PROCESS_WAIT:
								break;
							case NETWORK_PROCESS_INVALID:
							case NETWORK_PROCESS_FAIL:
								/* 소켓 통신 시 소켓 여는데 실패하면 modem reset 쳐서 URL에 대한 IP ADDRESS 다시 갱신하도록 함 */
								if(retry_count < SI_MODEM_RSET_REQ_COUNT_MAX)
								{
									new_state = SOCKET_OPEN;
									si.event = SI_SET_CMD_E;
									retry_count++;
									// DBG_PRINT(TT_C_RED,"SOCKET_OPEN FAIL, COUNT:%d", retry_count);
								}
								else
								{
									ret_state = SI_POWER_OFF_S;
									state = EXIT_S;
									si.event = SI_NONE_F;											
									retry_count = 0;
									// DBG_PRINT(TT_C_RED,"SOCKET_OPEN FAIL, COUNT MAX");
								}
								break;
						
							case NETWORK_PROCESS_OK:
							{
								if(si.net_cmd == NETWORK_SERVER_SOCKET_OPEN_F)
								{
									retry_count = 0;
									new_state = DATA_SEND;
									si.event = SI_SET_CMD_E;
									// DBG_PRINT(TT_C_BLUE,"SOCKET_OPEN RESULT, SUCCESS");
								}
								else
								{
									// DBG_PRINT(TT_C_RED,"SOCKET_OPEN RESULT, EXCEPTION");
								}
							}
								break;
							default:
								break;
						}
					}
					break;
					case SI_CMD_RSP_TIMEOUT_E:
					{
						ret_state = SI_POWER_OFF_S;
						state = EXIT_S;
						si.event = SI_NONE_F;											
						retry_count = 0;
					}
						break;				
					default:
						break;
				}
			}
				break;
			//######################################################
			case DATA_SEND:
			//######################################################
			{
				// DBG_PRINT(TT_C_BLACK,"DATA_SEND:%d/%d, net_cmd:%d, pt:%d",si.event, si.nw_result, si.net_cmd, (int)send_def);
				char databuff[MODEM_ATTACH_BUFF_MAX] = {0,};
				uint16_t len = 0;
				switch (si.event)
				{
					case SI_RESPONSE_FROM_MAIN_F:
					{
						/* 여러개의 OTA데이터가 있을 경우 모아서 가기 위해서 1000ms 정도만 데이터 수집했다가 처리하도록 해야 함. */
						char* ptr = NULL;
						ota_store_type ota_state = ota_store_data((char*)si.resp_buffer, si.len, &ptr, &len);
						if( ota_state == OTA_SEND_READY)
						{
							if(len <= OTA_BUFF_MAX)
							{
								strncpy(databuff, ptr, len);
							}
							send_def = CS_PT_S_OTA_SEND2SERVER;
							// DBG_PRINT(TT_C_YELLOW,"READY DATA SEND");
						}
						else if(ota_state == OTA_WAIT_DATA)
						{
							/* 300ms 동안 데이터 수집을 위해서 스테이트머신 순환하도록 할 예정. */
							// DBG_PRINT(TT_C_YELLOW,"PASS");
							SiTask_socket_ota_send(NULL, 0, CM2SM_NONE);
							osDelay(100);
							break;
						}
						else if(ota_state == OTA_SENDING)
						{
							/* Blocking */
							break;
						}
						else
						{
							/* Blocking */
							break;
						}
					}
					/* no break */
					case SI_SET_CMD_E:
					{
						char host[FLASH_NETWORK_GROUP_HOST_SIZE]={0,};
						char port[FLASH_NETWORK_GROUP_PORT_SIZE]={0,};
						network_name_type network_name = NETWORK_SERVER_SOCKET_TCP_DATA_SEND_F;
						/* 패킷생성 */
						bool status = false;
						/* protocol */
						if(protocol_type == LGUPLUS_PROTOCOL_TYPE)
						{
							lguplus_qualityreport_type lguplus_qr = {0,};
							get_lguplus_qualityreport(&lguplus_qr);
							len = bin2ascii((uint8_t*)&lguplus_qr, databuff,sizeof(lguplus_qualityreport_type));
							status = true;
							safe_strncpy(host,si_info.lg.qr.host);
							safe_strncpy(port,si_info.lg.qr.port);							
						}
						else
						{
							safe_strncpy(host,si_info.net.host);
							safe_strncpy(port,si_info.net.port);
							status = make_cs_protocol(send_def, (uint8_t*)databuff, &len, cs_pt_status);
						} 
						
						/* LGU+ 프로토콜 */
						/* 신버전 프로토콜 */
						if(status)
						{
							/*create total packet  */
							if(socket_type == SI_SOCKET_TCP)
							{
								/* AT+NSOSD=1,4,01020304,0x100,101 */
								network_name = NETWORK_SERVER_SOCKET_TCP_DATA_SEND_F;
								snprintf((char*)common_buf, sizeof(common_buf), "%d,%d,%s,0x100,%d", socket_number, len/2, databuff,sequence);										
							}
							else if(socket_type == SI_SOCKET_UDP)
							{
								/* AT+NSOST=1,220.180.239.212,8012,5,1245783132,100 //Send a message */
								network_name = NETWORK_SERVER_SOCKET_UDP_DATA_SEND_F;
								snprintf((char*)common_buf, sizeof(common_buf), "%d,%s,%s,%d,%s,%d", socket_number, host, port, len/2, databuff,sequence);
							}
							sequence++;
							/* packet send */
							messageput_network_cmd_reqeust(network_name,(char*)common_buf,NULL);
						}
						else
						{
							new_state = DATA_RECV_WAIT;
							si.event = SI_SET_CMD_E;							
						}
					}
						break;
					case SI_RESPONSE_FROM_NETWORK_F:
						switch(si.nw_result)
						{
							case NETWORK_PROCESS_BUSY:
							case NETWORK_PROCESS_WAIT:
								break;
							case NETWORK_PROCESS_INVALID:
							case NETWORK_PROCESS_FAIL:
								if(retry_count < SI_MODEM_RSET_REQ_COUNT_MAX)
								{
									new_state = DATA_SEND;
									si.event = SI_SET_CMD_E;
									retry_count++;
									// DBG_PRINT(TT_C_RED,"DATA_SEND FAIL, COUNT:%d", retry_count);
									osDelay(1000); // 실패 또는 에러가 발생했을 경우 일정 딜레이 추가해야함.
								}
								else
								{
									/* 재전송 시도 */
									SiTask_data_resend_status_set(true);
									si.modem_reset = true;
																			
									new_state = SOCKET_CLOSE;
									si.event = SI_SET_CMD_E;											
									retry_count = 0;
									// DBG_PRINT(TT_C_RED,"DATA_SEND FAIL, COUNT MAX");
								}							
								break;

							case NETWORK_PROCESS_OK:
							{
								/* 전송결과 상태값 처리 및 스테이트 변경 */
								/* \r\n+NSONMI:1,6\r\n\r\n+NSOSTR:1,1,1" */

								/* +NSOSTR:1,1,1 */
								if( (si.net_cmd == NETWORK_SERVER_SOCKET_TCP_DATA_SEND_F) || (si.net_cmd == NETWORK_SERVER_SOCKET_UDP_DATA_SEND_F))
								{
									bool result = false;
									char* ptr;
									uint8_t socket_num = 0, seq = 0, status = 0;
									if ((ptr = nextptr_strstr((char*)si.resp_buffer, BC95_SEND_RESP)) != NULL)
									{
										modem_resp_parsing(":,\r\n", (char*)ptr, &modem_argc, &argv, NULL, 0);
										if(modem_argc >= 3)
										{
											socket_num = (uint8_t)(argv[0][0] - '0');
											seq = (uint8_t)(argv[1][0] - '0');
											status = (uint8_t)(argv[2][0] - '0');
										}
										result = (socket_num == socket_number) && (seq == (sequence - 1)) && (status == true);
									}
									if(result)
									{
										/* 성공 */
										if(protocol_type == LGUPLUS_PROTOCOL_TYPE)
										{
											/* LGU+ 품질리포트 전송 프로세스 종료 */
											si.data_send_success = true; //성공
											new_state = SOCKET_CLOSE;
											si.event = SI_SET_CMD_E;
										}
										else
										{
											send2server_next_state_set(send_def);
										}
										sequence = 1;// 시퀀스 초기화
										ota_store_data_init();// ota 관련 변수들 초기화
									}
									else
									{
										/* 실패 */
										new_state = DATA_SEND;
										si.event = SI_RESPONSE_FROM_NETWORK_F;
										si.nw_result = NETWORK_PROCESS_FAIL;
									}
									// DBG_PRINT(TT_C_RED,"DATA_SEND %s,%d,seq:%d",result ? "OK":"FAIL",si.net_cmd, (int)(sequence - 1));
								}
								else if(si.net_cmd == NETWORK_SERVER_SOCKET_CLOSE_E)
								{
									si.socket_close = true;
									// DBG_PRINT(TT_C_BLUE,"socket close to server");
									new_state = SOCKET_CLOSE;
									si.event = SI_SET_CMD_E;										
								}
								else
								{
									/* 예상치 못한 이벤트가 들어왔을 경우 */
									new_state = DATA_RECV_WAIT;
									si.event = SI_SET_CMD_E;							
								}
							}
								break;
							default:
								break;
						}
						break;
					case SI_CMD_RSP_TIMEOUT_E:
					{
						/* 재전송 시도 */
						// EVT_PRINT("datasend Timeout socket closed");
						SiTask_data_resend_status_set(true);
						si.modem_reset = true;								
						retry_count = 0;
						new_state = SOCKET_CLOSE;
						si.event = SI_SET_CMD_E;						
					}
						break;
					default:
						break;
				}
			}
				break;
			//######################################################
			case DATA_RECV_WAIT:
			//######################################################
			{
				// DBG_PRINT(TT_C_BLACK,"DATA_RECV_WAIT,evt:%d,%d, data:%s",(int)si.event,(int)si.nw_result, si.resp_buffer);
				switch (si.event)
				{
					
					case SI_SET_CMD_E:
					{
						// /* BC95-GV의 RX버퍼를 비워주고 시작  */
						// snprintf((char*)common_buf, sizeof(common_buf), "%d,521",(int)socket_number);
						// messageput_network_cmd_reqeust(NETWORK_SERVER_SOCKET_DATA_RECV_WAIT_F,(char*)common_buf,NULL);
						/* 초기 값 셋팅 */
						si_recv_wait_local_timer_refresh();
						si_recv_wait_local_timer_set(SI_RECV_WAIT_TIMEOUT_MS);
						old_ms = 0;
						new_state = DATA_RECV_WAIT;
						si.event = SI_RECV_WAIT_E;
					}
					break;
					case SI_RECV_WAIT_E:
					{
						/* 시간 기다림  max 5sec */
						ms = HAL_GetTick();
						remain_ms = ms - get_si_recv_wait_local_timer();
						/* 시간 체크 */
						if(remain_ms <= recv_wait_timeout_ms)
						{
							/* 1초 마다 메시지 출력 */
							ms = (recv_wait_timeout_ms - remain_ms)/1000; 
							if(ms != old_ms)
							{
								old_ms = ms;
								EVT_PRINT("wait:%d[s]", (int)ms);
								if(ms == 20)
								{
									snprintf((char*)common_buf, sizeof(common_buf), "%d,521",(int)socket_number);
									messageput_network_cmd_reqeust(NETWORK_SERVER_SOCKET_DATA_RECV_WAIT_F,(char*)common_buf,NULL);
								}
							}

							/* 1000ms 마다 SI_thread 돌도록 수행 시킴 */
							si_recv_wait_timeout_timer_start(SI_RECV_WAIT_TIMER_TIMEOUT);
						}
						else
						{
							/* Timeout */
							bool close_start = true;
							switch(send_def)
							{
								/* 여기서 재전송을 시도하여 응답값을 기다려야 함. */
								case CS_PT_S_NONE:
								case CS_PT_S_SEND2SERVER:
								{
									if(data_send_retry_count < NBIoT_DATA_SEND_RETRY_CNT_MAX)
									{
										data_send_retry_count++;
										close_start = false;
										new_state = DATA_SEND;
										si.event = SI_SET_CMD_E;		
										// DBG_PRINT(TT_C_RED,"data send retry:%d/%d, pt:%d", (int)data_send_retry_count, NBIoT_DATA_SEND_RETRY_CNT_MAX, (int)send_def);	
										// LGUPLUS_TEST_PRINT("data send retry:%d/%d, pt:%d", (int)data_send_retry_count, NBIoT_DATA_SEND_RETRY_CNT_MAX, (int)send_def);						
									}
								}
								break;
								/* 다른 OTA가 들어오는 걸 기다리고, 타임아웃이 될 경우 소켓 연결 끊기. */
								case CS_PT_S_OTA_WAIT_E:
								{
									/*  종료 데이터 전송  */
									close_start = true;
								}
								break;
								default:
								break;
							}

							if(close_start)
							{
								// EVT_PRINT("Timeout socket closed");
								/* 재전송 시도 */
								SiTask_data_resend_status_set(true);
								si.modem_reset = true;								
								retry_count = 0;
								new_state = SOCKET_CLOSE;
								si.event = SI_SET_CMD_E;
							}
						}
					}
						break;
					case SI_RESPONSE_FROM_NETWORK_F:
						switch(si.nw_result)
						{
							case NETWORK_PROCESS_BUSY:
								break;
							case NETWORK_PROCESS_WAIT:
							{
								new_state = DATA_RECV_WAIT;
								si.event = SI_RECV_WAIT_E;
							}
								break;
							case NETWORK_PROCESS_INVALID:
							case NETWORK_PROCESS_FAIL:
								// DBG_PRINT(TT_C_BLUE," NETWORK_PROCESS_FAIL socket close to server");
								new_state = SOCKET_CLOSE;
								si.event = SI_SET_CMD_E;
								break;

							case NETWORK_PROCESS_OK:
							{
								uint32_t len = 0;
								// DBG_PRINT(TT_C_BLACK,"RESP OK:%d",si.net_cmd);
								if(si.net_cmd == NETWORK_DATA_RECEIVE_E)
								{
									retry_count = 0;
									si.net_cmd = NETWORK_NONE_F;
									len = ascii2bin((char*)si.resp_buffer,send_pkt);
									send_def = parsing_cs_protocol(send_pkt, len, common_buf,NULL);
									cs_protocol_recv_event_process(&send_def, common_buf, &cs_pt_status); // 처리되는 이벤트가 없을 경우 다시 시간을 초기화하여 기다림.
									
									/* FOTA start packet check */
									if((send_pkt[0] == 0x02) && (send_pkt[1] == 0x00) && (send_pkt[2] == 0x0a))
									{
										MainTask_fw_update_messageput(send_pkt, (uint16_t)len);
										new_state = FOTA_S;
										si.event = SI_RECV_WAIT_E;										
									}
									memset(si.resp_buffer,0, MODEM_ATTACH_BUFF_MAX);
									// DBG_PRINT(TT_C_BLACK,"SI_RESPONSE_FROM_NETWORK_F->%s",si.resp_buffer);
								}
								else 
								if(si.net_cmd == NETWORK_SERVER_SOCKET_CLOSE_E)
								{
									si.socket_close = true;
									// DBG_PRINT(TT_C_BLUE,"socket close to server");
									new_state = SOCKET_CLOSE;
									si.event = SI_SET_CMD_E;									
								}
							}
								break;
							default:
								break;
						}
						break;
					case SI_CMD_RSP_TIMEOUT_E:
					{
						ret_state = SI_POWER_OFF_S;
						new_state = SOCKET_CLOSE;
						si.event = SI_SET_CMD_E;
					}
						break;
					case SI_RESPONSE_FROM_MAIN_F:
					{
						new_state = DATA_SEND;
						si.event = SI_RESPONSE_FROM_MAIN_F;
					}
					break;			
					default:
						break;
				}
			}
				break;		
			//######################################################
			case FOTA_S:
			//######################################################
			{
				// DBG_PRINT(TT_C_BLACK,"FOTA_S:%d/%d, net_cmd:%d",si.event, si.nw_result, si.net_cmd);
				char databuff[64] = {0,};
				uint16_t len = 0;
				switch (si.event)
				{
					case SI_RECV_WAIT_E:
					{
						/* Blocking */
					}
					break;
					case SI_RESPONSE_FROM_MAIN_F:
					{
						/* 메인에서 들어온 데이터 전송 이벤트 */
						if(si.main2si_mode == CM2SM_FOTA)
						{
							if(ota_stroe_status != OTA_SENDING)
							{
								send_def = CS_PT_S_SKIP_E;
								len = bin2ascii(si.resp_buffer, databuff,si.len);
								ota_stroe_status = OTA_SENDING;
							}
							else
							{
								/* 요청하고난 다음 데이터를 아직 못 받았을 경우에는 AT+NSORF 커맨드를 사용하여 BC95의 버퍼를 강제적으로 비워주도록 함 */
								if(fota_busy_check_cnt >= 3)
								{ 
									fota_busy_check_cnt = 0; 
									ota_stroe_status = OTA_WAIT_DATA; 
								} 
								else if (fota_busy_check_cnt >= 1)
								{
									/* code */
									snprintf((char*)common_buf, sizeof(common_buf), "%d,521",(int)socket_number);
									messageput_network_cmd_reqeust(NETWORK_SERVER_SOCKET_DATA_RECV_WAIT_F,(char*)common_buf,NULL);
								}
								else
								{

								}
								fota_busy_check_cnt++;
								// DBG_PRINT(TT_C_RED,"BUSY:%d",fota_busy_check_cnt);
								/* Blocking */
								break;
							}
						}
					}
					/* no break */
					case SI_SET_CMD_E:
					{
						si_recv_wait_timeout_timer_start(SI_RECV_WAIT_TIMER_TIMEOUT);
						network_name_type network_name = NETWORK_SERVER_SOCKET_TCP_DATA_SEND_F;
						/*create total packet  */
						if(socket_type == SI_SOCKET_TCP)
						{
							/* AT+NSOSD=1,4,01020304,0x100,101 */
							network_name = NETWORK_SERVER_SOCKET_TCP_DATA_SEND_F;
							snprintf((char*)common_buf, sizeof(common_buf),  "%d,%d,%s,0x100,%d", socket_number, len/2, databuff,sequence);										
						}
						else if(socket_type == SI_SOCKET_UDP)
						{
							/* AT+NSOST=1,220.180.239.212,8012,5,1245783132,100 //Send a message */
							network_name = NETWORK_SERVER_SOCKET_UDP_DATA_SEND_F;
							snprintf((char*)common_buf, sizeof(common_buf),  "%d,%s,%s,%d,%s,%d", socket_number,si_info.net.host, si_info.net.port, len/2, databuff,sequence);
						}
						sequence++;
						/* packet send */
						messageput_network_cmd_reqeust(network_name,(char*)common_buf,NULL);
					}
						break;
					case SI_RESPONSE_FROM_NETWORK_F:
						switch(si.nw_result)
						{
							case NETWORK_PROCESS_BUSY:
							case NETWORK_PROCESS_WAIT:
								break;
							case NETWORK_PROCESS_INVALID:
							case NETWORK_PROCESS_FAIL:
							{
								new_state = SOCKET_CLOSE;
								si.event = SI_SET_CMD_E;
							}
								break;

							case NETWORK_PROCESS_OK:
							{
								if( (si.net_cmd == NETWORK_SERVER_SOCKET_TCP_DATA_SEND_F) || (si.net_cmd == NETWORK_SERVER_SOCKET_UDP_DATA_SEND_F))
								{
									bool result = false;
									char* ptr;
									uint8_t socket_num = 0, seq = 0, status = 0;
									if ((ptr = nextptr_strstr((char*)si.resp_buffer, BC95_SEND_RESP)) != NULL)
									{
										modem_resp_parsing(":,\r\n", (char*)ptr, &modem_argc, &argv, NULL, 0);
										if(modem_argc >= 3)
										{
											socket_num = (uint8_t)(argv[0][0] - '0');
											seq = (uint8_t)(argv[1][0] - '0');
											status = (uint8_t)(argv[2][0] - '0');
										}
										result = (socket_num == socket_number) && (seq == (sequence - 1)) && (status == true);
									}
									if(result)
									{
										/* 성공 */
										sequence = 1;// 시퀀스 초기화
									}
									else
									{
										/* 실패 */
										new_state = FOTA_S;
										si.event = SI_RECV_WAIT_E;
									}
									// DBG_PRINT(TT_C_RED,"DATA_SEND %s,%d",result ? "OK":"FAIL",si.net_cmd);
								}
								else if(si.net_cmd == NETWORK_DATA_RECEIVE_E)
								{
									retry_count = 0;
									si.net_cmd = NETWORK_NONE_F;
									len = ascii2bin((char*)si.resp_buffer,send_pkt);
									// DBG_PRINT(TT_C_BLACK,"hex recv:%d",si.net_cmd);
									MainTask_fw_update_messageput(send_pkt, len);
									ota_stroe_status = OTA_WAIT_DATA;
									fota_busy_check_cnt = 0;
								}
								else if(si.net_cmd == NETWORK_SERVER_SOCKET_CLOSE_E)
								{
									si.socket_close = true;
									// DBG_PRINT(TT_C_BLUE,"socket close to server");
									new_state = SOCKET_CLOSE;
									si.event = SI_SET_CMD_E;										
								}
								else
								{
									/* 예상치 못한 이벤트가 들어왔을 경우 */
									new_state = DATA_RECV_WAIT;
									si.event = SI_SET_CMD_E;							
								}

							}
								break;
							default:
								break;
						}
						break;
					case SI_CMD_RSP_TIMEOUT_E:
						new_state = SOCKET_CLOSE;
						si.event = SI_SET_CMD_E;
						break;				
					default:
						break;
				}
			}
			break;					
			//######################################################
			case SOCKET_CLOSE:
			//######################################################
			{
				switch (si.event)
				{
					case SI_SET_CMD_E:
					{
						EVT_PRINT("Socket close");
						si_recv_wait_timeout_timer_stop();
						// DBG_PRINT(NULL,"SOCKET_CLOSE num:%d",socket_number);
						SiTask_socket_ota_status_set(false);
						/* AT+WSOCO=0 */
						
						common_buf[0] = socket_number + 0x30;
						common_buf[1] = 0;
						if(si.socket_close)
						{
							si.socket_close = false;
							/* already socket closed... */
							ret_state = SI_POWER_OFF_S;
							state = EXIT_S;
							si.event = SI_NONE_F;
						}
						else
						{
							messageput_network_cmd_reqeust(NETWORK_SERVER_SOCKET_CLOSE_F,(char*)common_buf,NULL); 
						}

						if(socket_number >= SI_SOCKET_CREATE_NUM_MAX)
						{
							si.modem_reset = true;
//							DBG_PRINT(TT_C_RED,"SOCKET CREATE NUM MAX:%d/6", socket_number);
						}
					}
						break;
					case SI_RESPONSE_FROM_NETWORK_F:
						switch(si.nw_result)
						{
							case NETWORK_PROCESS_BUSY:
							case NETWORK_PROCESS_WAIT:
								break;
							case NETWORK_PROCESS_INVALID:
							case NETWORK_PROCESS_FAIL:
							{
								{
									si.modem_reset = false;
									ret_state = SI_POWER_OFF_S;
									state = EXIT_S;
									si.event = SI_NONE_F;											
									retry_count = 0;
								}
							}
								break;

							case NETWORK_PROCESS_OK:
							{
								retry_count = 0;
								ret_state = SI_POWER_OFF_S;
								state = EXIT_S;
								si.event = SI_NONE_F;
							}
								break;
							default:
								break;
						}
						break;
					case SI_CMD_RSP_TIMEOUT_E:
						ret_state = SI_POWER_OFF_S;
						state = EXIT_S;
						si.event = SI_NONE_F;
						break;				
					default:
						break;
				}
			}
				break;															
			//######################################################
			case EXIT_S:
			//######################################################
//				DBG_PRINT(TT_C_BLACK,"EXIT_S:%d", si.event);
				/* power off */
				state = ENTER_S;
				ret_state = SI_POP_S;
				break;

			//######################################################      				
			default:
			//######################################################      							
				new_state = EXIT_S;
				break;

		}
	}
	return ret_state;
}




