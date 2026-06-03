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
#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT)
/*===========================================================================

                         M A C R O

===========================================================================*/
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
	
	SOCKET_SACN_S,						// 소켓 상태 조회 
	SOCKET_CR_S,						// 소켓 생성 
	SOCKET_OPEN_S,						// 소켓 연결 
	SOCKET_DATA_SEND_S,					// 데이터 전송 
	SOCKET_CLOSE_S,						// 소켓 연결 종료 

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
nw_maj_type nwstate_socket(void)
{
	//int net_event;
	ret_state = NW_NOSTATE_S;       /* don't assume a return state */
  	new_state = state;

	while( new_state != NONE_S ) 
	{
//		net_event = net.event;
		state = new_state;
		new_state = NONE_S;
		switch ( state ) 
		{
			//######################################################
			case ENTER_S:      		    
			//######################################################
				//teraterm_debugPrintf(DBG_LV_NORMAL,__FILE__,__LINE__,NULL,"ENTER_S:%d", net_event);
				network_state_timer_stop();	// set_rsp_timer & set_rsp_timer stop
				new_state = WAIT_CMD_S;
				net.event = NETWORK_NONE_F;
			break;				 
			//######################################################
			case WAIT_CMD_S: 					// wait CMD
			//######################################################
			{
				bool uart_error = false;
				//teraterm_debugPrintf(DBG_LV_NORMAL,__FILE__,__LINE__,NULL,"WAIT_CMD_S:%d", net_event);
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
						//new_state = EXIT_S; // IDLE에서 하
						ret_state = NW_OFF_S;
						state = EXIT_S;
						net.event = NETWORK_NONE_F;
						break;
					case NETWORK_SERVER_DISABLE_IoT_RD:
						if (send_at_cmd(NETWORK_SERVER_DISABLE_IoT_RD, MODEM_CMD_BC95_QREGSWT, AT_DIR_READ, NULL, normal_rsp_msg_handler))
						{
							set_rsp_timer(RSP_TIMEOUT_10SEC);
						}		
						else
						{
							uart_error = true;
						}			
						break;						
					case NETWORK_SERVER_DISABLE_IoT:
						if (send_at_cmd(NETWORK_SERVER_DISABLE_IoT, MODEM_CMD_BC95_QREGSWT, AT_DIR_WRITE, net.attach_buff, normal_rsp_msg_handler))
						{
							set_rsp_timer(RSP_TIMEOUT_10SEC);
						}		
						else
						{
							uart_error = true;
						}			
						break;
					case NETWORK_SERVER_SOCKET_SCAN_F:
						/* IP 확인  */
						if (send_at_cmd(NETWORK_SERVER_SOCKET_SCAN_F, MODEM_CMD_BC95_CGPADDR, AT_DIR_NORMAL, NULL, normal_rsp_msg_handler))
						{
							set_rsp_timer(RSP_TIMEOUT_10SEC);
						}
						else
						{
							uart_error = true;
						}											
						break;
					case NETWORK_SERVER_SOCKET_CR_F:
						/* 소켓 생성 */					
						HAL_Delay(100);	
						if (send_at_cmd(NETWORK_SERVER_SOCKET_CR_F, MODEM_CMD_BC95_NSOCR, AT_DIR_WRITE, net.attach_buff, normal_rsp_msg_handler))
						{
							set_rsp_timer(RSP_TIMEOUT_20SEC);// 회사 내부망 도메인을 가지고 소켓 생성을 하였는데 응답이 오기 까지  1 ~ 10초정도 걸림
							rsp_timer_cmd_wait = true;
						}
						else
						{
							uart_error = true;
						}											
						break;						
					case NETWORK_SERVER_SOCKET_OPEN_F:
						/* 소켓 연결  */
						HAL_Delay(500);
						if (send_at_cmd(NETWORK_SERVER_SOCKET_OPEN_F, MODEM_CMD_BC95_NSOCO, AT_DIR_WRITE, net.attach_buff, normal_rsp_msg_handler))
						{
							set_rsp_timer(RSP_TIMEOUT_10SEC);
							rsp_timer_cmd_wait = true;
						}
						else
						{
							uart_error = true;
						}											
						break;
					case NETWORK_SERVER_SOCKET_TCP_DATA_SEND_F:
						/* 소켓 데이터 전송 - max 1500 byte*/
						HAL_Delay(500);	
						if (send_at_cmd(NETWORK_SERVER_SOCKET_TCP_DATA_SEND_F, MODEM_CMD_BC95_NSOSD, AT_DIR_WRITE, net.attach_buff, normal_rsp_msg_handler))
						{
							set_rsp_timer(RSP_TIMEOUT_30SEC);
						}
						else
						{
							uart_error = true;
						}											
						break;		
					case NETWORK_SERVER_SOCKET_UDP_DATA_SEND_F:
						/* 소켓 데이터 전송 - max 1300 byte*/
						HAL_Delay(500);	
						if (send_at_cmd(NETWORK_SERVER_SOCKET_UDP_DATA_SEND_F, MODEM_CMD_BC95_NSOST, AT_DIR_WRITE, net.attach_buff, normal_rsp_msg_handler))
						{
							set_rsp_timer(RSP_TIMEOUT_30SEC);
						}
						else
						{
							uart_error = true;
						}											
						break;								
					case NETWORK_SERVER_SOCKET_DATA_RECV_WAIT_F:
						// DBG_PRINT(TT_C_MAGENTA,"socket_recv req:%s",net.attach_buff);
						if (send_at_cmd(NETWORK_SERVER_SOCKET_DATA_RECV_WAIT_F, MODEM_CMD_BC95_NSORF, AT_DIR_WRITE, net.attach_buff, socket_recv_msg_handler))
						{
							set_rsp_timer(RSP_TIMEOUT_5SEC);
						}
						else
						{
							uart_error = true;
						}											
						break;	
					case NETWORK_SERVER_SOCKET_CLOSE_F:
						/* 소켓 연결 종료 */
						HAL_Delay(100);
						if (send_at_cmd(NETWORK_SERVER_SOCKET_CLOSE_F, MODEM_CMD_BC95_NSOCL, AT_DIR_WRITE, net.attach_buff, normal_rsp_msg_handler))
						{
							set_rsp_timer(RSP_TIMEOUT_10SEC);
						}
						else
						{
							uart_error = true;
						}											
						break;			
					case NETWORK_SERVER_SOCKET_CLOSE_E:
					{
						/* 소켓 연결 종료 인터럽트 이벤트 */
						//teraterm_debugPrintf(DBG_LV_NORMAL,__FILE__,__LINE__,NULL,"socket close event");//,MSG_NONE,MSG_NONE,MSG_NONE);
						response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX,NETWORK_SERVER_SOCKET_CLOSE_E, NETWORK_PROCESS_OK);						
					}
					break;						
					case NETWORK_DATA_RECEIVE_E:
					{
						// DBG_PRINT(TT_C_BLACK,"NETWORK_DATA_RECEIVE_E");
						network_state_timer_stop();	// set_rsp_timer & set_rsp_timer stop
						response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX,NETWORK_DATA_RECEIVE_E, NETWORK_PROCESS_OK);
					}
						break;
					case NETWORK_CMD_PROCESS_OK_E:
						network_state_timer_stop();	// set_rsp_timer & set_rsp_timer stop
						response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX,net.modem_resp.state_cmd, NETWORK_PROCESS_OK);
						break;

					case NETWORK_CMD_PROCESS_NOTOK_E:
					case NETWORK_CMD_RSP_TIMEOUT_E:
					{
						network_state_timer_stop();	// set_rsp_timer & set_rsp_timer stop
						response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX,net.modem_resp.state_cmd, NETWORK_PROCESS_FAIL);

						//스테이트는 유지하다가 더이상 커맨드가 안 올경우 종료 
						if(rsp_timer_cmd_wait)
						{
							set_rsp_timer(RSP_TIMEOUT_3SEC);
							rsp_timer_cmd_wait = false;
						}	
						else
						{
							new_state = EXIT_S;
							net.event = NETWORK_POWER_OFF_F;
						}	
					}
						break;
					case NETWORK_WAIT_MSG_E:
					{
						network_state_timer_stop();	// set_rsp_timer & set_rsp_timer stop
						response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX, NETWORK_WAIT_MSG_E, NETWORK_PROCESS_WAIT);
					}
						break;
					default:
						{
							//NETWORK_MSG_DEBUG("Unknown Event (%d/%d) ",net_event,temp_cmd,MSG_NONE);
							invalid_si_req(net.event);
						}
						break;
				}
				
				if(uart_error)
				{
					// DBG_PRINT(TT_C_BLACK,"UART ERROR");
					set_rsp_timer(RSP_TIMEOUT_1SEC);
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
