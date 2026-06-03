/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*


					N W S _ I D L E    C O D E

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
/*===========================================================================

                         M A C R O

===========================================================================*/
#define AT_RSP_CREG_OK ",1"
/*===========================================================================

                         T Y P E   D E F

===========================================================================*/

/* minor states */
typedef enum
{
  	NONE_S,							// no state
  	ENTER_S,						// entering this state

	WAIT_CMD_S,					// WAIT_CMD_S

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
FUNCTION nwstate_idle

DESCRIPTION
    Minor State  
DEPENDENCIES
  

SIDE EFFECTS
  
===========================================================================*/
nw_maj_type nwstate_idle(void)
{
	//int net_event;
	ret_state = NW_NOSTATE_S;       /* don't assume a return state */
	new_state = state;
#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT)
	while( new_state != NONE_S ) 
	{
		//net_event  = net.event;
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
			case WAIT_CMD_S: 					//
			//######################################################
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
					//new_state = EXIT_S;
					ret_state = NW_OFF_S;
					state = EXIT_S;
					net.event = NETWORK_NONE_F;
					break;
				case NETWORK_CNUM_F:
					HAL_Delay(100);	
					if( send_at_cmd(NETWORK_CNUM_F, MODEM_CMD_BC95_CGSN, AT_DIR_WRITE, net.attach_buff, normal_rsp_msg_handler) )
					{
						set_rsp_timer(RSP_TIMEOUT_5SEC);
					}
					break;
				case NETWORK_RSSI_F:
					HAL_Delay(100);	
					if( send_at_cmd(NETWORK_RSSI_F, MODEM_CMD_BC95_CSQ, AT_DIR_NORMAL, NULL, normal_rsp_msg_handler) )
					{
						set_rsp_timer(RSP_TIMEOUT_5SEC);
					}				
					break;
				case NETWORK_TIME_F:
					HAL_Delay(100);	
					if( send_at_cmd(NETWORK_TIME_F, MODEM_CMD_BC95_CCLK, AT_DIR_READ, NULL, normal_rsp_msg_handler) )
					{
						set_rsp_timer(RSP_TIMEOUT_5SEC); 
					}						
					break;
				case NETWORK_NUESTATS_F:
				{
					HAL_Delay(100);	
					if( send_at_cmd(NETWORK_NUESTATS_F, MODEM_CMD_BC95_NNUESTATS, AT_DIR_NORMAL, NULL, normal_rsp_msg_handler) )
					{
						set_rsp_timer(RSP_TIMEOUT_5SEC);
					}					
				}
				break;
				case NETWORK_CGMR_F:
				{
					HAL_Delay(100);	
					if( send_at_cmd(NETWORK_CGMR_F, MODEM_CMD_BC95_CGMR, AT_DIR_NORMAL, NULL, normal_rsp_msg_handler) )
					{
						set_rsp_timer(RSP_TIMEOUT_5SEC);
					}						
				}
				break;
				case NETWORK_SERVER_SOCKET_F:
					ret_state = NW_SOCKET_S;
					state = EXIT_S;
					net.event = NETWORK_NONE_F;
					break;					
				case NETWORK_SERVER_HTTP_F:
					ret_state = NW_HTTP_S;
					state = EXIT_S;
					net.event = NETWORK_NONE_F;
					break;							
				case NETWORK_DATA_RECEIVE_E:
					break;
					
				case NETWORK_CMD_PROCESS_OK_E:
					network_state_timer_stop();	// set_rsp_timer & set_rsp_timer stop
					response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX,net.modem_resp.state_cmd, NETWORK_PROCESS_OK);
					break;

				case NETWORK_CMD_RSP_TIMEOUT_E:
				case NETWORK_CMD_PROCESS_NOTOK_E:
					/*실패 메시지 전달하고 IDLE 빠져나옴.*/
					network_state_timer_stop();	// set_rsp_timer & set_rsp_timer stop
					response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX,net.modem_resp.state_cmd, NETWORK_PROCESS_FAIL);
					new_state = WAIT_CMD_S;
					net.event = NETWORK_POWER_OFF_F;	
					break;
				default:
					{
//						int temp_cmd = NETWORK_NUM_COMMANDS;
						////NETWORK_MSG_DEBUG("Unknown Event (%d/%d) ",net_event,temp_cmd,MSG_NONE);
						invalid_si_req(net.event);
					}
					break;
			}			
					break;

			//######################################################
			case EXIT_S:      		    
			//######################################################
				////NETWORK_MSG_DEBUG("EXIT_S:%d", net_event, MSG_NONE, MSG_NONE);
				state = ENTER_S;
				ret_state = NW_POP_S;
				break;	
			//######################################################      				
			default:
			//######################################################      							
				////NETWORK_MSG_DEBUG( "Bad state 0x%x", state, MSG_NONE, MSG_NONE );
				new_state = EXIT_S;
				break;
		}
		if(new_state != NONE_S)
		{	
			/* if changes minor state, then Timer stop (at cmd timer valid just in current state) */
			network_state_timer_stop();	// set_rsp_timer & set_rsp_timer stop
		}
	}

