/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*


					SISSTATE    C O D E

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

  Copyright (c) 2022 by CS INCORPORATED.
  All Rights Reserved.
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/



/*===========================================================================
						EDIT HISTORY FOR MODULE

$Header:   thtimer.h

when           who        what, where, why
--------       ---       -------------------------------------------------
22/05/02     songkwanguk  Create .
===========================================================================*/


/* <EJECT> */
/*===========================================================================

                         INCLUDE FILES FOR MODULE

===========================================================================*/
/* Every thread including : except main thread body file */
#include "user_common.h"


/* <EJECT> */
/*===========================================================================
 
                                M A C R O
 
===========================================================================*/
/*State stack for the user interface*/
#define SI_STACK_SIZE 	10

/* <EJECT> */
/*===========================================================================
 
                              Local Variable
 
===========================================================================*/
si_maj_type si_stack[SI_STACK_SIZE];
uint16_t  si_stack_pos = 0;
si_maj_type state = SI_POWER_ON_S;		// start with standby state

/* <EJECT> */
/*===========================================================================
 
                                Local Func.
 
===========================================================================*/
/*===========================================================================
FUNCTION
 si_state_push

DESCRIPTION

DEPENDENCIES


SIDE EFFECTS

===========================================================================*/
static void si_state_push(si_maj_type state)
{
	if (si_stack_pos >= SI_STACK_SIZE - 1)
	{
		//SI_MSG_DEBUG("SI state stack full", MSG_NONE, MSG_NONE, MSG_NONE);
	}
	else
	{
		si_stack[si_stack_pos++] = state;
	}
}

/*===========================================================================
FUNCTION
 si_state_pop

DESCRIPTION

DEPENDENCIES


SIDE EFFECTS

===========================================================================*/
static si_maj_type si_state_pop(void)
{
	if (si_stack_pos == 0)
	{
		/* nothing to get */
		return (SI_NOSTATE_S);
	}
	else
	{
		return (si_stack[--si_stack_pos]);
	}
}

/*===========================================================================
FUNCTION
 si_do_event

DESCRIPTION
 Major State

DEPENDENCIES


SIDE EFFECTS

===========================================================================*/
void si_do_event(int in_event)
{
	si_maj_type new_state = SI_NOSTATE_S;				// new state
	si.event = (si_name_type)in_event;
	do
	{
		switch (state)
		{
			//---------------------------------------------------
			case SI_POWER_ON_S:
			//---------------------------------------------------
				// debugPrintf(__FILE__,__LINE__,"SI_POWER_ON_S");
				#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT)
				new_state = si_power_on();
				#elif (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172)
				// DBG_PRINT(TT_C_YELLOW,"SI_POWER_ON_S");
				new_state = si_lora_power_on();
				#endif				
				break;		
			//---------------------------------------------------
			case SI_GETINFO_S:
			//---------------------------------------------------
				//SI_MSG_DEBUG("SI_GETINFO_S", MSG_NONE, MSG_NONE, MSG_NONE);
				#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT)
				new_state = si_getinfo();
				#elif (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172)
				new_state = si_lora_getinfo();
				#endif				
				// DBG_PRINT(TT_C_YELLOW,"SI_GETINFO_S");
				break;

			//---------------------------------------------------
			case SI_SOCKET_SEND2SERVER_S:
			//---------------------------------------------------
				//SI_MSG_DEBUG("SI_SOCKET_SEND2SERVER_S", MSG_NONE, MSG_NONE, MSG_NONE);
				#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT)
				new_state = si_socket_send2server();
				#elif (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172)
				new_state = SI_POWER_OFF_S;
				// DBG_PRINT(TT_C_YELLOW,"SI_SOCKET_SEND2SERVER_S");
				#endif				
				break;
			//---------------------------------------------------
			case SI_REMS_HTTP_SEND2SERVER_S:
			//---------------------------------------------------
				//SI_MSG_DEBUG("SI_REMS_HTTP_SEND2SERVER_S", MSG_NONE, MSG_NONE, MSG_NONE);
				new_state = SI_POWER_OFF_S;
				// DBG_PRINT(TT_C_YELLOW,"SI_REMS_HTTP_SEND2SERVER_S");
				break;

			//---------------------------------------------------
			case SI_OTAPROCESS_S:
			//---------------------------------------------------
				//SI_MSG_DEBUG("SI_OTAPROCESS_S", MSG_NONE, MSG_NONE, MSG_NONE);
				new_state = SI_POWER_OFF_S;//si_otaprocess();
				// DBG_PRINT(TT_C_YELLOW,"SI_OTAPROCESS_S");
				break;
			//---------------------------------------------------
			case SI_LORA_SEND2SERVER_S:
			//---------------------------------------------------
				//SI_MSG_DEBUG("SI_OTAPROCESS_S", MSG_NONE, MSG_NONE, MSG_NONE);
				#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172)
				// DBG_PRINT(TT_C_YELLOW,"SI_LORA_SEND2SERVER_S");
				new_state = si_lora_send2server();
				#endif

				break;				
			//---------------------------------------------------
			case SI_POWER_OFF_S:
			//---------------------------------------------------
				#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT)
				new_state = si_power_off();
				#elif (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172)
				// DBG_PRINT(TT_C_YELLOW,"SI_POWER_OFF_S");
				new_state = si_power_off();
				#endif				
				break;
			//---------------------------------------------------
			case SI_TEST_S:
			//---------------------------------------------------				
				break;
			//---------------------------------------------------
			default:
			//---------------------------------------------------
				//debugPrintf(__FILE__,__LINE__,"No SI state");
				new_state = SI_POWER_OFF_S;
				break;
		}
		
		if (new_state == SI_POP_S)
		{
			state = si_state_pop();			// pop prev state

			if (state == SI_NOSTATE_S)
			{
				/* when All pop, init state var */
				state = SI_POWER_ON_S;
				new_state = SI_NOSTATE_S;
				si.stmachine_run = false;
				//debugPrintf(__FILE__,__LINE__,"SI_STATE END");
			}
		}
		else
		{
			if (new_state != SI_NOSTATE_S)
			{
				si_state_push(state);			// save current state
				state = new_state;		// go to new state
			}
		}
	} while (new_state != SI_NOSTATE_S);
}


