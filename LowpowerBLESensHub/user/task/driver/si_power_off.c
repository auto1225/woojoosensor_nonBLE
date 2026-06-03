/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*


					SI_POWER_OFF    C O D E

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
  		
	POWER_OFF_S,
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
FUNCTION si_power_off

DESCRIPTION
	Minor State
DEPENDENCIES


SIDE EFFECTS

===========================================================================*/
si_maj_type si_power_off(void)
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
				//teraterm_debugPrintf(DBG_LV_NORMAL,__FILE__,__LINE__,NULL,"ENTER_S:%d", si_event);
				/* 시나리오 종료 후 모뎀을 on 할지 off할지 결정 하는 곳 */

				/* 상태값 읽음 */

				/* 전원 설정 on 일 경우 - 그냥 si 스테이트만 종료*/

				/* 전원 설정 off 일 경우 - network에 off 메시지 전달 */

				/* off 했는 지 확인 */
				new_state = POWER_OFF_S;
				si.event = SI_SET_CMD_E;
				break;
			//######################################################
			case POWER_OFF_S:
			//######################################################
				//teraterm_debugPrintf(DBG_LV_NORMAL,__FILE__,__LINE__,NULL,"POWER_OFF_S:%d",si_event);
				switch (si.event)
				{
				case SI_SET_CMD_E:
				// DBG_PRINT(TT_C_RED,"SI POWER OFF");
					// osDelay(1000);
					messageput_network_common(NETWORK_POWER_OFF_F, false);
					break;
				case SI_RESPONSE_FROM_NETWORK_F:
					switch(si.nw_result)
					{
						case NETWORK_PROCESS_BUSY:
						case NETWORK_PROCESS_WAIT:
							break;

						case NETWORK_PROCESS_INVALID:
						case NETWORK_PROCESS_FAIL:
							new_state = EXIT_S;
							si.event = SI_NONE_F;
							break;

						case NETWORK_PROCESS_OK:
							new_state = EXIT_S;
							si.event = SI_NONE_F;
							break;
						default:
							break;
					}
					break;
				case SI_CMD_RSP_TIMEOUT_E:
					new_state = EXIT_S;
					si.event = SI_NONE_F;
					break;				
				default:
					break;
				}
				break;				
			//######################################################
			case EXIT_S:
			//######################################################
				//teraterm_debugPrintf(DBG_LV_NORMAL,__FILE__,__LINE__,NULL,"POWER_OFF, EXIT_S");
				EVT_PRINT("NETWORK POWER_OFF");
				/* power off */
				si_rsp_timeout_timer_stop();
				//osDelay(10);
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





