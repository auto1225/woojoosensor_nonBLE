#ifndef DRIVER_INC_USER_LOWPOWER_H_
#define DRIVER_INC_USER_LOWPOWER_H_
/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*

							user_lowpower.h

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

    Created on: 2024. 1. 31.
    Author: songkw
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/

/*===========================================================================

								M A C R O

===========================================================================*/

/*===========================================================================

								T Y P E   D E F

===========================================================================*/

/*===========================================================================

								Local Variable

===========================================================================*/

/*===========================================================================

								Variable

===========================================================================*/

/*===========================================================================

								Local Func.

===========================================================================*/

/*===========================================================================

								Shared Func.

===========================================================================*/
extern void sleep_start(void);
extern void wakeup_start(void);
extern void user_update_system_tick(uint32_t update_tick);
extern void debugger_onoff(bool sw);
extern void user_HAL_Delay(uint32_t Delay);
extern uint32_t user_sleep_start_time_get(void);
extern void user_sleep_start_time_update(void);
extern uint32_t user_sleep_end_time_get(void);
extern void user_sleep_end_time_update(void);
extern void user_sleep_time_clear(void);

extern uint32_t user_sleep_exit_cnt_get(void);
extern void user_sleep_exit_cnt_update(void);
extern void user_sleep_exit_cnt_clear(void);
extern void state_led1(bool on);
extern void state_led2(bool on);
#endif /* DRIVER_INC_USER_LOWPOWER_H_ */
