/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*

							si_lora_getinfo.c

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

    Created on: 2024. 4. 30.
    Author: songkw
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/
#include "user_common.h"
/*===========================================================================

								M A C R O

===========================================================================*/
#define SI_THREAD_WAIT_FOR_SETTING_MS 1000 // si 우선순위가 높아서 값을 받아와도 다른 타스크로 천이를 못하므로 할 수 있는 시간을 줌
#define SI_GETINFO_RETRY_CNT_MAX 3
/*===========================================================================

								T Y P E   D E F

===========================================================================*/
/* minor states */
typedef enum
{
  	NONE_S,
  	ENTER_S,

  	RSSI_S,
	SNR_S,
  	
  	EXIT_S
} min_type;
/*===========================================================================

								Local Variable

===========================================================================*/
static min_type state = ENTER_S;   	// entry state
static min_type new_state;          // new state if any
static si_maj_type ret_state;      	// return state
static uint8_t retry_cnt;
static bool read_rssi;
/*===========================================================================

								Variable

===========================================================================*/
/*===========================================================================

								callback Func.

===========================================================================*/
/*===========================================================================

								Local Func.

===========================================================================*/

/*===========================================================================

								Shared Func.

===========================================================================*/

/*===========================================================================
FUNCTION si_lora_getinfo

DESCRIPTION
	Minor State
DEPENDENCIES


SIDE EFFECTS

===========================================================================*/

si_maj_type si_lora_getinfo(void)
{
	uint8_t modem_argc = 0;
	char **argv;
	ret_state = SI_NOSTATE_S;      //don't assume a return state
	new_state = state;
	while (new_state != NONE_S)
	{
		//si_event = si.event;
		state = new_state;
		new_state = NONE_S;
		switch (state)
		{
			//######################################################
			case ENTER_S:
			//######################################################
				// DBG_PRINT(TT_C_BLACK, "ENTER_S");
				messageput_network_common(NETWORK_LORAWAN_F, false);
				si.event = SI_SET_CMD_E;
				switch (si.req_cmd)
				{
					case SI_LORA_RSSI_F:
						new_state = RSSI_S;
						break;
					default:
						new_state = EXIT_S;
						si.event = SI_NONE_F;
						break;
				}
				break;

			//######################################################
			case RSSI_S:
			//######################################################
			{
				// DBG_PRINT(TT_C_BLACK, "RSSI_S,%d",si.event);
				switch (si.event)
				{
					case SI_SET_CMD_E:
						messageput_network_common(NETWORK_LORAWAN_RSSI_F, false);
						break;
					case SI_RESPONSE_FROM_NETWORK_F:
						switch(si.nw_result)
						{
							case NETWORK_PROCESS_WAIT:
							case NETWORK_PROCESS_BUSY:
								break;
							case NETWORK_PROCESS_INVALID:
							case NETWORK_PROCESS_FAIL:
								/* ui 또는 alarm으로 실패 메시지 전송 */ 
								if(si.ui_req_check)
								{
									//ui_data_request_done(UI_RSSI_F,false,NULL);
								}
								ret_state = SI_POWER_OFF_S;
								state = EXIT_S;
								si.event = SI_NONE_F;
								break;

							case NETWORK_PROCESS_OK:
							{
								/* AT+RSSI=0\r\n
									AT+SNR=0\r\n*/
								// memcpy(origin,si.resp_buffer,si.len);
								modem_resp_parsing("=\r\n", (char*)si.resp_buffer, &modem_argc, &argv, NULL, 0);
								if(modem_argc >=1)
								{
									si.lora_rssi = strtol(argv[1], NULL, 10);
									new_state = SNR_S;							
									si.event = SI_SET_CMD_E;
									read_rssi = true;
								}
								else
								{
									new_state = RSSI_S;							
									si.event = SI_CMD_RSP_TIMEOUT_E;
								}								
							}
								break;
							default:
								break;
						}
						break;
					case SI_CMD_RSP_TIMEOUT_E:
						if(retry_cnt < SI_GETINFO_RETRY_CNT_MAX)
						{
							/* 재 요청 */
							new_state = RSSI_S;							
							si.event = SI_SET_CMD_E;
							retry_cnt++;
							//teraterm_debugPrintf(DBG_LV_NORMAL,__FILE__,__LINE__,TT_C_RED,"retry cnt %d, timeout",retry_cnt);
						}
						else
						{
							retry_cnt = 0;
							ret_state = SI_POWER_OFF_S;
							state = EXIT_S;
							si.event = SI_NONE_F;
							//teraterm_debugPrintf(DBG_LV_NORMAL,__FILE__,__LINE__,TT_C_RED,"retry cnt max, timeout");
						}
						break;				
					default:
						break;
				}
			}
				break;
			//######################################################
			case SNR_S:
			//######################################################
			{
				// DBG_PRINT(TT_C_BLACK, "SNR_S,%d",si.event);
				switch (si.event)
				{
					case SI_SET_CMD_E:
						messageput_network_common(NETWORK_LORAWAN_SNR_F, false);
						break;
					case SI_RESPONSE_FROM_NETWORK_F:
						switch(si.nw_result)
						{
							case NETWORK_PROCESS_WAIT:
							case NETWORK_PROCESS_BUSY:
								break;
							case NETWORK_PROCESS_INVALID:
							case NETWORK_PROCESS_FAIL:
								/* ui 또는 alarm으로 실패 메시지 전송 */ 
								if(si.ui_req_check)
								{
									//ui_data_request_done(UI_RSSI_F,false,NULL);
								}
								ret_state = SI_POWER_OFF_S;
								state = EXIT_S;
								si.event = SI_NONE_F;
								break;

							case NETWORK_PROCESS_OK:
							{
								/* AT+RSSI=0\r\n
									AT+SNR=0\r\n*/
								// memcpy(origin,si.resp_ptr,si.len);
								modem_resp_parsing("=\r\n", (char*)si.resp_buffer, &modem_argc, &argv, NULL, 0);
								if(modem_argc >=1)
								{
									si.lora_snr = strtol(argv[1], NULL, 10);
									retry_cnt = 0;
									ret_state = SI_POWER_OFF_S;
									state = EXIT_S;
									si.event = SI_NONE_F;
									read_rssi = true;
								}
								else
								{
									new_state = SNR_S;							
									si.event = SI_CMD_RSP_TIMEOUT_E;
								}																	
							}
								break;
							default:
								break;
						}
						break;
					case SI_CMD_RSP_TIMEOUT_E:
						if(retry_cnt < SI_GETINFO_RETRY_CNT_MAX)
						{
							/* 재 요청 */
							new_state = SNR_S;							
							si.event = SI_SET_CMD_E;
							retry_cnt++;
						}
						else
						{
							retry_cnt = 0;
							ret_state = SI_POWER_OFF_S;
							state = EXIT_S;
							si.event = SI_NONE_F;
						}
						break;				
					default:
						break;
				}
			}
				break;				
			//######################################################
			case EXIT_S:
			//######################################################
				MainTask_evt_messageput(MAIN_NETWORK_RSSI_RESULT_F, 0, read_rssi, false, NULL);
				read_rssi = false;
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
