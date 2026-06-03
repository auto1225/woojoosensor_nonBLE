#ifndef TASK_INC_WAKEUPTASK_H_
#define TASK_INC_WAKEUPTASK_H_
/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*

							wakeuptask.h

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

    Created on: 2024. 2. 2.
    Author: songkw
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/

/*===========================================================================

								M A C R O

===========================================================================*/

/*===========================================================================

								T Y P E   D E F

===========================================================================*/
typedef enum {
	WAKEUP_NONE_F,
	WAKEUP_TIMER_TIMEOUT_E,
	WAKEUP_PRIORITY_TEST_E,
	WAKEUP_ENABLE_FOREVER_E,
	WAKEUP_ENABLE_E,
	WAKEUP_DISABLE_E,

	WAKEUP_MAX_F
} wakeup_name_type;
typedef struct {
	wakeup_name_type              cmd;
	osThreadId_t id;
} wakeup_hdr_type;

typedef struct {
	wakeup_hdr_type hdr;
	uint8_t* ptr;
} wakeup_common_type;
typedef union wakeup_cmd_u {
	/* protect */
	wakeup_hdr_type hdr;
	/* add */
	wakeup_common_type	common;
} wakeup_cmd_type;
/*===========================================================================

								Local Variable

===========================================================================*/

/*===========================================================================

								Variable

===========================================================================*/

/*===========================================================================

								Local Func.

===========================================================================*/
void WakeupTask(void *argument);
void WakeupTaskTimerCb(void *argument);
/*===========================================================================

								Shared Func.

===========================================================================*/
extern void WakeupTask_common_messageput(wakeup_name_type cmd);
extern bool wakeupTask_enable_status(void);

#endif /* TASK_INC_WAKEUPTASK_H_ */
