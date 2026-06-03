/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*


					N W S _ S O C K E T    C O D E

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

  Copyright (c) 2022 by CS INCORPORATED.
  All Rights Reserved.
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/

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
#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172)
/*===========================================================================

                         M A C R O

===========================================================================*/
#define LORA_BUSY_WAIT_MS 10000//5000
#define LORA_ERROR_WAIT_MS 2000//5000
/*===========================================================================

                         T Y P E   D E F

===========================================================================*/

/* minor states */
typedef enum
{
	NONE_S,							// no state
	/* Receive NETWORK_SERVER_PPP_OPEN_F from SI in nwsidle.c */
	ENTER_S,						// entering this state
	WAIT_CMD_S,						// wait CMD
	
	LORAWAN_SEND_S,						// 소켓 상태 조회 
	LORAWAN_RECV_S,						// 소켓 생성 

	EXIT_S							// exiting
} min_type;



/*===========================================================================

                         Global Variable

===========================================================================*/

/*===========================================================================

                         Local Variable

===========================================================================*/
static min_type state = ENTER_S;   	// entry state
static min_type new_state;         	// new state if any
static nw_maj_type ret_state;      	// return state
static bool rsp_timer_cmd_wait;
static bool rsp_error_check;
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

                        Shared Func.

===========================================================================*/
/*===========================================================================
FUNCTION nwstate_socket

DESCRIPTION
    Minor State  
DEPENDENCIES
  

SIDE EFFECTS
===========================================================================*/
nw_maj_type nwstate_lorawan(void)
{
	//int net_event;
	ret_state = NW_NOSTATE_S;       /* don't assume a return state */
	new_state = state;
	while( new_state != NONE_S ) 
	{
//		net_event = net.event;
		state = new_state;
		new_state = NONE_S;
		// DBG_PRINT(TT_C_BLACK,"nwstate_lorawan, state:%d",(int)state);
		switch ( state ) 
		{
			//######################################################
			case ENTER_S:      		    
			//######################################################
				//teraterm_debugPrintf(DBG_LV_NORMAL,__FILE__,__LINE__,NULL,"ENTER_S:%d", net_event);
				network_state_timer_stop();	// set_rsp_timer & set_rsp_timer stop
				new_state = WAIT_CMD_S;
				net.event = NETWORK_NONE_F;
				rsp_timer_cmd_wait = false;
			break;				 
			//######################################################
			case WAIT_CMD_S: 					// wait CMD
			//######################################################
			{
				//teraterm_debugPrintf(DBG_LV_NORMAL,__FILE__,__LINE__,NULL,"WAIT_CMD_S:%d", net_event);
				// DBG_PRINT(TT_C_BLACK,"WAIT_CMD_S, evt:%d",(int)net.event);
				switch(net.event)
				{
				//******************************************************************					
					case NETWORK_NONE_F:// 발생 된 이벤트가 무시하고 넘어가도 되는 곳
					case NETWORK_RECV_F:
					case NETWORK_IDLE_RECV_F:	
						break;
				//******************************************************************
				//******************************************************************
					case NETWORK_POWER_OFF_F:	// All state must process this cmd!!
					case NETWORK_POWER_RESET_F:
				//******************************************************************						
						ret_state = NW_OFF_S;
						state = EXIT_S;
						net.event = NETWORK_NONE_F;
						break;
					case NETWORK_LORAWAN_RSSI_F:
					{
						if (send_at_cmd(NETWORK_LORAWAN_RSSI_F, MODEM_CMD_RAK3172_RSSI, AT_DIR_READ, net.attach_buff, normal_rsp_msg_handler))
						{
							set_rsp_timer(RSP_TIMEOUT_3SEC);
						}						
					}
					break;
					case NETWORK_LORAWAN_SNR_F:
					{
						if (send_at_cmd(NETWORK_LORAWAN_SNR_F, MODEM_CMD_RAK3172_SNR, AT_DIR_READ, net.attach_buff, normal_rsp_msg_handler))
						{
							set_rsp_timer(RSP_TIMEOUT_3SEC);
						}		
					}
					break;
					case NETWORK_LORAWAN_DATA_SEND_F:
						if (send_at_cmd(NETWORK_LORAWAN_DATA_SEND_F, MODEM_CMD_RAK3172_SEND, AT_DIR_WRITE, net.attach_buff, normal_rsp_msg_handler))
						{
							set_rsp_timer(RSP_TIMEOUT_20SEC);
							rsp_timer_cmd_wait = true;
						}					
						break;
					case NETWORK_LORAWAN_DATA_RECV_F:
						if (send_at_cmd(NETWORK_LORAWAN_DATA_RECV_F, MODEM_CMD_RAK3172_SEND_RECV, AT_DIR_WRITE, net.attach_buff, normal_rsp_msg_handler))
						{
							set_rsp_timer(RSP_TIMEOUT_20SEC);
							rsp_timer_cmd_wait = true;
						}					
						break;				
					case NETWORK_LORAWAN_DATA_RECV_CB_E:
					{
						/* 여기서 보내는게 맞음. */
						response_for_SI_req((uint8_t*)net.RxEvt_buff, MODEM_AT_SENDBUFF_MAX,NETWORK_LORAWAN_DATA_RECV_CB_E, NETWORK_PROCESS_OK);
						DBG_PRINT(TT_C_BLACK,"NETWORK_LORAWAN_DATA_RECV_CB_E");
					}
					break;						
					case NETWORK_CMD_PROCESS_OK_E:
						network_state_timer_stop();	// set_rsp_timer & set_rsp_timer stop
						response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX,net.modem_resp.state_cmd, NETWORK_PROCESS_OK);
						/* AT_BUSY_ERROR 때문에 5~ 10초정도 딜레이 줘야함. */
						// if(rsp_timer_cmd_wait)
						// {
						// 	osDelay(LORA_BUSY_WAIT_MS);
						// }
						break;
					case NETWORK_CMD_PROCESS_BUSY_E:
					{
						network_state_timer_stop();	// set_rsp_timer & set_rsp_timer stop
						/* LoRa모듈 쉬는 시간 줌.*/
						DBG_PRINT(TT_C_RED,"LoRa BUSY check, wait %d[Sec]",LORA_BUSY_WAIT_MS/1000);
						response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX,net.modem_resp.state_cmd, NETWORK_PROCESS_BUSY);
						osDelay(LORA_BUSY_WAIT_MS);


						//스테이트는 유지하다가 더이상 커맨드가 안 올경우 종료 
						if(rsp_timer_cmd_wait)
						{
							DBG_PRINT(TT_C_BLACK,"rsp_timer_cmd_wait");
							// set_rsp_timer(RSP_TIMEOUT_3SEC);
							// rsp_timer_cmd_wait = false;
						}	
						else
						{
							new_state = EXIT_S;
							net.event = NETWORK_POWER_OFF_F;
						}	
					}
					break;
					case NETWORK_CMD_PROCESS_NOTOK_E:
					{
						rsp_error_check = true;
					}
					case NETWORK_CMD_RSP_TIMEOUT_E:
					{
						network_state_timer_stop();	// set_rsp_timer & set_rsp_timer stop
						if(rsp_error_check)
						{
							rsp_error_check = false;
							osDelay(LORA_ERROR_WAIT_MS);
						}
						response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX,net.modem_resp.state_cmd, NETWORK_PROCESS_FAIL);

						//스테이트는 유지하다가 더이상 커맨드가 안 올경우 종료 
						if(rsp_timer_cmd_wait)
						{
							DBG_PRINT(TT_C_BLACK,"rsp_timer_cmd_wait, evtNo:%d",(int)net.event);
						}	
						else
						{
							new_state = EXIT_S;
							net.event = NETWORK_POWER_OFF_F;
						}	
					}
						break;
					default:
						{
							invalid_si_req(net.event);
						}
						break;
				}
					
			}
				break;
			//######################################################
			case EXIT_S:      		    
			//######################################################			
				state = ENTER_S;
				ret_state = NW_POP_S;
				break;	
			//######################################################      				
			default:
			//######################################################      							
				//MSG_ERROR( "Bad state 0x%x", state, MSG_NONE, MSG_NONE );
				new_state = EXIT_S;
				break;

		}
		if(new_state != NONE_S)
		{	
			/* if changes minor state, then Timer stop (at cmd timer valid just in current state) */
			network_state_timer_stop();	// set_rsp_timer & set_rsp_timer stop
		}
}

	return ret_state;
}

#endif /*(WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT)*/





