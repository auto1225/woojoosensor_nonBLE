/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*

							wakeuptask.c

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
#define WAKEUPTASK_FLAG 0x00000050U


#define WAKEUPTASK_TIMER_MS (10 * 60 * 1000)//60000
#define TASK_Q_SIZE_MAX 10 
/*===========================================================================

								T Y P E   D E F

===========================================================================*/
void WakeupTask_common_acync_messageput(wakeup_name_type cmd);
typedef struct
{
	osThreadId_t id;
	bool used; 
}wakeup_used_type;
/*===========================================================================

								Local Variable

===========================================================================*/
static uint32_t wakeup_timeout;
static uint32_t wakeupTask_enable_cnt;
static bool wakeup_forever;
static osThreadId_t wakeup_forever_id;
static wakeup_used_type wakeup_id_q[TASK_Q_SIZE_MAX];
/*===========================================================================

								Variable

===========================================================================*/
/*===========================================================================

								callback Func.

===========================================================================*/
/* WakeupTaskTimerCb function */
void WakeupTaskTimerCb(void *argument)
{
	/* USER CODE BEGIN WakeupTaskTimerCb */
	WakeupTask_common_acync_messageput(WAKEUP_TIMER_TIMEOUT_E);
	/* USER CODE END WakeupTaskTimerCb */
}
/*===========================================================================

								Local Func.

===========================================================================*/
/*===========================================================================
FUNCTION wakeup_id_search

DESCRIPTION
	
DEPENDENCIES0

SIDE EFFECTS

===========================================================================*/
bool wakeup_id_search(osThreadId_t id)
{
	bool ret = false;
	uint32_t last_idx = wakeupTask_enable_cnt;

	// id scan
	for(uint8_t i = 0; i < last_idx; i++)
	{
		// 동일한 id가 있으면 true
		if(wakeup_id_q[i].id == id)
		{
			return false;
		}
	}

 	// ID가 배열에 없으면 추가
	if(last_idx < TASK_Q_SIZE_MAX)
	{
		wakeup_id_q[last_idx].id = id;
		wakeup_id_q[last_idx].used = true;
		wakeupTask_enable_cnt++; // 새로운 ID가 추가되었으므로 카운트 증가
		ret = true;
	}
	else
	{
		ret = false;  // 배열에 공간이 없으므로 추가 불가
	}
	return ret;  
}
/*===========================================================================
FUNCTION wakeup_timer_start

DESCRIPTION
	
DEPENDENCIES0

SIDE EFFECTS

===========================================================================*/
bool wakeup_id_search_delete(osThreadId_t id)
{
	bool ret = false;
	uint32_t last_idx = wakeupTask_enable_cnt;
	// id scan
	for(uint8_t i = 0; i < last_idx; i++)
	{
		// 동일한 id가 있으면 true
		if(wakeup_id_q[i].id == id)
		{
			wakeup_id_q[i].id = NULL;
			wakeup_id_q[i].used = false;
			ret = true;

            // 배열을 압축하여 유효한 ID들을 앞으로 이동
            for(uint8_t j = i; j < last_idx - 1; j++)
            {
                wakeup_id_q[j] = wakeup_id_q[j + 1];
            }
            wakeup_id_q[last_idx - 1].id = NULL;
            wakeup_id_q[last_idx - 1].used = false;

            wakeupTask_enable_cnt--;  // 활성화된 ID 개수 감소
            break;			
		}
	}
	return ret;  
}
/*===========================================================================
FUNCTION wakeup_id_search_eraseall

DESCRIPTION
	
DEPENDENCIES0

SIDE EFFECTS

===========================================================================*/
void wakeup_id_search_eraseall(void)
{
	for(uint8_t i = 0; i < TASK_Q_SIZE_MAX; i++)
	{
		wakeup_id_q[i].id = NULL;
		wakeup_id_q[i].used = false;
	}
}
/*===========================================================================
FUNCTION wakeup_timer_start

DESCRIPTION
	
DEPENDENCIES0

SIDE EFFECTS

===========================================================================*/
void wakeup_timer_start(uint32_t timeout)
{
	osStatus_t status;
	status = osTimerStart(WakeupTaskTimerHandle, timeout);       // start timer
	if (status != osOK)
	{
		// Timer could not be started
		FreeRTOS_exceptionCb();
	}
}
/*===========================================================================
FUNCTION wakeup_timer_stop

DESCRIPTION
	
DEPENDENCIES0

SIDE EFFECTS

===========================================================================*/
void wakeup_timer_stop(void)
{
	osStatus_t status;
	uint32_t running_check = 0;
	running_check = osTimerIsRunning(WakeupTaskTimerHandle);
	if(running_check == 1)
	{
		status = osTimerStop(WakeupTaskTimerHandle);       // start timer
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
}
/*===========================================================================
FUNCTION WakeupTask_common_acync_messageput

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void WakeupTask_common_acync_messageput(wakeup_name_type cmd)
{
	osStatus_t status;
	UNUSED(status);
	wakeup_cmd_type msg = {0,};
	msg.common.hdr.cmd = cmd;
	msg.common.hdr.id = osThreadGetId();
	status = osMessageQueuePut(Wakeup_MsgQueueHandle, &msg, 0, osWaitForever);
}
/*===========================================================================

								Shared Func.

===========================================================================*/
/*===========================================================================
FUNCTION WakeupTask_common_messageput

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void WakeupTask_common_messageput(wakeup_name_type cmd)
{
	osStatus_t status;
	UNUSED(status);
	wakeup_cmd_type msg = {0,};
	msg.common.hdr.cmd = cmd;
	msg.common.hdr.id = osThreadGetId();
	status = osMessageQueuePut(Wakeup_MsgQueueHandle, &msg, 0, osWaitForever);
	// DBG_PRINT(TT_C_BLACK, "SENSOR READ START1");
	osThreadFlagsWait(WAKEUPTASK_FLAG, osFlagsWaitAny, osWaitForever);
	// DBG_PRINT(TT_C_BLACK, "SENSOR READ START2");
}
/*===========================================================================
FUNCTION wakeupTask_enable_status

DESCRIPTION
true : 활성화 상태
false : 비활성화 상태
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool wakeupTask_enable_status(void)
{
	return (wakeupTask_enable_cnt != 0); // 0이 아니면 true
}
/*===========================================================================
FUNCTION WakeupTask

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void WakeupTask(void *argument)
{
	wakeup_cmd_type msg={0,};
	osStatus_t status;
	wakeup_timeout = osWaitForever;
	/* USER CODE BEGIN WakeupTask */
	/* Infinite loop */
	for(;;)
	{
		status = osMessageQueueGet(Wakeup_MsgQueueHandle, &msg, NULL, wakeup_timeout);   // wait for message
		if (status == osOK)
		{
			switch(msg.hdr.cmd)
			{
				case WAKEUP_TIMER_TIMEOUT_E:
				{
					wakeup_id_search_eraseall();
					wakeupTask_enable_cnt = 0;
					wakeup_timeout = osWaitForever;
					// DBG_PRINT(TT_C_RED, "Forced disable WakeupTask");
				}
					break;
				case WAKEUP_ENABLE_FOREVER_E:
				{
					wakeup_forever = true;
					wakeup_forever_id = msg.hdr.id;
				}
				/* No break */
				case WAKEUP_ENABLE_E:
				{
					wakeup_timeout = 1;
					if(wakeup_id_search(msg.hdr.id))
					{
						// DBG_PRINT(TT_C_CYAN, "Enabled WakeupTask, cnt:%d, id:0x%x",(int)wakeupTask_enable_cnt,(int)msg.hdr.id);
					}
					else
					{
						// DBG_PRINT(TT_C_CYAN, "Already enabled WakeupTask, cnt:%d, id:0x%x",(int)wakeupTask_enable_cnt,(int)msg.hdr.id);
					}

					/* wakeup 무한하게 하도록 함. */
					if(wakeup_forever)
					{
						wakeup_timer_stop();
					}
					else
					{
						wakeup_timer_start(WAKEUPTASK_TIMER_MS);
					}
					osThreadFlagsSet(msg.hdr.id, WAKEUPTASK_FLAG);
				}
					break;
				case WAKEUP_DISABLE_E:
				{

					if(wakeup_forever_id == msg.hdr.id)
					{
						break;
					}
					else
					{
						if(wakeup_id_search_delete(msg.hdr.id))
						{
							if(wakeupTask_enable_cnt)
							{
								// DBG_PRINT(TT_C_CYAN, "Reject to disable WakeupTask, cnt:%d, id:0x%x",(int)wakeupTask_enable_cnt,(int)msg.hdr.id);	
							}
							else
							{
								wakeup_timer_stop();
								wakeup_timeout = osWaitForever;
								DBG_PRINT(TT_C_CYAN, "Disable WakeupTask, id:0x%x",(int)msg.hdr.id);							
							}
						}
						else
						{
							// DBG_PRINT(TT_C_CYAN, "wakeup_id_search_delete: ID not found: 0x%x", (int)msg.hdr.id);
						}
					}
					osThreadFlagsSet(msg.hdr.id, WAKEUPTASK_FLAG);
				}
					break;
				default:
					break;
			}
		}
	}
  /* USER CODE END WakeupTask */
}
