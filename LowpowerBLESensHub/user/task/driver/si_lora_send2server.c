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

#define SI_RECV_WAIT_TIMEOUT_MS (25 * 1000) // [출차FIX] 10s→25s. 듀티사이클로 TX가 지연돼도 TX_DONE을 기다려 헛-FAIL/재전송cascade/모뎀리셋 방지(프레임 유실없이 결국 전달).
#define SI_RECV_WAIT_TIMER_TIMEOUT 1000
#define LORAWAN_DEFAULT_SEND_COUNT_MAX 3 // [FIX] 비확인형이라 재시도 대폭 축소(과거 20=수십초 점유)
#define SI_MODEM_RSET_REQ_COUNT_MAX 5

#define LORAWAN_DUMMY_SEND_RETRY_CNT_MAX 2
#define LORAWAN_RETRY_WAIT_DELAY_MS 5000

/*===========================================================================

                         T Y P E   D E F

===========================================================================*/

/* minor states */
typedef enum
{
    NONE_S,
    ENTER_S,

    DATA_SEND,	
	DATA_RECV,
	DATA_RECV_WAIT,

    EXIT_S
} min_type;




/*===========================================================================

                         Global Variable

===========================================================================*/

/*===========================================================================

                         Local Variable

===========================================================================*/
static min_type state = ENTER_S;   	// entry state
static min_type new_state;          // new state if any
static si_maj_type ret_state;      	// return state
static uint8_t retry_count;
static uint8_t g_send_fail_streak = 0; // [출차FIX] 연속 송신 완전실패 횟수(3회시에만 모뎀리셋)
static uint8_t dummy_send_retry_count;
static uint8_t port_number = 9;
static uint8_t send_pkt[MODEM_ATTACH_BUFF_MAX] = {0,};
static uint8_t common_buf[MODEM_ATTACH_BUFF_MAX]={0,};
static cs_pt_send_def send_def;
static cs_pt_resp_def resp_def;
static si_cs_pt_status_type cs_pt_status;
static uint32_t data_recv_wait_sec;
static uint32_t recv_wait_ms, recv_wait_timeout_ms;
static uint32_t remain_ms, ms, old_ms;
static bool data_send_ok;
/*===========================================================================

                         Prototype

===========================================================================*/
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
FUNCTION cs_protocol_recv_event_process

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
static void cs_protocol_recv_event_process(cs_pt_send_def* send_def, uint8_t* recv_ptr, si_cs_pt_status_type* cs_status)
{
	cs_pt_send_def send = *send_def;
	switch(send)
	{	
		case CS_PT_S_LORA_PARSING_OTA_DATA_E:
		{
			uint8_t modem_argc = 0;
			char **argv;
			bool status = false;
			/* CS cmd parsing 시작 */
			modem_resp_parsing("\r", (char*)recv_ptr, &modem_argc, &argv, NULL, 0);
			/* parsing 종료 */
			/* CS cmd 처리 시작 */
			for(uint8_t idx = 0; idx < modem_argc; idx++)
			{
				//status = cliMain(argv[idx]);
				/* 동기방식으로 처리해야할 듯.. */
				MainTask_cli_messageput(argv[idx], true, &status);
			}
			/* 끝 */		

			/* finish data 전송 */
			cs_status->fin_send_ota_stat = (uint8_t)status;
			*send_def = CS_PT_S_LORA_OTA_SEND2SERVER;

			new_state = DATA_SEND;
			si.event = SI_SET_CMD_E;				
			// DBG_PRINT(TT_C_MAGENTA,"recv OTA stat:%d",cs_status->fin_send_ota_stat);
		}
		break;		
		case CS_PT_S_LORA_END:
		{
			/* 전송성공, 통신 시나리오 종료 */
			si.data_send_success = true;
			ret_state = SI_POWER_OFF_S;
			state = EXIT_S;
			si.event = SI_NONE_F;			
		}
		break;
		case CS_PT_S_RECV_BLE_WAKEUP_E:
		{
			/* BLE 깨워주는 이벤트 받고 실행한다음, 다시 다른 데이터 받으려고 대기하러감  */
			bool ble_adv_active;
			ble_adv_active = BLETask_adv_status_get();

			if(ble_adv_active == false)
			{
				BLETask_common_messageput(BLE_FAST_ADV_ENABLED_F, true);
			}
			// DBG_PRINT(TT_C_GREEN,"NETWORK BLE WAKEUP Evt, BLE_key_status:%s", ble_adv_active ? "Skip":"active");
			new_state = DATA_RECV;
			si.event = SI_SET_CMD_E;		
		}
		break;
		case CS_PT_S_MAX:
		{
			ret_state = SI_POWER_OFF_S;
			state = EXIT_S;
			si.event = SI_NONE_F;
		}
		break;
		default:
		{
			/* 처리 완료 후 다시 기다림 */
			new_state = DATA_RECV;
			si.event = SI_SET_CMD_E;
			// DBG_PRINT(TT_C_MAGENTA,"excetion err:%d",(int)send);
		}
		break;
	}
	/* 받은 데이터 분석 후 버퍼 초기화  */
	si.len = 0;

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
si_maj_type si_lora_send2server(void)
{
	memset(common_buf,0,sizeof(common_buf));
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
				messageput_network_common(NETWORK_LORAWAN_F, false);
				si.data_send_success = false;
				retry_count = 0;
				dummy_send_retry_count = 0;
				if(si.backup_cmd == SI_LORA_INFO_SEND_F)
				{
					send_def = CS_PT_S_LORA_INFO_SEND2SERVER; 
				}
				else
				{
					send_def = CS_PT_S_LORA_SEND2SERVER; 
				}
				resp_def = CS_PT_R_NONE;
				new_state = DATA_SEND;
				si.event = SI_SET_CMD_E;
				data_recv_wait_sec = 0;
				data_send_ok = false;
				/*cs protocol 관련 */
				cs_pt_status.fin_send_ota_stat = 0 ;
				break;
			//######################################################
			case DATA_SEND:
			//######################################################
			{
				// DBG_PRINT(TT_C_BLACK,"DATA_SEND,evt:%d,%d, data:%s",(int)si.event,(int)si.nw_result, si.resp_buffer);
				switch (si.event)
				{
					case SI_SET_CMD_E:
					{
						char databuff[96] = {0,};  /* [BLE-VEHICLE-ID] top-K 비콘 hex 수용 */
						uint16_t len = 0;
						/* 신버전 프로토콜 */
						if(make_cs_protocol(send_def, (uint8_t*)databuff, &len, cs_pt_status))
						{
							/*AT+SEND=9:12345678 */
							snprintf((char*)common_buf,sizeof(common_buf),"%d:%s", port_number, databuff);		
							/* packet send */
							messageput_network_cmd_reqeust(NETWORK_LORAWAN_DATA_SEND_F,(char*)common_buf,NULL);
						}
					}
						break;
					case SI_RESPONSE_FROM_NETWORK_F:
						switch(si.nw_result)
						{
							case NETWORK_PROCESS_WAIT:
								break;
							case NETWORK_PROCESS_BUSY:
							case NETWORK_PROCESS_INVALID:
							case NETWORK_PROCESS_FAIL:
							#if 0
							{
								new_state = DATA_RECV_WAIT;
								si.event = SI_SET_CMD_E;
							}
							#else
								if(retry_count < LORAWAN_DEFAULT_SEND_COUNT_MAX)
								{
									// DBG_PRINT(TT_C_RED,"DATA_SEND fail, retry:%d",retry_count);
									new_state = DATA_SEND;
									si.event = SI_SET_CMD_E;
									retry_count++;
								}
								else
									{
										/* [출차FIX] 재전송 max. 즉시 모뎀리셋(rejoin)은 세션/프레임 유실 →
										 *  단발 실패는 이 프레임만 포기·정상복귀(세션유지), 3회 연속 완전실패시에만 모뎀리셋. */
										retry_count = 0;
										SiTask_data_resend_status_set(true);
										if(++g_send_fail_streak >= 3)
										{
											g_send_fail_streak = 0;
											ret_state = SI_POWER_OFF_S;
											state = EXIT_S;
											si.event = SI_NONE_F;
											si.modem_reset = true;
										}
										else
										{
											new_state = DATA_RECV_WAIT;
											si.event = SI_SET_CMD_E;
										}
									}							
							#endif
								break;
							case NETWORK_PROCESS_OK:
							{
								data_send_ok = true;
									g_send_fail_streak = 0;
								/* [BLE-VEHICLE-ID] valid 소거는 capture가 매 점유스캔마다 갱신하므로 불필요(여기서 소거하면
								 *  0x0E 일반 프레임 전송 성공시에도 지워져 직후 0x13 빌드가 누락됨). 미소거 유지. */
								new_state = DATA_RECV_WAIT;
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
			case DATA_RECV:
			//######################################################
			{
				// DBG_PRINT(TT_C_MAGENTA,"DATA_RECV,evt:%d,%d, data:%s@@",(int)si.event,(int)si.nw_result, si.resp_buffer);
				switch (si.event)
				{
					case SI_SET_CMD_E:
					{
						char databuff[96] = {0,};  /* [BLE-VEHICLE-ID] top-K 비콘 hex 수용 */
						uint16_t len = 0;
						/* 신버전 프로토콜 */
						if(make_cs_protocol(CS_PT_S_LORA_DUMMY, (uint8_t*)databuff, &len, cs_pt_status))
						{
							/*AT+SEND=9:12345678 */
							snprintf((char*)common_buf,sizeof(common_buf),"%d:%s", port_number, databuff);		
							/* packet send */
							messageput_network_cmd_reqeust(NETWORK_LORAWAN_DATA_RECV_F,(char*)common_buf,NULL);
						}
					}
						break;
					case SI_RESPONSE_FROM_NETWORK_F:
						switch(si.nw_result)
						{
							case NETWORK_PROCESS_WAIT:
								break;
							case NETWORK_PROCESS_BUSY:
							{
								if(retry_count < SI_MODEM_RSET_REQ_COUNT_MAX)
								{
									new_state = DATA_RECV;
									si.event = SI_SET_CMD_E;
									retry_count++;
									// DBG_PRINT(TT_C_RED,"DATA_RECV BUSY, retry:%d",retry_count);
								}
							}
							break;
							case NETWORK_PROCESS_INVALID:
							case NETWORK_PROCESS_FAIL:
							#if 0
							{
								new_state = DATA_RECV_WAIT;
								si.event = SI_SET_CMD_E;	
							}
							#else
								if(retry_count < SI_MODEM_RSET_REQ_COUNT_MAX)
								{
									new_state = DATA_RECV;
									si.event = SI_SET_CMD_E;
									retry_count++;
									// DBG_PRINT(TT_C_RED,"DATA_RECV fail, retry:%d",retry_count);
								}
								else
								{
                                    ret_state = SI_POWER_OFF_S;
                                    state = EXIT_S;
                                    si.event = SI_NONE_F;											
									retry_count = 0;
									// DBG_PRINT(TT_C_RED,"DATA_RECV fail, max");
								}							
							#endif
								break;
							case NETWORK_PROCESS_OK:
							{
								if(si.net_cmd == NETWORK_LORAWAN_DATA_RECV_CB_E) // NETWORK_SERVER_SOCKET_DATA_RECV_WAIT_F
								{
									/* 데이터를 정상적으로 받았을 경우 */
									new_state = DATA_RECV_WAIT;
									si.event = SI_RESPONSE_FROM_NETWORK_F;
									si.nw_result = NETWORK_PROCESS_OK;
								}
								else
								{
									new_state = DATA_RECV_WAIT;
									si.event = SI_RESPONSE_FROM_NETWORK_F;	
									si.nw_result = NETWORK_PROCESS_OK;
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
			case DATA_RECV_WAIT:
			//######################################################
			{
				// DBG_PRINT(TT_C_BLACK,"DATA_RECV_WAIT,evt:%d,%d, data:%s",(int)si.event,(int)si.nw_result, si.resp_buffer);
				switch (si.event)
				{
					case SI_SET_CMD_E:
					{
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
						/* 시간 기다림  max 20sec */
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
							}

							/* 1000ms 마다 SI_thread 돌도록 수행 시킴 */
							si_recv_wait_timeout_timer_start(SI_RECV_WAIT_TIMER_TIMEOUT);
						}
						else
						{
							/* 타임아웃 발생  */
							si_recv_wait_timeout_timer_stop();
							if(dummy_send_retry_count < LORAWAN_DUMMY_SEND_RETRY_CNT_MAX)
							{
								/* DUMMY 재전송 2번 */
								dummy_send_retry_count++;
								new_state = DATA_RECV;
								si.event = SI_SET_CMD_E;
							}
							else
							{
								/* 센서 데이터 재전송 시도하기위하여 플래그 초기화 */
								SiTask_data_resend_status_set(true);
								si.modem_reset = true;
								ret_state = SI_POWER_OFF_S;
								state = EXIT_S;
								si.event = SI_NONE_F;								
							}							
							// DBG_PRINT(TT_C_GREEN,"SI_RECV_WAIT_E TIMEOUT, dummy retry:%d/%d",dummy_send_retry_count,LORAWAN_DUMMY_SEND_RETRY_CNT_MAX);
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
								// DBG_PRINT(TT_C_RED,"FAIL");
								// ret_state = SI_POWER_OFF_S;
								// state = EXIT_S;
								// si.event = SI_NONE_F;	
								break;

							case NETWORK_PROCESS_OK:
							{
								uint32_t len = 0;
								// DBG_PRINT(TT_C_BLACK,"RESP OK:%d",si.net_cmd);
								if(si.net_cmd == NETWORK_LORAWAN_DATA_RECV_CB_E) // NETWORK_SERVER_SOCKET_DATA_RECV_WAIT_F
								{
									retry_count = 0;
									si.net_cmd = NETWORK_NONE_F;
									len = ascii2bin((char*)si.resp_buffer,send_pkt);
									send_def = parsing_cs_protocol(send_pkt,len, common_buf,NULL);
									cs_protocol_recv_event_process(&send_def, common_buf, &cs_pt_status);
									// DBG_PRINT(TT_C_BLACK,"SI_RESPONSE_FROM_NETWORK_F->%s",si.resp_buffer);
									si_recv_wait_timeout_timer_stop();// 데이터 수신 시나리오가 완료되면 타이머는 멈춰야 함.
								}
								else
								{
									/* 타임아웃 발생하면 여기 예외처리 안해도되니 상관없는 영역임. */
									/* 어쨌든, 응답값이 와서 여기에 들어오게되면 다시 타이머를 시작하도록 함. */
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
				// DBG_PRINT(TT_C_BLACK,"EXIT_S OK");
				/* power off */
				messageput_network_common(NETWORK_POWER_OFF_F, false);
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




