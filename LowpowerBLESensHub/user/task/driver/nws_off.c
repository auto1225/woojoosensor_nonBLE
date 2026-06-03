/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*


					N W S _ O F F    C O D E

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
#define AT_RSP_CREG_OK	",1"


/*===========================================================================

                         T Y P E   D E F

===========================================================================*/

/* minor states */
typedef enum
{
	NONE_S,							// no state
	ENTER_S,						// entering this state

	EXIT_S							// exiting
} min_type;



/*===========================================================================

                         Global Variable

===========================================================================*/

/*===========================================================================

                         Local Variable

===========================================================================*/
static min_type state = ENTER_S;   	// entry state
static min_type new_state;          // new state if any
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
FUNCTION nwstate_off

DESCRIPTION
	Minor State
DEPENDENCIES


SIDE EFFECTS

===========================================================================*/
nw_maj_type nwstate_off(void)
{
	//int net_event;
	ret_state = NW_NOSTATE_S;      //don't assume a return state
	new_state = state;

	while (new_state != NONE_S)
	{
		//net_event = net.event;
		state = new_state;
		new_state = NONE_S;
		switch (state)
		{
			//######################################################
			case ENTER_S:
			//######################################################
				new_state = EXIT_S;
				net.event = NETWORK_NONE_F;
				break;
			//######################################################
			case EXIT_S:
			//######################################################
			{
				bool status = false;
				/* power off */
				status = true;
				// DBG_PRINT(TT_C_RED,"power off");
				if(status)
				{
					response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX,NETWORK_POWER_OFF_F, NETWORK_PROCESS_OK);
					network_state_timer_stop();	// set_rsp_timer & set_rsp_timer stop
				}
				else
				{
					response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX,NETWORK_POWER_OFF_F, NETWORK_PROCESS_FAIL);
				}
				state = ENTER_S;
				ret_state = NW_POP_S;
				// MainTask_led_status_ctrl_messageput(MLSC_NET_POWER_OFF_F);
				break;
			}
			//######################################################      				
			default:
			//######################################################      							
				new_state = EXIT_S;
				break;

		}
	}
	return ret_state;
}



