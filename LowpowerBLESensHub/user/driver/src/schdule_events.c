/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*

							schdule_events.c

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

    Created on: 2024. 4. 11.
    Author: songkw
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/
#include "user_common.h"
/*===========================================================================

								M A C R O

===========================================================================*/

#define INITIAL_DELAY 120         // 2 minutes in seconds
#define SECOND_DELAY 480          // 8 minutes in seconds
#define THIRD_DELAY 1920          // 32 minutes in seconds
#define FOURTH_DELAY 86400        // 24 hours in seconds
#define FIFTH_DELAY 172800        // 48 hours in seconds
#define REPEAT_DELAY 172800       // 48 hours in seconds
/*===========================================================================

								T Y P E   D E F

===========================================================================*/

/*===========================================================================

								Local Variable

===========================================================================*/
schedule_evt_type events[SEI_MAX]; // 이벤트 배열
static uint32_t sleep_time_sec;
static uint8_t eventId;
static bool battery_read_start_flag;
static uint8_t suspension_current_delay_index = 0;
static uint32_t suspension_delays[] = {INITIAL_DELAY, SECOND_DELAY, THIRD_DELAY, FOURTH_DELAY, FIFTH_DELAY, REPEAT_DELAY};

/*===========================================================================

								Variable

===========================================================================*/
/*===========================================================================

								callback Func.

===========================================================================*/
/*===========================================================================
FUNCTION forced_server_send_Callback

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void forced_server_send_Callback(void)
{
    MainTask_common_messageput(MAIN_NETWORK_SEND_F);
    SCH_PRINT("sch:24hour OF, forced send");
}
/*===========================================================================
FUNCTION server_rst_Callback

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void server_send_error_Callback(void)
{
    SCH_PRINT("server send timeout");
    osDelay(100);
	system_reset_with_resetcode(SYSRST_SERVERSEND_TIMEOUT);
}
/*===========================================================================
FUNCTION forced_server_send_Callback

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void forced_server_info_send_Callback(void)
{
    MainTask_common_messageput(MAIN_NETWORK_INFO_SEND_F);
    SCH_PRINT("sch:24hour OF, info send");
}
/*===========================================================================
FUNCTION sensor_Callback

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void sensor_Callback(void)
{
	// DBG_PRINT(TT_C_RED,"sch:sensor read error");
    // SCH_PRINT("sch:sensor read timeout");
    osDelay(100);
	system_reset_with_resetcode(SYSRST_SENSREAD_TIMEOUT);
}
/*===========================================================================
FUNCTION activation_Callback

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void activation_Callback(void)
{
    MainTask_common_messageput(MAIN_NETWORK_SEND_F);
	// DBG_PRINT(TT_C_RED,"sch:23hour OF, activation alert");
}
/*===========================================================================
FUNCTION activation_Callback

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void battery_read_Callback(void)
{
    battery_read_start_flag = true;
	// DBG_PRINT(TT_C_RED,"sch:24hour OF, battery read alert");
}
/*===========================================================================
FUNCTION activation_Callback

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void battery_read_start_Callback(void)
{
	// DBG_PRINT(TT_C_RED,"sch:1hour OF, battery read flag %s",battery_read_start_flag ? "OK read start":"wait");
    if(battery_read_start_flag)
    {
        messageput_io_common(IO_BATTERY_READ_F, false);
        battery_read_start_flag = false;
        // SCH_PRINT("sch:battery read start");
    }
}
/*===========================================================================
FUNCTION lguplus_qualityreport_Callback

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void lguplus_qualityreport_Callback(void)
{
    /* read */
    MainTask_common_messageput(MAIN_LGUPLUS_QUALITYREPORT_SEND_F);
    // SCH_PRINT("sch:Quality report send start");
}
/*===========================================================================
FUNCTION lguplus_errorreport_Callback

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void lguplus_errorreport_Callback(void)
{
    SCH_PRINT("sch:Error report send start");
}
/*===========================================================================
FUNCTION lguplus_errorreport_Callback

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void lguplus_suspension_Callback(void)
{
    MainTask_common_messageput(MAIN_NETWORK_SUSPENSION_CHECK_F);
    SCH_PRINT("sch:suspension check start");
}
/*===========================================================================
FUNCTION once_wakeup_Callback

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void once_wakeup_Callback(void)
{
    ScheduleEvents_control(SEI_ONCE_WAKEUP, false); //비활성화
    MainTask_common_messageput(MAIN_NETWORK_SEND_F); // 데이터전송
    SCH_PRINT("sch:once wakeup start");
}
/*===========================================================================
FUNCTION lguplus_module_fota_req_Callback

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void lguplus_module_fota_req_Callback(void)
{
    MainTask_common_messageput(MAIN_DFWUPDATE_INIT_F);
    SCH_PRINT("sch:module fota start");
}
/*===========================================================================

								Local Func.

===========================================================================*/
/*===========================================================================
FUNCTION InitializeEvent

DESCRIPTION
이벤트 초기화 함수
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
static void InitializeEvent(schedule_evt_id_def id, uint32_t interval, void (*callback)(void))
{
    if (eventId < SEI_MAX) 
    {
        events[eventId].id = id;
        events[eventId].interval = interval;
        events[eventId].lastTick = user_get_tick();//HAL_GetTick(); // 초기 시간 설정
        events[eventId].active = true;
        events[eventId].EventCallback = callback;
        eventId++;
    }
}

/*===========================================================================

								Shared Func.

===========================================================================*/
/*===========================================================================
FUNCTION TimeDiff

DESCRIPTION
시간 차이를 계산하는 함수
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
uint32_t TimeDiff(uint32_t current, uint32_t previous)
{
    const uint32_t TICK_MAX = 0xFFFFFFFF;
    if (current >= previous) {
        return current - previous;
    } else {
        return (TICK_MAX - previous) + current + 1;
    }
}
/*===========================================================================
FUNCTION user_set_tick

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void user_set_tick(uint32_t sec)
{
	sleep_time_sec += sec;
}
/*===========================================================================
FUNCTION user_get_tick

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
uint32_t user_get_tick(void)
{
	return sleep_time_sec;
}
/*===========================================================================
FUNCTION CheckAndProcessEvent

DESCRIPTION
이벤트 체크 및 처리 함수
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void CheckAndProcessEvent(uint32_t sec)
{
    uint32_t currentTick;//sec
    user_set_tick(sec);
	currentTick = user_get_tick();
//    DBG_PRINT(TT_C_YELLOW, "CurTime:%d[sec]",(int)user_get_tick());
    for (uint8_t i = 0; i < SEI_MAX; i++)
	{
        if (events[i].active)
		{
            uint32_t diff = TimeDiff(currentTick, events[i].lastTick);
            DBG_PRINT(TT_C_YELLOW, "EvtNo:%d, Time:%d/%d[sec]",(int)i, (int)diff, (int)events[i].interval);
            if (diff >= events[i].interval)
			{
                events[i].lastTick = currentTick;
                if (events[i].EventCallback != NULL)
				{
                    events[i].EventCallback(); // 콜백 함수 호출
                }
            }
        }
    }
}
/*===========================================================================
FUNCTION ScheduleEvents_init

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void ScheduleEvents_init(void)
{
	InitializeEvent(SEI_24HOUR_SEND_OF, FORCED_SERVER_SEND_MAX, forced_server_send_Callback);
    InitializeEvent(SEI_25HOUR_SERVER_SEND_ERR, SERVER_SEND_ERROR_MAX, server_send_error_Callback);
    InitializeEvent(SEI_SENSOR_READ_ERR, SENSOR_READ_ERROR_MAX, sensor_Callback);
    InitializeEvent(SEI_23HOUR_ACTIVATION_OF, ACTIVATION_SERVER_SEND_MAX, activation_Callback);
    InitializeEvent(SEI_24HOUR_BATTERY_READ_OF, BATTERY_READ_MAX, battery_read_Callback);
    InitializeEvent(SEI_BATTERY_READ_START_OF, BATTERY_READ_START_MAX, battery_read_start_Callback);

    /* LGU+ NB-IoT Sch */
    #if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT)
    InitializeEvent(SEI_LGUPLUS_QUALITYREPORT_SEND, LGUPLUS_QUALITYREPORT_SEND_MAX, lguplus_qualityreport_Callback);
    // InitializeEvent(SEI_LGUPLUS_ERRORREPORT_SEND, LGUPLUS_ERRORREPORT_SEND_MAX, lguplus_errorreport_Callback);
    InitializeEvent(SEI_LGUPLUS_SUSPENSION_SEND, LGUPLUS_SUSPENSION_CHECK_MAX, lguplus_suspension_Callback);
    ScheduleEvents_control(SEI_LGUPLUS_SUSPENSION_SEND, false); //비활성화
    // InitializeEvent(SEI_LGUPLUS_MODULE_FOTA_REQ, LGUPLUS_MODULE_FOTA_REQ_MAX, lguplus_module_fota_req_Callback);
    // InitializeEvent(SEI_ONCE_WAKEUP, ONCE_WAKEUP_MAX, once_wakeup_Callback);
    // ScheduleEvents_control(SEI_ONCE_WAKEUP, false); //비활성화
    #else
    InitializeEvent(SEI_24HOUR_INFO_SEND_OF, INFO_SERVER_SEND_MAX, forced_server_info_send_Callback);
    #endif /* (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT) */
}

