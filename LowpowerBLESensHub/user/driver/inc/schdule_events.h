#ifndef DRIVER_INC_SCHDULE_EVENTS_H_
#define DRIVER_INC_SCHDULE_EVENTS_H_
/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*

							schdule_events.h

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

    Created on: 2024. 4. 11.
    Author: songkw
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/

/*===========================================================================

								M A C R O

===========================================================================*/
#define SCHEVT_LGUPLUS_SUSPENSION_INITIAL_DELAY 120         // 2 minutes in seconds
#define SCHEVT_LGUPLUS_SUSPENSION_SECOND_DELAY 480          // 8 minutes in seconds
#define SCHEVT_LGUPLUS_SUSPENSION_THIRD_DELAY 1920          // 32 minutes in seconds
#define SCHEVT_LGUPLUS_SUSPENSION_FOURTH_DELAY 86400        // 24 hours in seconds
#define SCHEVT_LGUPLUS_SUSPENSION_FIFTH_DELAY 172800        // 48 hours in seconds
#define SCHEVT_LGUPLUS_SUSPENSION_REPEAT_DELAY 172800       // 48 hours in seconds


#define FORCED_SERVER_SEND_MAX (24*60*60)//24hour//( (24*60*60) * 1000 )//24hour
#define SERVER_SEND_ERROR_MAX  (25*60*60)
#define INFO_SERVER_SEND_MAX (24*60*60)//24hour
#define SENSOR_READ_ERROR_MAX  (15 * 60)//( (5 * 60) * 1000 )//
#define ACTIVATION_SERVER_SEND_MAX  (23*60*60)//( (1*60) * 1000 )//23hour
#define BATTERY_READ_MAX (24*60*60)
#define BATTERY_READ_START_MAX  (1*60*60)
#define LGUPLUS_QUALITYREPORT_SEND_MAX (24*60*60)
#define LGUPLUS_ERRORREPORT_SEND_MAX  (24*60*60)
#define LGUPLUS_SUSPENSION_CHECK_MAX  (48*60*60)
#define LGUPLUS_MODULE_FOTA_REQ_MAX  (6*60*60)
#define ONCE_WAKEUP_MAX  0xFFFFFFFF
/*===========================================================================

								T Y P E   D E F

===========================================================================*/
typedef enum
{
	SEI_24HOUR_SEND_OF,
	SEI_25HOUR_SERVER_SEND_ERR,
	SEI_SENSOR_READ_ERR,
	SEI_23HOUR_ACTIVATION_OF,
	SEI_24HOUR_BATTERY_READ_OF,
	SEI_BATTERY_READ_START_OF,
	SEI_LGUPLUS_QUALITYREPORT_SEND,
	SEI_LGUPLUS_ERRORREPORT_SEND,
	SEI_LGUPLUS_SUSPENSION_SEND,
	SEI_LGUPLUS_MODULE_FOTA_REQ,
	SEI_ONCE_WAKEUP,
	SEI_24HOUR_INFO_SEND_OF,
	SEI_MAX
}schedule_evt_id_def;

typedef struct {
	schedule_evt_id_def id; // event id 
    uint32_t interval; // 이벤트가 트리거되는 시간 간격 (sec)
    uint32_t lastTick; // 마지막으로 이벤트가 트리거된 시간
    bool active; // 이벤트 활성화 상태
    void (*EventCallback)(void); // 이벤트 콜백 함수
} schedule_evt_type;
/*===========================================================================

								Local Variable

===========================================================================*/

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
extern void user_set_tick(uint32_t sec);
extern uint32_t user_get_tick(void);
extern void CheckAndProcessEvent(uint32_t sec);
extern void ScheduleEvents_init(void);
extern void ScheduleEvents_refresh(schedule_evt_id_def id);
extern void ScheduleEvents_control(schedule_evt_id_def id, bool used);
extern void ScheduleEvents_set_timer(schedule_evt_id_def id, bool used, uint32_t interval);
extern uint32_t ScheduleEvents_set_next_delay(void) ;
extern void ScheduleEvents_set_next_delay_clear(void);
extern uint32_t TimeDiff(uint32_t current, uint32_t previous);
#endif /* DRIVER_INC_SCHDULE_EVENTS_H_ */
