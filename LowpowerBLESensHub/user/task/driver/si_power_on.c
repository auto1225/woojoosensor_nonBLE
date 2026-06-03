/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*


					SI_POWER_ON    C O D E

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


/*===========================================================================

                         T Y P E   D E F

===========================================================================*/

/* minor states */
typedef enum
{
  	NONE_S,
  	ENTER_S,
  	
  	POWER_ON,
  	
  	
	POWER_OFF,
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
static bool backup_usim_suspension_status;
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
FUNCTION next_major_state_select

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
si_maj_type next_major_state_select(si_name_type event)
{
	si_maj_type ret = SI_POP_S;
	switch (event)
	{
	case SI_CNUM_F:
		ret = SI_GETINFO_S;
		break;
	case SI_RSSI_F:
		ret = SI_GETINFO_S;
		break;
	case SI_TIME_F:
		ret = SI_GETINFO_S;		
		break;
	case SI_NVR_SERIAL_F:
		ret = SI_GETINFO_S;	
		break;
	case SI_NUESTATS_F:		
		ret = SI_GETINFO_S;	
		break;
	case SI_CGMR_F:
		ret = SI_GETINFO_S;	
		break;
	case SI_DETACH_F:
		ret = SI_POWER_OFF_S;
		break;
	case SI_ATTACH_F:
		ret = SI_POWER_OFF_S;
		break;
	case SI_USIM_DEACTIVATION_F:	// 시나리오 바로 종료
		ret = SI_POWER_OFF_S;
		break;
	case SI_SOCKET_DATA_SEND_F:
		ret = SI_SOCKET_SEND2SERVER_S;
		break;
	case SI_REMS_HTTP_DATA_SEND_F:
		ret = SI_REMS_HTTP_SEND2SERVER_S;
		break;		
	case SI_FOTA_F:
		ret = SI_OTAPROCESS_S;
		break;			
	case SI_LGUPLUS_SOCKET_DATA_SEND_F:
		ret = SI_SOCKET_SEND2SERVER_S;
		break;
	case SI_LGUPLUS_DFOTA_F:
		ret = SI_POWER_OFF_S;
	break;
	case SI_LORA_JOIN_F:
		ret = SI_POWER_OFF_S;
		break;
	case SI_LORA_RSSI_F:
		ret = SI_GETINFO_S;
		break;
	case SI_LORA_DATA_SEND_F:
		ret = SI_LORA_SEND2SERVER_S;
		break;
	case SI_LORA_INFO_SEND_F:
		ret = SI_LORA_SEND2SERVER_S;
		break;
	case SI_LORA_RF_TEST_F:
		ret = SI_TEST_S;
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
FUNCTION si_power_on

DESCRIPTION
	Minor State
DEPENDENCIES


SIDE EFFECTS

===========================================================================*/
si_maj_type si_power_on(void)
{
	//int si_event;
	ret_state = SI_NOSTATE_S;      //don't assume a return state
	new_state = state;

	while (new_state != NONE_S)
	{
//		si_event = si.event;
		state = new_state;
		new_state = NONE_S;
		switch (state)
		{
			//######################################################
			case ENTER_S:
			//######################################################
				// DBG_PRINT(TT_C_BLACK,"ENTER_S:%d", si.event);
				new_state = POWER_ON;
				si.event = SI_SET_CMD_E;
				break;
			case POWER_ON:
			{
				// DBG_PRINT(TT_C_BLACK,"POWER_ON:%d", si.event);
				switch (si.event)
				{
				case SI_SET_CMD_E:
				{
					bool usim_Termination = false;// 유심 해지
					bool usim_suspension = false; // 유심 일시정지 
					
					if(si.modem_reset)
					{
						network_modem_reset_flag_set(true);
						si.modem_reset = false;
					}
					/* 해지 또는 일시정지 상태일 경우 시나리오 종료하도록함, 단! "SI_USIM_DEACTIVATION_F" 메시지가 들어오면 네트워크 동작 시작함  */
					network_usim_status(&usim_Termination, &usim_suspension);
					if( ((usim_Termination == true) || (usim_suspension == true)) && (si.req_cmd != SI_USIM_DEACTIVATION_F) )
					{
						if(usim_Termination)
						{
							LGUPLUS_TEST_PRINT("Terminated Status");
						}
						else
						if(usim_suspension)
						{
							LGUPLUS_TEST_PRINT("Suspension Status");
						}
						ret_state = SI_POWER_OFF_S;
						state = EXIT_S;
						si.event = SI_NONE_F;
					}
					/* CS서버 또는 LWM2M서버 접속할지 경로 설정 */
					else if(si.req_cmd == SI_LGUPLUS_DFOTA_F)
					{
						messageput_network_common(NETWORK_LWM2M_DFOTA_E, false);
					}
					/* 망 OFF설정 */
					else if(si.req_cmd == SI_DETACH_F)
					{
						messageput_network_common(NETWORK_MODEM_DETACH_E, false);
					}
					else if(si.req_cmd == SI_ATTACH_F)
					{
						messageput_network_common(NETWORK_MODEM_ATTACH_E, false);
					}
					else
					{
						messageput_network_common(NETWORK_POWER_ON_F, false);
						/* 일시정지상태를 확인하고 망상태만 확인하고 다시 안테나 끄도록 설정하는 기능 */
						if( (usim_suspension == false) && (backup_usim_suspension_status == true) )
						{
							backup_usim_suspension_status = false;
							MainTask_net_usim_suspension_messageput(false);
						}
					}
				}
					break;
				case SI_RESPONSE_FROM_NETWORK_F:
					switch(si.nw_result)
					{	
						/* 유심이 해지 또는 일시정지 상태 일경우에 리턴 스테이트는 무조건 power off로 가야함  */
						case NETWORK_PROCESS_TERMINATION: // 해지
						{
							ret_state = SI_POWER_OFF_S;
							state = EXIT_S;
							si.event = SI_NONE_F;		
							// EVT_PRINT("USIM termination");			
							MainTask_common_messageput(MAIN_NETWORK_TERMINATION_INIT_F);	
						}
						break;
						case NETWORK_PROCESS_SUSPENSION: // 일시정지
						{
							ret_state = SI_POWER_OFF_S;
							state = EXIT_S;
							si.event = SI_NONE_F;			
							// EVT_PRINT("USIM suspension, reset period set start");		
							MainTask_net_usim_suspension_messageput(true);	
							backup_usim_suspension_status = true;	
							si.modem_reset = true;
						}
						break;
						case NETWORK_PROCESS_DETACH:
						{
							MainTask_common_data_messageput(MAIN_NETWORK_DETACH_RESULT_F, true, 0);
							ret_state = SI_POWER_OFF_S;
							state = EXIT_S;
							si.event = SI_NONE_F;								
						}
						break;
						case NETWORK_PROCESS_BUSY:
						case NETWORK_PROCESS_WAIT:
							break;
						case NETWORK_PROCESS_INVALID:
						case NETWORK_PROCESS_FAIL:
							ret_state = SI_POWER_OFF_S;
							state = EXIT_S;
							si.event = SI_NONE_F;
							break;

						case NETWORK_PROCESS_OK:
						{
							ret_state = next_major_state_select(si.req_cmd);
							state = EXIT_S;
							si.event = SI_NONE_F;
						}
						break;
							
						default:
							break;
					}
					break;
				case SI_CMD_RSP_TIMEOUT_E:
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
				// DBG_PRINT(TT_C_BLACK,"EXIT_S:%d", si.event);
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

/*===========================================================================
FUNCTION si_lora_power_on

DESCRIPTION
	Minor State
DEPENDENCIES


SIDE EFFECTS

===========================================================================*/
si_maj_type si_lora_power_on(void)
{
	//int si_event;
	ret_state = SI_NOSTATE_S;      //don't assume a return state
	new_state = state;

	while (new_state != NONE_S)
	{
//		si_event = si.event;
		state = new_state;
		new_state = NONE_S;
		switch (state)
		{
			//######################################################
			case ENTER_S:
			//######################################################
				// teraterm_debugPrintf(DBG_LV_NORMAL,__FILE__,__LINE__,NULL,"ENTER_S:%d", si.event);
				new_state = POWER_ON;
				si.event = SI_SET_CMD_E;
				break;
			case POWER_ON:
			{
				// teraterm_debugPrintf(DBG_LV_NORMAL,__FILE__,__LINE__,NULL,"POWER_ON:%d", si.event);
				switch (si.event)
				{
				case SI_SET_CMD_E:
				{
					if(si.modem_reset)
					{
						network_modem_reset_flag_set(true);
						si.modem_reset = false;
					}
					messageput_network_common(NETWORK_POWER_ON_F, false);
				}
					break;
				case SI_RESPONSE_FROM_NETWORK_F:
					switch(si.nw_result)
					{
						case NETWORK_PROCESS_BUSY:
						case NETWORK_PROCESS_WAIT:
						{
							// DBG_PRINT(TT_C_BLACK,"Wait for serial test success");
						}
							break;
						case NETWORK_PROCESS_INVALID:
						case NETWORK_PROCESS_FAIL:
						{
							// DBG_PRINT(TT_C_BLACK,"Fail state stop");
							si.event = SI_NONE_F;
							new_state = EXIT_S;
						}
							break;

						case NETWORK_PROCESS_OK:
							state = EXIT_S;
							si.event = SI_NONE_F;
							ret_state = next_major_state_select(si.req_cmd);
							break;
						default:
							break;
					}
					break;
				case SI_CMD_RSP_TIMEOUT_E:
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
				// teraterm_debugPrintf(DBG_LV_NORMAL,__FILE__,__LINE__,NULL,"EXIT_S");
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