#endif /* WIRELESS_MODEL_TYPE_NBIoT */
	return ret_state;
}
/*===========================================================================
FUNCTION nwstate_idle_lora

DESCRIPTION
    Minor State  
DEPENDENCIES


SIDE EFFECTS

===========================================================================*/
nw_maj_type nwstate_idle_lora(void)
{
	//int net_event;
	ret_state = NW_NOSTATE_S;       /* don't assume a return state */
	new_state = state;
#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172)
	while( new_state != NONE_S ) 
	{
		//net_event  = net.event;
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
			case WAIT_CMD_S: 					//
			//######################################################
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
					//new_state = EXIT_S;
					ret_state = NW_OFF_S;
					state = EXIT_S;
					net.event = NETWORK_NONE_F;
					break;
				case NETWORK_LORAWAN_F:
					ret_state = NW_LORAWAN_S;
					state = EXIT_S;
					net.event = NETWORK_NONE_F;
					break;					
				case NETWORK_DATA_RECEIVE_E:
					break;
					
				case NETWORK_CMD_PROCESS_OK_E:
					network_state_timer_stop();	// set_rsp_timer & set_rsp_timer stop
					response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX,net.modem_resp.state_cmd, NETWORK_PROCESS_OK);
					break;

				case NETWORK_CMD_RSP_TIMEOUT_E:
				case NETWORK_CMD_PROCESS_NOTOK_E:
					/*실패 메시지 전달하고 IDLE 빠져나옴.*/
					network_state_timer_stop();	// set_rsp_timer & set_rsp_timer stop
					response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX,net.modem_resp.state_cmd, NETWORK_PROCESS_FAIL);
					new_state = WAIT_CMD_S;
					net.event = NETWORK_POWER_OFF_F;	
					break;
				default:
					{
//						int temp_cmd = NETWORK_NUM_COMMANDS;
						////NETWORK_MSG_DEBUG("Unknown Event (%d/%d) ",net_event,temp_cmd,MSG_NONE);
						invalid_si_req(net.event);
					}
					break;
			}			
					break;

			//######################################################
			case EXIT_S:      		    
			//######################################################
				////NETWORK_MSG_DEBUG("EXIT_S:%d", net_event, MSG_NONE, MSG_NONE);
				state = ENTER_S;
				ret_state = NW_POP_S;
				break;	
			//######################################################      				
			default:
			//######################################################      							
				////NETWORK_MSG_DEBUG( "Bad state 0x%x", state, MSG_NONE, MSG_NONE );
				new_state = EXIT_S;
				break;
		}
		if(new_state != NONE_S)
		{	
			/* if changes minor state, then Timer stop (at cmd timer valid just in current state) */
			network_state_timer_stop();	// set_rsp_timer & set_rsp_timer stop
		}
	}

#endif /* WIRELESS_MODEL_TYPE_NBIoT */
	return ret_state;
}





