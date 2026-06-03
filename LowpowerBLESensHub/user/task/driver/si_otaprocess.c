/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*

							si_otaprocess.c

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

    Created on: 2024. 7. 17.
    Author: songkw
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/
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

  	DFOTA_INIT_S,
	DFOTA_S,

	POWER_OFF,
  	EXIT_S
} min_type;
/*===========================================================================

								Local Variable

===========================================================================*/
static min_type state = ENTER_S;   	// entry state
static min_type new_state;          // new state if any
static si_maj_type ret_state;      	// return state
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
FUNCTION si_otaprocess

DESCRIPTION
	Minor State
DEPENDENCIES


SIDE EFFECTS

===========================================================================*/
si_maj_type si_otaprocess(void)
{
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
				new_state = DFOTA_INIT_S;
				si.event = SI_SET_CMD_E;
				break;
			case DFOTA_INIT_S:
			{
				switch (si.event)
				{
				case SI_SET_CMD_E:
				{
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
							ret_state = SI_POWER_OFF_S;
							si.event = SI_NONE_F;
							new_state = EXIT_S;
							break;

						case NETWORK_PROCESS_OK:
						{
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