/*===========================================================================
FUNCTION ScheduleEvents_refresh

DESCRIPTION
이벤트 시간 재설정 
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void ScheduleEvents_refresh(schedule_evt_id_def id)
{
    for (uint8_t i = 0; i < SEI_MAX; i++)
	{
        if (events[i].active)
		{
            if (events[i].id == id)
			{
                events[i].lastTick = user_get_tick();
                break;
            }
        }
    }
}
/*===========================================================================
FUNCTION ScheduleEvents_control

DESCRIPTION
이벤트 시간 활성화/비활성화
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void ScheduleEvents_control(schedule_evt_id_def id, bool used)
{
    for (uint8_t i = 0; i < SEI_MAX; i++)
	{
		if (events[i].id == id)
		{
			events[i].active = used;
			events[i].lastTick = user_get_tick();
			break;
		}
    }
}
/*===========================================================================
FUNCTION ScheduleEvents_control

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void ScheduleEvents_set_timer(schedule_evt_id_def id, bool used, uint32_t interval)
{
    for (uint8_t i = 0; i < SEI_MAX; i++)
	{
		if (events[i].id == id)
		{
			events[i].active = used;
            events[i].interval = interval;
			events[i].lastTick = user_get_tick();
			break;
		}
    }
}
/*===========================================================================
FUNCTION ScheduleEvents_set_next_delay

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
uint32_t ScheduleEvents_set_next_delay(void) 
{
    uint32_t interval = 0;
    if (suspension_current_delay_index < 5) 
    {
        // DBG_PRINT(TT_C_YELLOW,"Next timer set for %d seconds from now\n", (int)suspension_delays[suspension_current_delay_index]);
    } 
    else 
    {
        // DBG_PRINT(TT_C_YELLOW,"Next timer set for %d seconds from now (repeating every 48 hours)\n", REPEAT_DELAY);
    }

    interval = suspension_delays[suspension_current_delay_index];

    suspension_current_delay_index++;
    if (suspension_current_delay_index > 5) {
        suspension_current_delay_index = 5; // Keep repeating with the 48-hour delay
    }

    return interval;
}
/*===========================================================================
FUNCTION ScheduleEvents_set_next_delay_clear

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void ScheduleEvents_set_next_delay_clear(void) 
{
    suspension_current_delay_index = 0;
}

