/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*

							sensortask.c

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

    Created on: 2024. 2. 2.
    Author: songkw
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/
#include "user_common.h"
extern void distance_init(void);
extern uint8_t distance_run(void);

extern void distance_lp_init(void);
extern uint8_t distance_lp_run(void);
/*===========================================================================

								M A C R O

===========================================================================*/
#define SENSORTASK_FLAG 0x00000010U
/* 화재(온도 급상승) 감지 파라미터 — 칩온도의 baseline 대비 급상승으로 화재 추정 */
#define FIRE_RISE_DELTA_C     20   /* baseline 대비 +ΔT(℃) 이상 급상승이면 화재 ON */
#define FIRE_RELEASE_DELTA_C  10   /* baseline+이 값 이하로 회복되면 화재 OFF(히스테리시스) */
#define FIRE_TEMP_FLOOR_C     70   /* 이 온도 이상에서만 화재로 판정(70 센티넬은 제외되어 실질 71℃↑) */
#define FIRE_BASELINE_SHIFT   3    /* baseline EMA 계수 = 1/2^3 (느린 환경온도 추종) */
/*===========================================================================

								T Y P E   D E F

===========================================================================*/

/*===========================================================================

								Local Variable

===========================================================================*/
static def_sensor_info sensor_data;
static sensor_info_var_type sens_info;
static uint32_t sensor_check_ms;
static uint8_t retry_init;
static bool read_lock;
/*===========================================================================
FUNCTION sensor_fire_detect — 온도 급상승 기반 화재 추정
느린 baseline(EMA) 대비 현재온도가 FIRE_RISE_DELTA_C 이상 급상승 + FIRE_TEMP_FLOOR_C 이상이면 화재 ON.
화재 중 baseline 동결, baseline+FIRE_RELEASE_DELTA_C 이하 회복 시 OFF(히스테리시스).
70/127/-128(읽기실패·포화) 센티넬은 무시. 측정 실패 시 70 전달하여 상태 유지.
===========================================================================*/
static bool sensor_fire_detect(int temp)
{
	static bool    inited = false;
	static int16_t baseline = 0;
	static bool    fire = false;

	if (temp == 70 || temp == 127 || temp == -128)
		return fire;

	if (!inited) { baseline = (int16_t)temp; inited = true; return false; }

	int16_t rise = (int16_t)temp - baseline;

	if (!fire)
	{
		if (temp >= FIRE_TEMP_FLOOR_C && rise >= FIRE_RISE_DELTA_C)
		{
			fire = true;
		}
		else
		{
			int16_t step = rise >> FIRE_BASELINE_SHIFT;
			if (step == 0 && rise != 0) step = (rise > 0) ? 1 : -1;
			baseline += step;
		}
	}
	else
	{
		if (rise <= FIRE_RELEASE_DELTA_C)
		{
			fire = false;
			baseline = (int16_t)temp;
		}
	}
	return fire;
}
/*===========================================================================

								Variable

===========================================================================*/
/*===========================================================================

								callback Func.

===========================================================================*/
/*===========================================================================
FUNCTION SensorTaskTimerCb

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void SensorTaskTimerCb(void *argument)
{
  /* USER CODE BEGIN SensorTaskTimerCb */
	SensorTask_common_messageput(SENSOR_TIMER_TIMEOUT_E, false);
  /* USER CODE END SensorTaskTimerCb */
}
/*===========================================================================

								Local Func.

===========================================================================*/
/*===========================================================================
FUNCTION sensor_Timer_start

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void sensor_Timer_start(uint32_t ms)
{
	osStatus_t status;
	status = osTimerStart(SensorTaskTimerHandle, ms);       // start timer
	if (status != osOK)
	{
		// Timer could not be started
		FreeRTOS_exceptionCb();
	}
}
/*===========================================================================
FUNCTION sensor_Timer_stop

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void sensor_Timer_stop(void)
{
	osStatus_t status;
	status = osTimerStop(SensorTaskTimerHandle);       // start timer
	if((status != osOK) && (status != osErrorResource))
	{
		// Timer could not be started
		FreeRTOS_exceptionCb();
	}
}
/*===========================================================================
FUNCTION SensorTask_Sem_release

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void SensorTask_Sem_release(void)
{
  osSemaphoreRelease(SemSensorId);
  return;
}
/*===========================================================================
FUNCTION WakeupTask_Sem_wait

DESCRIPTION
Timeout : 1~ osWaitForever
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void SensorTask_Sem_wait(uint32_t Timeout)
{
//  UNUSED(Timeout);
  osSemaphoreAcquire(SemSensorId, Timeout);

  return;
}
/*===========================================================================

								Shared Func.

===========================================================================*/
/*===========================================================================
FUNCTION sensor_data_get

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void sensor_data_get(sensor_protocol_set_type protocol_type, def_sensor_info* inout)
{
	switch(protocol_type)
	{
		case SPS_A121:
		{
			inout->unixtime	= sensor_time_check_end();//inout->unixtime	= sensor_data.unixtime;
			inout->a121.detection   = sensor_data.a121.detection  ;
			inout->a121.temp = sensor_data.a121.temp;
			inout->battery_life	= sensor_data.battery_life;
			inout->a121.weight_max = sensor_data.a121.weight_max;
		}
		break;
		default:
		break;
	}
}
/*===========================================================================
FUNCTION sensor_data_set

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void sensor_data_set(sensor_protocol_set_type protocol_type, void* in)
{
	switch(protocol_type)
	{
		case SPS_A121:
		{
			def_a121_info* A121 = (def_a121_info*)in;
			sensor_data.unixtime = 0;//sens.unixtime = get_timestamp();
			sensor_data.a121.detection = A121->detection   ;
			sensor_data.a121.temp = A121->temp;
			sensor_data.battery_life = battery_percent_get();//battery_read();
			sensor_data.a121.weight_max = A121->weight_max;
		}
		break;
		default:
		break;
	}
}
/*===========================================================================
FUNCTION set_sens_info_var

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void set_sens_info_var(sensor_info_var_type in)
{
	memcpy(&sens_info, &in, sizeof(sensor_info_var_type));
}
/*===========================================================================
FUNCTION get_sens_info_var

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void get_sens_info_var(sensor_info_var_type* inout)
{
	memcpy(inout, &sens_info, sizeof(sensor_info_var_type));
}
/*===========================================================================
FUNCTION a121_setval_read

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool a121_setval_read(uint16_t* threshold, uint16_t* period)
{
	bool ret = true;
	sensor_info_var_type ptr = {0,};
	get_sens_info_var(&ptr);

	if(threshold != NULL)
	{
		if( (ptr.a121.thresh_hold >= A121_DEFAULT_THRESHOLD_MIN) && (ptr.a121.thresh_hold <= A121_DEFAULT_THRESHOLD_MAX))
		{
			*threshold = ptr.a121.thresh_hold; // 단위 mm 
		}
		else
		{
			*threshold = A121_DEFAULT_THRESHOLD; //단위 mm
			ret = false;
		}
	}

	if(period != NULL)
	{
		if( (ptr.a121.period > 0) && (ptr.a121.period <= A121_DEFAULT_PERIOD_MAX))
		{
			*period = ptr.a121.period;
		}
		else
		{
			*period = A121_DEFAULT_PERIOD;
			ret = false;
		}	
	}


	return ret;
}
/*===========================================================================
FUNCTION SensorTask_common_messageput

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void SensorTask_common_messageput(sensor_name_type cmd, bool sync)
{
	osStatus_t status;
	sensor_cmd_type msg = {0,};
	msg.common.hdr.cmd = cmd;
	status = osMessageQueuePut(Sensor_MsgQueueHandle, &msg, 0, osWaitForever);
	if (status != osOK)
	{
		// Timer could not be started
		FreeRTOS_exceptionCb();
	}
	if(sync)
	{
		osThreadFlagsWait(SENSORTASK_FLAG, osFlagsWaitAny, osWaitForever);
	}
}
/*===========================================================================
FUNCTION sensor_time_incTick

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void sensor_time_incTick(void)
{
  sensor_check_ms++;
}
/*===========================================================================
FUNCTION sensor_time_check_start

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void sensor_time_check_start(void)
{
	// clear
	sensor_check_ms = 0;
}
/*===========================================================================
FUNCTION sensor_time_check_end

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
uint32_t sensor_time_check_end(void)
{
	uint32_t sec = 0;

	sec = Alarm_GetSec();//sensor_check_ms / 1000;
	return sec;
}
/*===========================================================================
FUNCTION SensorTask

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void SensorTask(void *argument)
{
	int sensor_status = EXIT_SUCCESS;
	osStatus_t status;
	osPriority_t priority = osPriorityBelowNormal;
	osThreadId_t id = NULL;
	sensor_cmd_type msg = {0,};
	SensorTask_common_messageput(SENSOR_INIT_F, false);
	for(;;)
	{
		status = osMessageQueueGet(Sensor_MsgQueueHandle, &msg, NULL, osWaitForever);   // wait for message
		if (status == osOK)
		{
			/* 우선순위 올리기 */
			switch(msg.hdr.cmd)
			{
				case SENSOR_PRIORITY_TEST_E:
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
				case SENSOR_INIT_F:
				{
					/* 슬립모드에 못들어 갔을 경우 타이밍을 잡아야 하기에 재설정함.. */
					HAL_SPI_DeInit(&A121_SPI_HANDLE);
					osDelay(1000);
					HAL_SPI_Init(&A121_SPI_HANDLE);
					osDelay(1000);
//					distance_init();
					// acc_example_bring_up(0,NULL);
					// extern int acc_example_service_sensor_hibernate(int argc, char *argv[]);
					//  sensor_status = acc_example_service_sensor_hibernate(0,NULL);//parking_init();
					sensor_status = parking_init();
					//  acc_ref_app_parking_main(0, NULL);
					if(sensor_status == EXIT_SUCCESS)
					{
						retry_init = 0;
						// DBG_PRINT(TT_C_GREEN, "[SENSOR INIT SUCCESS]");
						system_init_check_set(SYSINIT_SENS, true);
					}
					else
					{
						retry_init++;
//						FATAL_PRINT("[SENSOR INIT FAIL]");
						system_init_check_set(SYSINIT_SENS, false);
					}
				}
					break;
				case SENSOR_TIMER_TIMEOUT_E:
				{
					/* code */
					// DBG_PRINT(TT_C_BLACK, "SENSOR READ Timeout");
				}
					break;
				break;
				case SENSOR_READ_START_F:
				{
					a121_parking_type data = {0,};
					def_a121_info packet = {0,};
					if(read_lock)
					{
						MainTask_evt_messageput(MAIN_SENSREAD_PROCESS_F,0, false, false, NULL);
					}
					else
					{
						if(retry_init > 5)
						{
							/* 센서 읽지 말고 시나리오 끝냄, 스케줄 이벤트 처리하는 부분에서 20분이 지나면 센서 읽기 에러발생하여 알아서 시스템리셋 할거임. */
						}
						else
						{
							WakeupTask_common_messageput(WAKEUP_ENABLE_E);
							#if 1
							static uint8_t mutex_fail_streak = 0; // [신뢰성] 연속 뮤텍스 실패 추적
								uint8_t max_retries = 3;         // 최대 재시도 횟수
							uint8_t retry_count = 0;
							uint32_t retry_delay_ms = 10;     // 재시도 간격 (밀리초)

							while (retry_count < max_retries) 
							{
								if (osMutexAcquire(myMutexId, 100) == osOK) // 100ms 대기 후 타임아웃
								{  
									// 공유 자원 접근 (예: 센서 데이터 읽기)
									sensor_status = parking_main(&data);
									osMutexRelease(myMutexId);  // 뮤텍스 해제
									mutex_fail_streak = 0; // 정상 획득 → 실패 누적 리셋
										break;  // 성공하면 반복 종료
								} else 
								{
									retry_count++;
									osDelay(retry_delay_ms);  // 재시도 전 대기
									// DBG_PRINT(TT_C_BLACK, "Retrying to acquire mutex...");
								}
							}

							if (retry_count == max_retries) 
							{
								// [신뢰성] 일시 경합 시 즉시 리셋 대신 이번 주기 스킵(상태 유지). 연속 10회 실패(데드락)일 때만 리셋.
								WakeupTask_common_messageput(WAKEUP_DISABLE_E);
								if (++mutex_fail_streak >= 10)
								{
									system_reset_with_resetcode(SYSRST_SENSREAD_MUTEX_ERR);
								}
								MainTask_evt_messageput(MAIN_SENSREAD_PROCESS_F, 0, false, false, NULL);
								break;
								// DBG_PRINT(TT_C_RED, "Failed to acquire mutex after max retries");
								// 필요 시 추가 예외 처리 (예: 기본값 설정, 오류 코드 반환 등)
							}
							#else
							if (osMutexAcquire(myMutexId, osWaitForever) == osOK) 
							{
								// 공유 자원 접근 (예: 센서 데이터 읽기)
								sensor_status = parking_main(&data);
								// 뮤텍스 해제
								osMutexRelease(myMutexId);
							} else 
							{
								// 뮤텍스를 얻지 못한 경우 처리
								DBG_PRINT(TT_C_BLACK, "mutex fail");
							}
							#endif
							WakeupTask_common_messageput(WAKEUP_DISABLE_E);
							int fire_temp = (sensor_status == EXIT_SUCCESS) ? (int)data.temp : 70; // 측정 실패 시 센티넬→상태 유지
							packet.detection = (data.car & 0x01) | ((data.obstruction & 0x01) << 1) | ((sensor_fire_detect(fire_temp) ? 1 : 0) << 2);
							packet.temp = data.temp;
							packet.weight_max = data.max;
							sensor_data_set(SPS_A121,(void*)&packet);
							SensorTask_common_messageput(SENSOR_READ_END_F, false);
						}
					}
				}
					break;
				case SENSOR_READ_END_F:
				{
					void* data_ptr = (void*)&sensor_data.a121;
					if(sensor_status == EXIT_SUCCESS)
					{
						MainTask_evt_messageput(MAIN_SENSREAD_PROCESS_F,0, true, false, data_ptr);
					}
					else
					{
						FATAL_PRINT("[SENSOR READ FAIL]");
						MainTask_evt_messageput(MAIN_SENSREAD_PROCESS_F,0, false, false, NULL);
						SensorTask_common_messageput(SENSOR_INIT_F, false);
					}
				}
					break;
				case SENSOR_READ_ACQUIRE_F:
				{
					read_lock = true;
				}
				break;
				case SENSOR_READ_RELEASE_F:
				{
					read_lock = false;
				}
				break;
				default:
					break;
			}

			/* 우선순위 설정 원복*/
			switch(msg.hdr.cmd)
			{
				case SENSOR_PRIORITY_TEST_E:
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

