/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*

							alarmtask.c

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

    Created on: 2024. 2. 2.
    Author: songkw
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/
#include "user_common.h"
/*===========================================================================

								M A C R O

===========================================================================*/
#define ALARM_SENSOR_TIMER_MS (30 * 1000)
#define BLETASK_FLAG 0x00000001U

#define ALARM_1SEC_TIMEOUT_MAX 1200
/*===========================================================================

								T Y P E   D E F

===========================================================================*/

/*===========================================================================

								Local Variable

===========================================================================*/
uint32_t AlarmSec;
/*===========================================================================

								Variable

===========================================================================*/
/*===========================================================================

								callback Func.

===========================================================================*/
/* AlarmTaskTimerCb function */
void AlarmTaskTimerCb(void *argument)
{
  /* USER CODE BEGIN AlarmTaskTimerCb */
	AlarmTask_common_messageput(ALARM_TIMER_TIMEOUT_E);
  /* USER CODE END AlarmTaskTimerCb */
}
void AlarmTaskTimer_1secCb(void *argument)
{
	Alarm_IncSec();
	// DBG_PRINT(TT_C_BLACK,"1Sec Timer:%d",(int)AlarmSec);
	/* [FREEZE FIX] 1초타이머는 네트워크 송신 시작시 가동·완료시 정지(ClearSec).
	 *  정상송신은 수초 내 끝나지만, 송신/조인이 stuck되면 계속 카운트됨.
	 *  15초 경과 = 송신 stuck → 센서 read-lock을 강제 해제(측정 재개)해서
	 *  점유가 다음 WDT까지 안 풀리는 측정 freeze(출차 2분+ 원인)를 방지. */
	if(Alarm_GetSec() == 15)
	{
		MainTask_common_messageput(MAIN_SENSREAD_START_SET_F);
	}
	if(Alarm_GetSec() >= ALARM_1SEC_TIMEOUT_MAX)
	{
		AlarmTask_common_messageput(ALARM_1SEC_STOP_F);
	}
}
void AlarmTaskTimer_SensorReadCb(void *argument)
{
  /* USER CODE BEGIN AlarmTaskTimerCb */
	AlarmTask_common_messageput(ALARM_SENSOR_READ_TIMEOUT_E);
  /* USER CODE END AlarmTaskTimerCb */
}
void AlarmTaskTimer_NetworkSendCb(void *argument)
{
  /* USER CODE BEGIN AlarmTaskTimerCb */
	AlarmTask_common_messageput(ALARM_NETWORK_SEND_TIMEOUT_E);
  /* USER CODE END AlarmTaskTimerCb */
}
/*===========================================================================

								Local Func.

===========================================================================*/
/*===========================================================================
FUNCTION Alarm_IncSec

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void Alarm_IncSec(void)
{
	AlarmSec += 1;
}

/*===========================================================================
FUNCTION alarmTimer_start

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void alarmTimer_start(osTimerId_t timer_id, uint32_t ms)
{
	osStatus_t status;
	status = osTimerStart(timer_id, ms);       // start timer
	if (status != osOK)
	{
		// Timer could not be started
		FreeRTOS_exceptionCb();
	}
}
/*===========================================================================
FUNCTION alarmTimer_stop

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void alarmTimer_stop(osTimerId_t timer_id)
{
	osStatus_t status;
	uint32_t running_check = 0;
	running_check = osTimerIsRunning(timer_id);
	if(running_check == 1)
	{
		status = osTimerStop(timer_id);       // start timer
		/* 
		타이머 정지 요청을 보내고, 슬립상태일 때 하게되면 정상적으로 처리가 되지 않아서 정지가 안되는 것을 확인함.. 
		그래서 1ms 딜레이를 주었지만 처리하기엔 좀 부족한 듯하여 10ms 추가함. 
		*/
		osDelay(10); 
		if((status != osOK)) //&& (status != osErrorResource))
		{
			// Timer could not be started
			FreeRTOS_exceptionCb();
		}
	}
	// else
	// {
	// 	DBG_PRINT(TT_C_BLACK,"ALARM_1SEC_STOP_fail, id:0x%X",timer_id);
	// }
}
/*===========================================================================

								Shared Func.

===========================================================================*/
/*===========================================================================
FUNCTION Alarm_GetSec

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
uint32_t Alarm_GetSec(void)
{
	return AlarmSec;
}
/*===========================================================================
FUNCTION Alarm_ClearSec

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void Alarm_ClearSec(void)
{
	AlarmSec = 0 ;
}
/*===========================================================================
FUNCTION AlarmTask_common_messageput

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void AlarmTask_common_messageput(alarm_name_type cmd)
{
	osStatus_t status;
	alarm_cmd_type msg = {0,};
	msg.common.hdr.cmd = cmd;
	status = osMessageQueuePut(Alarm_MsgQueueHandle, &msg, 0, osWaitForever);
	UNUSED(status);
}
/*===========================================================================
FUNCTION AlarmTask_set_messageput

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool AlarmTask_set_messageput(alarm_name_type cmd, uint32_t ms)
{
	if(!ms)
	{
		return false;
	}
	bool ret = false;
	osStatus_t status;
	alarm_cmd_type msg = {0,};
	msg.alarm.hdr.cmd = cmd;
	msg.alarm.hdr.id = osThreadGetId();
	msg.alarm.ms = ms;
	msg.alarm.status = &ret;
	status = osMessageQueuePut(Alarm_MsgQueueHandle, &msg, 0, osWaitForever);
	UNUSED(status);

	return ret;
}
/*===========================================================================
FUNCTION AlarmTask

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void AlarmTask(void *argument)
{
	osStatus_t status;
	osPriority_t priority = osPriorityNone;
	osThreadId_t id = NULL;
	alarm_cmd_type msg = {0,};
//	DBG_PRINT(TT_C_BLACK, "ALARMTASK TEST start");
//	AlarmTask_common_messageput(ALARM_TIMER_TIMEOUT_E);
	for(;;)
	{
		status = osMessageQueueGet(Alarm_MsgQueueHandle, &msg, NULL, osWaitForever);   // wait for message
		if (status == osOK)
		{
			/* 우선순위 올리기 */
			switch(msg.hdr.cmd)
			{
				case ALARM_PRIORITY_TEST_E:
				{
					id = osThreadGetId();
					priority = osThreadGetPriority(id);
					status = osThreadSetPriority(id, osPriorityBelowNormal);  // Set thread priority
					if (status == osOK)
					{
						// Thread priority changed to BelowNormal
					}
				}
				default:
					break;
			}
			/* processing */
			switch(msg.hdr.cmd)
			{
				case ALARM_TIMER_TIMEOUT_E:
				{
					/* code */
					// DBG_PRINT(TT_C_BLACK, "ALARMTASK Timeout");
					alarmTimer_start(AlarmTaskTimerHandle, ALARM_SENSOR_TIMER_MS);
				}
					break;
				case ALARM_1SEC_TIMEOUT_E:
				{

				}
				break;
				case ALARM_SENSOR_READ_TIMEOUT_E:
				{
					SensorTask_common_messageput(SENSOR_READ_START_F, false);
				}
				break;
				case ALARM_NETWORK_SEND_TIMEOUT_E:
				{
					MainTask_common_messageput(MAIN_NETWORK_SEND_F);//test
				}
				break;
				case ALARM_1SEC_START_F:
				{
					alarmTimer_start(alarm_1sec_Handle, 1000);
					// DBG_PRINT(TT_C_BLACK,"ALARM_1SEC_START_F");
				}
				break;
				case ALARM_1SEC_STOP_F:
				{
					Alarm_ClearSec();
					alarmTimer_stop(alarm_1sec_Handle);
					// DBG_PRINT(TT_C_BLACK,"ALARM_1SEC_STOP_F");
				}
				break;				
				case ALARM_SENSOR_READ_START_F:
				{
					alarmTimer_start(alarm_sensor_read_Handle, msg.alarm.ms);
					// DBG_PRINT(TT_C_BLACK,"ALARM_SENSOR_READ_START_F, ms:%d",(int)msg.alarm.ms);
				}
				break;
				case ALARM_SENSOR_READ_STOP_F:
				{
					alarmTimer_stop(alarm_sensor_read_Handle);
					// DBG_PRINT(TT_C_BLACK,"ALARM_SENSOR_READ_STOP_F");
				}
				break;
				case ALARM_NETWORK_SEND_START_F:
				{
					alarmTimer_start(alarm_network_send_Handle, msg.alarm.ms);
					// DBG_PRINT(TT_C_BLACK,"ALARM_NETWORK_SEND_START_F, ms:%d",(int)msg.alarm.ms);
				}
				break;
				case ALARM_NETWORK_SEND_STOP_F:
				{
					alarmTimer_stop(alarm_network_send_Handle);
					// DBG_PRINT(TT_C_BLACK,"ALARM_NETWORK_SEND_STOP_F");
				}
				break;
				default:
					break;
			}

			/* 우선순위 설정 원복*/
			switch(msg.hdr.cmd)
			{
				case ALARM_PRIORITY_TEST_E:
				{
					status = osThreadSetPriority(id, priority);  // Set thread priority
					if (status == osOK)
					{
						// Thread priority changed to BelowNormal
					}
				}
				default:
					break;
			}
		}
	}
	/* USER CODE END 5 */
}
