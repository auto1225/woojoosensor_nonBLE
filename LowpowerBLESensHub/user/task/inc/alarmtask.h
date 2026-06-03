#ifndef TASK_INC_ALARMTASK_H_
#define TASK_INC_ALARMTASK_H_
/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*

							alarmtask.h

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
	ALARM_NONE_F,
	ALARM_TIMER_TIMEOUT_E,
	ALARM_PRIORITY_TEST_E,
	ALARM_1SEC_TIMEOUT_E,
	ALARM_SENSOR_READ_TIMEOUT_E,
	ALARM_NETWORK_SEND_TIMEOUT_E,
	ALARM_1SEC_START_F,
	ALARM_1SEC_STOP_F,
	ALARM_SENSOR_READ_START_F,
	ALARM_SENSOR_READ_STOP_F,
	ALARM_NETWORK_SEND_START_F,
	ALARM_NETWORK_SEND_STOP_F,
	ALARM_MAX_F
} alarm_name_type;
typedef struct {
	alarm_name_type              cmd;
	osThreadId_t id;
} alarm_hdr_type;

typedef struct {
	alarm_hdr_type hdr;
} alarm_common_type;
typedef struct {
	alarm_hdr_type hdr;
	uint32_t ms;
	bool* status;
} alarm_set_type;

typedef union alarm_cmd_u {
	/* protect */
	alarm_hdr_type hdr;
	/* add */
	alarm_common_type	common;
	alarm_set_type 		alarm;
} alarm_cmd_type;
/*===========================================================================

								Local Variable

===========================================================================*/

/*===========================================================================

								Variable

===========================================================================*/

/*===========================================================================

								Local Func.

===========================================================================*/
void AlarmTask(void *argument);
void Alarm_IncSec(void);
void AlarmTaskTimerCb(void *argument);
void AlarmTaskTimer_1secCb(void *argument);
void AlarmTaskTimer_SensorReadCb(void *argument);
void AlarmTaskTimer_NetworkSendCb(void *argument);
/*===========================================================================

								Shared Func.

===========================================================================*/
extern void AlarmTask_common_messageput(alarm_name_type cmd);
extern bool AlarmTask_set_messageput(alarm_name_type cmd, uint32_t ms);
extern uint32_t Alarm_GetSec(void);
extern void Alarm_ClearSec(void);
#endif /* TASK_INC_ALARMTASK_H_ */
