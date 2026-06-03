/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*

							maintask.c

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
#define MAINTASK_FLAG 0x00000007U
#define MAINTASK_TEST_TIMER_TIMEOUT_SEC 16 // watchdog timeout이 32.768sec이기에 절반인 16초로 함.
#define MAINTASK_TEST_TIMER_TIMEOUT_MS (MAINTASK_TEST_TIMER_TIMEOUT_SEC * 1000)
#define PARKING_SENSOR_DETECT_CNT_MAX 0
#define PARKING_SENSOR_OF_CNT_MAX 20
#define PARKING_SENSOR_SHORT_PERIOD_MS (10 *1000)
#define MAINTASK_SYSINIT_CHECK_TIMER_TIMEOUT_SEC 20

#define MAINTASK_DETACH_TIMER_MS 100

#define MAINTASK_CAR_DETECT_TRANSMIT_WAIT_SEC 120
#define MAINTASK_CAR_DETECT_TRANSMIT_CNT_MAX 10
/*===========================================================================

								T Y P E   D E F

===========================================================================*/
typedef enum
{
	ETC_TIMER_NONE,
	ETC_TIMER_SYSINIT,
	ETC_TIMER_FWUPDATE,

	ETC_TIMER_MAX
}etc_timer_mode_def;

typedef enum
{
	SLIDE_SW_E_OFF_STATUS,
	SLIDE_SW_E_ON_STATUS,
	SLIDE_SW_E_POWER_OFF,

	SLIDE_SW_E_MAX
}slide_sw_evt_def;
/*===========================================================================

								Local Variable

===========================================================================*/
static bool first_boot_send;
/*===========================================================================

								Variable

===========================================================================*/
common_state_var_type common;
static user_deivce_mode_type device_mode;
static int fwupdate_packet_wait_cnt;
static etc_timer_mode_def etc_timer_mode;
static main_fwupdate_protocol_type fwu_pt_interface;
static osThreadId_t cli_use_id;
static bool sensor_read_stop;
static slide_sw_evt_def slide_sw_evt_state;
static bool repeat_datasend_set;
A121_TemperatureSensor fire_check_var = {20, false};
/*===========================================================================

								Callback

===========================================================================*/
void FreeRTOS_exceptionCb(void)
{
	system_reset_with_resetcode(SYSRST_FREERTOS_EXCEPT);
}
/*===========================================================================
FUNCTION MainTaskTimerCb

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void MainTaskTimerCb(void *argument)
{
  /* USER CODE BEGIN MainTaskTimerCb */
	MainTask_common_messageput(MAIN_TIMER_TIMEOUT_E);
}
/*===========================================================================
FUNCTION MainTaskTimerCb

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void main_etc_TimerCb(void *argument)
{
  /* USER CODE BEGIN MainTaskTimerCb */
	MainTask_common_messageput(MAIN_ETC_TIMER_TIMEOUT_E);
}
/*===========================================================================
FUNCTION MainTaskTimerCb

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void main_slide_sw_TimerCb(void *argument)
{
  /* USER CODE BEGIN MainTaskTimerCb */
	MainTask_common_messageput(MAIN_SLIDE_SW_E);
}
/*===========================================================================

								Local Func.

===========================================================================*/
/*===========================================================================
FUNCTION maintask_senread_process_start

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void maintask_senread_process_start(void)
{
	if(sensor_read_stop)
	{
		sensor_read_stop = false;
		SensorTask_common_messageput(SENSOR_READ_RELEASE_F, false);
		osDelay(1);
		MainTask_evt_messageput(MAIN_SENSREAD_PROCESS_F,0, false, true, NULL);
	}
}
/*===========================================================================
FUNCTION maintask_senread_process_stop

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void maintask_senread_process_stop(void)
{
	sensor_read_stop = true;
	SensorTask_common_messageput(SENSOR_READ_ACQUIRE_F, false);
	osDelay(1);
	AlarmTask_common_messageput(ALARM_SENSOR_READ_STOP_F);
}
/*===========================================================================
FUNCTION maintask_Timer_start

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void maintask_Timer_start(uint32_t ms)
{
	osStatus_t status;
	status = osTimerStart(MainTaskTimerHandle, ms);       // start timer
	if (status != osOK)
	{
		// Timer could not be started
		FreeRTOS_exceptionCb();
	}
	// DBG_PRINT(TT_C_YELLOW, "maintask_Timer_start");
}
/*===========================================================================
FUNCTION maintask_Timer_stop

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void maintask_Timer_stop(void)
{
	osStatus_t status;
	status = osTimerStop(MainTaskTimerHandle);       // start timer
	if((status != osOK) && (status != osErrorResource))
	{
		// Timer could not be started
		FreeRTOS_exceptionCb();
	}
}
/*===========================================================================
FUNCTION main_etc_Timer_start

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void main_etc_timer_start(etc_timer_mode_def mode, uint32_t ms)
{
	osStatus_t status;
	
	status = osTimerStart(main_etc_TimerHandle, ms);       // start timer
	if (status != osOK)
	{
		// Timer could not be started
		FreeRTOS_exceptionCb();
	}
	else
	{
		etc_timer_mode = mode;
	}
}
/*===========================================================================
FUNCTION main_etc_timer_stop

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void main_etc_timer_stop(void)
{
	osStatus_t status;
	status = osTimerStop(main_etc_TimerHandle);       // start timer
	if((status != osOK) && (status != osErrorResource))
	{
		// Timer could not be started
		FreeRTOS_exceptionCb();
	}
}
/*===========================================================================
FUNCTION main_etc_Timer_start

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void main_slide_sw_timer_start(uint32_t ms)
{
	osStatus_t status;
	
	status = osTimerStart(main_slide_sw_TimerHandle, ms);       // start timer
	if (status != osOK)
	{
		// Timer could not be started
		FreeRTOS_exceptionCb();
	}
}
/*===========================================================================
FUNCTION main_etc_timer_stop

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void main_slide_sw_timer_stop(void)
{
	osStatus_t status;
	uint32_t running_check = 0;
	running_check = osTimerIsRunning(main_slide_sw_TimerHandle);
	if(running_check == 1)
	{
		status = osTimerStop(main_slide_sw_TimerHandle);       // start timer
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
FUNCTION user_device_mode_set

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void user_device_mode_start(void)
{
	user_deivce_mode_type mode;
//	 user_device_mode_set(UDM_FWUPDATE_TEST);
//	osDelay(1000); // 다른 Task 일처리 끝내도록 딜레이 추가
/*  */
	/*  */
	mode = user_device_mode_get();
	switch(mode)
	{
		case UDM_NOT_USED:
		{
		}
		break;
		case UDM_PARKING_LORAWAN:
		{
			MainTask_common_messageput(MAIN_NETWORK_CHECK_F); // si_data_request(SI_LORA_JOIN_F,false,false,0);
		}
		break;
		case UDM_PARKING_NBIOT:
		{
			/* mode 설정 */
			si_info_var_type si_info = {0,};
			get_si_info_var(&si_info);
			MainTask_common_data_messageput(MAIN_MODE_F, false, si_info.lg.mode);
			// MainTask_common_messageput(MAIN_NETWORK_RSSI_F);
			/* 망 상태 확인 */
			// MainTask_common_messageput(MAIN_NETWORK_NUESTATS_F);
		}
		break;
		case UDM_PARKING_LORAWAN_RF_TEST:
		{
			// BLETask_common_messageput(BLE_ADV_DISABLED_F, true);
			WakeupTask_common_messageput(WAKEUP_ENABLE_E);
			NetworkTask_common_messageput(NETWORK_LORAWAN_RF_TEST_F);
		}	
		break;
		case UDM_PARKING_NBIOT_RF_TEST:
		{
			// BLETask_common_messageput(BLE_ADV_DISABLED_F, true);
			WakeupTask_common_messageput(WAKEUP_ENABLE_E);
		}
		break;
		case UDM_BLE_RF_TEST:
		{
			// BLETask_common_messageput(BLE_ADV_DISABLED_F, true);
			BLETask_common_messageput(BLE_FAST_ADV_ENABLED_F, true);
		}
		break;				
		case UDM_FWUPDATE_TEST:
		{
			// BLETask_common_messageput(BLE_ADV_DISABLED_F, true);
			WakeupTask_common_messageput(WAKEUP_ENABLE_E);
		}
		break;
		default:
		{
		}
		break;
	}
}
/*===========================================================================
FUNCTION MainTask_common_messageput

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void MainTask_fwu_pt_interface_set(osThreadId_t id)
{
	uint16_t datalength = 0;
	if(id == _IoTaskHandle)
	{
		fwu_pt_interface = MF_SERIAL_F;
	}
	else
	if(id == _BLETaskHandle)
	{
		fwu_pt_interface = MF_BLE_F;
	}
	else
	if(id == _SiTaskHandle)
	{
		#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT)
		fwu_pt_interface = MF_BC95G_F;
		#elif (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172)
		fwu_pt_interface = MF_RAK3172_F;
		#else
		fwu_pt_interface = MF_BC95G_F;
		#endif		
	}
	switch(fwu_pt_interface)
	{
		case MF_SERIAL_F:
		{
			datalength = 128;
			IoTask_uart_rx_mode_set(IO_UART_RX_HEX);
			osDelay(1000);// Io 메세지 출력하도록 큐 비우기 위한 딜레이, CLI응답값 "OK"보낼 수 있도록 함.
			IoTask_uart_tx_mode_set(IO_UART_TX_HEX);
		}
		break;
		case MF_BLE_F:
		{
			datalength = 128;
			BLETask_fwupdate_mode_set(true);
		}
		break;
		case MF_RAK3172_F:
		break;
		case MF_BC95G_F:
		{
			datalength = 512;
			SiTask_fwupdate_mode_set(true);
			osDelay(1000);// SI 메세지 출력하도록 큐 비우기 위한 딜레이, CLI응답값 "OK"보낼 수 있도록 함.
		}
		break;
		default:
		break;
	}
	fw_update_datalen_set(datalength);
}
/*===========================================================================
FUNCTION MainTask_fwu_pt_interface_restore

DESCRIPTION
pt : fwu_pt_interface
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void MainTask_fwu_pt_interface_restore(main_fwupdate_protocol_type pt)
{
	switch(pt)
	{
		case MF_SERIAL_F:
		{
			IoTask_uart_tx_mode_set(IO_UART_TX_ASCII);
			IoTask_uart_rx_mode_set(IO_UART_RX_ASCII);
		}
		break;
		case MF_BLE_F:
		{
			BLETask_fwupdate_mode_set(false);
		}
		break;
		case MF_RAK3172_F:
		break;
		case MF_BC95G_F:
		{
			SiTask_fwupdate_mode_set(false);
		}
		break;
		default:
		break;
	}
}
/*===========================================================================
FUNCTION MainTask_common_messageput

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void MainTask_fwu_pt_tx( main_fwupdate_protocol_type pt, uint8_t* data, uint16_t len)
{
	switch(pt)
	{
		case MF_SERIAL_F:
		{
			HEX_PRINT(data, len);
		}
		break;
		case MF_BLE_F:
		{
			BLETask_send_messageput(data, (uint8_t)len);
		}
		break;
		case MF_RAK3172_F:
		break;
		case MF_BC95G_F:
		{
			SiTask_socket_ota_send(data, len, CM2SM_FOTA);
		}
		break;
		default:
		break;
	}
}
/*===========================================================================
FUNCTION activation_check

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool activation_check(void)
{
	if(common.act_magic_num == CS_ACTIVATION_MAGICNUMBER)
	{
		return true;
	}
	else
	{
		return false;
	}
}
/*===========================================================================
FUNCTION update_temperature_status

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool update_temperature_status(main_evt_result_type evt, A121_TemperatureSensor *sensor) 
{
    bool alarm = false;
    if (evt.ptr == NULL)
    {
        return alarm;
    }
    
    def_a121_info* a121_ptr = (def_a121_info*)evt.ptr;
    sensor->current_temp = a121_ptr->temp;
    
    if (sensor->current_temp >= A121_FIRE_ALARM_TEMP) 
    {
        sensor->consecutive_high_reads++;

        if (sensor->consecutive_high_reads >= A121_CONFIRMATION_THRESHOLD && !sensor->fire_alarm) 
        {
            // 연속 초과 횟수 충족 시에만 경보 발생
            // EVT_PRINT("화재 경보: 온도가 %d/%d°C를 초과하였습니다!", sensor->current_temp, A121_FIRE_ALARM_TEMP);
            sensor->fire_alarm = true;
            alarm = true;
        }
        else if (sensor->fire_alarm)
        {
            // 화재 경보 상태 유지 중 메시지
            // EVT_PRINT("화재 경보 상태 유지 중: 현재 온도 %d°C", sensor->current_temp);
        }
    } 
    else 
    {
        // 온도가 한계 이하로 떨어지거나 초과하지 않았으면 연속 횟수 초기화
        sensor->consecutive_high_reads = 0;

        if (sensor->current_temp <= A121_FIRE_ALARM_TEMP - A121_HYSTERESIS && sensor->fire_alarm) 
        {
            // 히스테리시스 범위 이하로 떨어질 때 경보 해제
            // EVT_PRINT("화재 경보 해제: 온도가 %d°C로 낮아졌습니다.", sensor->current_temp);
            sensor->fire_alarm = false;
        }
        else if (!sensor->fire_alarm)
        {
            // 안전 범위 내에 있을 때
            // EVT_PRINT("온도가 안전 범위 내에 있습니다 (%d°C).", sensor->current_temp);
        }
    }
	EVT_PRINT("Temp AL:%d, %d/%d°C",sensor->fire_alarm, sensor->current_temp, A121_FIRE_ALARM_TEMP);
    return alarm;
}

/*===========================================================================
FUNCTION parking_car_detect_transmit_status

DESCRIPTION
// true : 전송가능
// false : 전송 불가능
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool parking_car_detect_transmit_status(void)
{
	static uint8_t trasmit_cnt;
    static uint32_t lastTransmitTick; // 처음 호출 시 시스템 시작 시간으로 설정
    uint32_t currentTick = 0;                      // 현재 시점 (초)

    currentTick = user_get_tick();                 // 현재 시간을 가져옴

    // 현재 시간과 마지막 전송 시간의 차이가 120초 이상인 경우
	uint32_t diff = TimeDiff(currentTick, lastTransmitTick);
    if (diff >= MAINTASK_CAR_DETECT_TRANSMIT_WAIT_SEC) 
	{
        lastTransmitTick = currentTick;  // 마지막 전송 시점을 갱신
		trasmit_cnt = 0;
        return true;                     // 전송 가능 상태 반환
    }
	else
	{
		// 120초 이내에 데이터를 전송함.
		
		// 최대 3번까진 봐줌.. 그러나 그 이상을 넘어가면 데이터 전송이 제한 됨.
		if(trasmit_cnt < MAINTASK_CAR_DETECT_TRANSMIT_CNT_MAX)
		{
			lastTransmitTick = currentTick;  // 마지막 전송 시점을 갱신
			trasmit_cnt++;
			return true;
		}
	}

    return false;                        // 전송 불가능 상태 반환
}


/*===========================================================================
FUNCTION parking_car_detection

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool parking_car_detection(main_evt_result_type evt, uint32_t* read_time_ms_out)
{
	static uint8_t detect_cnt;
	static uint8_t overflow_cnt;
	static bool old_detection;
	uint32_t sensor_read_time_ms = 0;
	uint16_t threshold = 0;
	uint16_t period = 0;
	a121_setval_read(&threshold, &period);
	// period = 1;
	sensor_read_time_ms = period * 1000;

	if(evt.init_flag)
	{
		*read_time_ms_out = sensor_read_time_ms;
		return false;
	}

	if(evt.ptr == NULL)
	{
		*read_time_ms_out = sensor_read_time_ms;
		return false;
	}


	def_a121_info* a121_ptr = (def_a121_info*)evt.ptr;
	def_a121_info a121 = {0,};
	a121.detection = (a121_ptr->detection & 0b00000101);// 차량(bit0)+화재(bit2) 변화 시 전송
	a121.temp = a121_ptr->temp;
	// DBG_PRINT(TT_C_MAGENTA,"CAR STATUS CHECKING:%d, %d", a121_ptr->detection, a121.detection);
	/* 여기서 parking 알고리즘 시작 */
	if(evt.result)
	{
		if (a121.detection != old_detection)
		{
			// DBG_PRINT(TT_C_MAGENTA,"CAR STATUS CHECKING ,car %s",old_detection ? "exist" : "None");
			/* 최종적으로 차가 있음을 감지하게 될 경우  */ 

			/* 전송 대기시간 확인 */
			detect_cnt++;
			if(detect_cnt >= PARKING_SENSOR_DETECT_CNT_MAX)
			{
				// DBG_PRINT(TT_C_GREEN,"%s CAR STATUS CHECK OK,car %s",once_force_data_send ? "Normal":"Force",a121.detection ? "exist" : "None");
				*read_time_ms_out = sensor_read_time_ms;
				old_detection = a121.detection;
				overflow_cnt = 0;
				detect_cnt = 0;
				// DBG_PRINT(TT_C_MAGENTA,"CAR data send");
				return true;
			}
			else
			{
				// DBG_PRINT(TT_C_MAGENTA,"CAR detect cnt:%d",(int)detect_cnt);
			}
		}
		else
		{
			overflow_cnt = 0;
			detect_cnt = 0;
			// DBG_PRINT(TT_C_MAGENTA,"CAR STATUS Clear");
		}
	}
	/* 측정주기 값 전달 */
	*read_time_ms_out = sensor_read_time_ms;
	/* overflow 확인하는 곳 */
	if(overflow_cnt > PARKING_SENSOR_OF_CNT_MAX)
	{
		overflow_cnt = 0;
		detect_cnt = 0;
		// DBG_PRINT(TT_C_RED,"CAR STATUS OF");
	}
	else
	{
		overflow_cnt++;
		// DBG_PRINT(TT_C_BLACK,"CAR STATUS OF Check cnt:%d/%d",overflow_cnt,PARKING_SENSOR_OF_CNT_MAX);
	}

	return false;
}
/*===========================================================================
FUNCTION parking_car_force_datasend

DESCRIPTION
강제적으로 전송할 때 쓰이는 함수. 
센서 값을 확보한 다음 전송하는 것을 목표로 하는 기능임.
현장에 설치했을 때 감지값을 확인하기 위함.
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
uint8_t g_hb_cnt = 0; /* [송신충돌FIX] 하트비트 카운터. 변화송신(입출차) 발생시 sensor_read_process에서 0으로 리셋 → 하트비트가 변화송신 직후 42초간 안 터져 모뎀 송신충돌 방지 */
bool parking_car_force_datasend(void)
{
    static uint8_t read_cnt = 0;

    if (read_cnt < 3)
	{
		read_cnt++;
        if (read_cnt == 3)
		{
            return true;  // 3번째 호출일 때만 데이터를 전송
        }
    }

    /* [출차 FIX] 빠른/일관된 입·출차 위해 단주기 하트비트 제거 — 변화송신만 사용(충돌 0).
     *  freeze해결+SF7로 변화송신이 신뢰성 있음. 유실 자가교정은 초장주기(180사이클=~21분)로만 둠
     *  → 평소 입·출차와 절대 안 겹치고, 만약의 유실도 결국 교정. */
    if (++g_hb_cnt >= 180) { g_hb_cnt = 0; return true; }
    return false;
}


/*===========================================================================
FUNCTION MainTask_system_init_check_process_start

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
static void MainTask_system_init_check_process_start(void)
{
	/* noinit set */
	noinit_init();
	/* debug on */
	debugger_onoff(true);
	/* 슬립 안들어가도록 설정 */
	WakeupTask_common_messageput(WAKEUP_ENABLE_E);
	/* 시스템 설정 정상확인 프로세스 시작 */
	MainTask_common_messageput(MAIN_SYSINIT_CHECK_F);
}
/*===========================================================================
FUNCTION MainTask_system_init_check_process_stop

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
static void MainTask_system_init_check_process(void)
{
	static uint32_t timer_sec;
	bool status = false;

	status = system_init_check();

	if(timer_sec >= MAINTASK_SYSINIT_CHECK_TIMER_TIMEOUT_SEC)
	{
		/* 슬립 진입 */
		WakeupTask_common_messageput(WAKEUP_DISABLE_E);

		/* debug on/off 여부 확인  */
		#if (USER_DEBUGGER_SUPPORTED == 1)
		// debugger_onoff(true);
		#else
		debugger_onoff(false);
		#endif
		status = system_init_necessary_check();
		if(status)
		{
			status = NewFirmware_check();
		}

		DBG_PRINT(TT_C_GREEN,"System init %s, Sleep start", status ? "Success" : "Fail");
		if(status == false)
		{	
			/* 시스템리셋 */
			osDelay(1000);
			system_reset_with_resetcode(SYSRST_SYSINITCHECK_FAIL);
		}
	}
	else
	{
		main_etc_timer_start(ETC_TIMER_SYSINIT, 1000);
		// DBG_PRINT(TT_C_GREEN,"System init Timer:%d/%d",(int)timer_sec, MAINTASK_SYSINIT_CHECK_TIMER_TIMEOUT_SEC);
	}
	timer_sec++;

}
/*===========================================================================
FUNCTION MainTask_led_status_ctrl

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
static void MainTask_led_status_ctrl(main_led_status_ctrl_type status)
{
	switch(status)
	{	case MLSC_LED_OFF: // LED 끄기
		{
			messageput_io_led_ctrl(IO_LED12_CTRL_OFF,0,0);
		}
		break;
		case MLSC_BLE_ADV_F: // 블루투스 광고 
		{
			messageput_io_led_ctrl(IO_LED1_CTRL_BLINK,500,(2*60*1000));
		}
		break;
		case MLSC_BLE_CONN_F: // 블루투스 연결
		{
			messageput_io_led_ctrl(IO_LED1_CTRL_ON,0,(60*60*1000));
		}
		break;		
		case MLSC_NET_DATASEND_F: // 사용안함
		{
			messageput_io_led_ctrl(IO_LED2_CTRL_BLINK, 500, (10*60*1000));
		}
		break;
		case MLSC_NET_CONN_FAIL_F: // 일시정지, 해지 등등 망 연결이 안됬을 때 빨강 파랑 번갈아가면서 점멸
		{
			messageput_io_led_ctrl(IO_LED12_ALTERNATE_BLINK,500,(10*1000));
		}
		break;
		case MLSC_NET_OTA_ERROR_F:  // 마땅히 넣을 곳이 없음.
		{
			messageput_io_led_ctrl(IO_LED12_CTRL_OFF,0,0);
		}
		break;
		case MLSC_NET_OTA_FAIL_F: // 부팅 시 기본설정하는 곳에서 재시도 6번시도하여 실패하게 되는 곳에 있음.
		{
			messageput_io_led_ctrl(IO_LED2_CTRL_ON,0,(10*60*1000));
		}
		break;
		case MLSC_NET_OTA_LOW_RSRP_F:  // rsrp 확인하는 곳에 있음.
		{
			messageput_io_led_ctrl(IO_LED12_CTRL_ON,0,(1*60*1000));
		}
		break;
		case MLSC_NET_OTA_HIGH_RSRP_F: // rsrp 확인하는 곳에 있음.
		{
			messageput_io_led_ctrl(IO_LED1_CTRL_ON,0,(1*60*1000));
		}
		break;
		case MLSC_NET_OTA_USIM_ERROR_F: // DEFAULT_SET의 CIMI 읽는 부분에서 오류가 발생하는 곳에 있음
		{
			messageput_io_led_ctrl(IO_LED2_CTRL_BLINK,500,(10*60*1000));
		}
		break;
		case MLSC_NET_OTA_USIM_PROVISIONING_F: // QCOTA 체크하는 곳에 있음.
		{
			messageput_io_led_ctrl(IO_LED1_CTRL_BLINK,500,(10*60*1000));
		}
		break;
		case MLSC_NET_POWER_OFF_F: // 네트워크 power off 시작 지점
		{
			messageput_io_led_ctrl(IO_LED12_CTRL_OFF,0,0);
		}
		break;
		case MLSC_NET_POWER_ON_F: // 네트워크 power on 시작 시점 
		{
			messageput_io_led_ctrl(IO_LED2_CTRL_ON,0,(10*60*1000));
		}
		break;
		case MLSC_NET_ATTACH_TRY_F: // boot_check 스테이트 설정하는 2곳에 넣어둠
		{
			messageput_io_led_ctrl(IO_LED2_CTRL_ON,0,(10*60*1000));
		}
		break;
		case MLSC_NET_ATTACH_COMPLETE_F: // boot check에서 정상 등록 확인하는 곳에 있음.
		{
			messageput_io_led_ctrl(IO_LED12_CTRL_OFF,0,0);
		}
		break;
		case MLSC_NET_LWM2M_TRY_FAIL_F: // BootStrap 시작하는 곳에서 재시도 해도 실패했을 경우 켜지도록 함.
		{
			messageput_io_led_ctrl(IO_LED12_ALTERNATE_BLINK,500,(10*1000));
		}
		break;
		case MLSC_NET_LWM2M_TRY_F: // BottStrap 시작할때 빨간색 LED 점멸 1초 주기로 점멸
		{
			messageput_io_led_ctrl(IO_LED2_CTRL_BLINK,1000,(10*60*1000));
		}
		break;		
		case MLSC_NET_LWM2M_COMPLETE_F: // BootStrap & Registration이 완료되면 파란색 5초간 점등
		{
			messageput_io_led_ctrl(IO_LED1_CTRL_ON,0,(5*1000));
		}
		break;
		case MLSC_NET_DETACH_TRY_F:
		{
			messageput_io_led_ctrl(IO_LED2_CTRL_BLINK,100,(10*60*1000));
		}
		break;											
		default:
		break;
	}
}
/*===========================================================================
FUNCTION slide_sw_evt_process

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
static void slide_sw_evt_process(bool status)
{
	/* 다시 읽어봐서 튀는 값인 지 확인. */
	GPIO_PinState pin_read = GPIO_PIN_RESET;
	static bool detach_status;
	bool attach_start = false;
	bool power_off = false;
	static uint32_t timer_sec;
	static uint32_t timer_ms;
	bool usim_Termination = false;// 유심 해지
	bool usim_suspension = false; // 유심 일시정지 
	if(status)
	{
		// FATAL_PRINT("Detach Success1");
		timer_ms = 0;
		detach_status = status;
	}
	pin_read = HAL_GPIO_ReadPin(SLIDE_SW_ON_GPIO_Port, SLIDE_SW_ON_Pin);
	if(pin_read == GPIO_PIN_RESET)
	{
		/* OFF */
		timer_ms += MAINTASK_DETACH_TIMER_MS;
		main_slide_sw_timer_start(MAINTASK_DETACH_TIMER_MS);
	}
	else
	{
		/* ON */
		/* detach가 시작했는 지 확인 */
		if(slide_sw_evt_state == SLIDE_SW_E_POWER_OFF)
		{
			attach_start = true;
		}
		slide_sw_evt_state = SLIDE_SW_E_ON_STATUS;
		timer_ms = 0;
	}

	/* 100ms 단위로 타이머가 발생되나, 1초마다 확인하도록 설정 함. */
	if(timer_sec != (timer_ms /1000))
	{
		iwdg_refresh();// 
		timer_sec = timer_ms / 1000;
		UART_PRINT("Switch Timer:%d[Sec]\r\n",(int)timer_sec);
		switch(slide_sw_evt_state)
		{
			case SLIDE_SW_E_OFF_STATUS:
			{
				// FATAL_PRINT("SLIDE SW OFF");
				if(timer_sec > 2) //sec
				{
					slide_sw_evt_state = SLIDE_SW_E_POWER_OFF;
					/* detach 시작 */
					network_disable_status_set(false);
					si_data_request(SI_DETACH_F,false,false,0);
					/* LED 깜빡 거려야함. */
					MainTask_led_status_ctrl_messageput(MLSC_NET_DETACH_TRY_F);
					UART_PRINT("Switch off, Detach start\r\n");	
				}
			}
			break;
			case SLIDE_SW_E_ON_STATUS:
			{
				/* OFF됬다가 다시 ON 될때 발생하는 이벤트 */
				// FATAL_PRINT("SLIDE SW ON");
				slide_sw_evt_state = SLIDE_SW_E_OFF_STATUS; // 초기 값으로 설정
				main_slide_sw_timer_stop();
				/* Detach 활성화 확인 */
				if(attach_start)
				{
					detach_status = false;
					MainTask_led_status_ctrl_messageput(MLSC_LED_OFF);
					si_data_request(SI_ATTACH_F,false,false,0);
					UART_PRINT("switch on, Attach start\r\n");							
				}
			}
			break;
			case SLIDE_SW_E_POWER_OFF: // 타임아웃용
			{
				// FATAL_PRINT("SLIDE SW POWER OFF");
				power_off = ((timer_sec > 15) && (detach_status == true)) ||
							(timer_sec > 30);

				if(network_disable_status_get() == true)
				{
					power_off = true;
				}
				network_usim_status(&usim_Termination, &usim_suspension);
				if((usim_Termination == true) || (usim_suspension == true)) // 일시정지 또는 해지상태 일때 바로 끄도록 함.
				{
					power_off = true;
				}

				if(power_off)
				{
					main_slide_sw_timer_stop();
					MainTask_led_status_ctrl_messageput(MLSC_LED_OFF);
					UART_PRINT("switch, POWER OFF\r\n");
					osDelay(100);
					HAL_GPIO_WritePin(POWER_HOLD_GPIO_Port, POWER_HOLD_PIN, GPIO_PIN_RESET);
					osDelay(5000);
				}
			}
			break;
			default:
			break;
		}
	}
}
/*===========================================================================
FUNCTION event_key_evt_process

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
static void event_key_evt_process(void)
{
	bool ble_adv_active;
	ble_adv_active = BLETask_adv_status_get();

	// EVT_PRINT("MAIN_EVEVT_KEY_E, BLE_key_status:%s", ble_adv_active ? "Stop":"Start");
	if(ble_adv_active)
	{
		BLETask_common_messageput(BLE_FORCE_DISCONNECTION_F, false);
	}
	else
	{
		BLETask_common_messageput(BLE_FAST_ADV_ENABLED_F, true);
	}	
}
/*===========================================================================
FUNCTION network_send_result_process

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
static void network_send_result_process(uint8_t evt_cmd, bool status)
{
	/* Schedule event 확인 */
	if(status)
	{
		if((evt_cmd == SI_SOCKET_DATA_SEND_F) || (evt_cmd == SI_LORA_DATA_SEND_F) )
		{
			MainTask_sch_evt_messageput(SEI_24HOUR_SEND_OF, true, FORCED_SERVER_SEND_MAX);
			ScheduleEvents_refresh(SEI_25HOUR_SERVER_SEND_ERR);
		}
		else if(evt_cmd == SI_LORA_INFO_SEND_F)
		{
			// code 초기화
			reset_system_resetcode(); 
		}
		ScheduleEvents_refresh(SEI_BATTERY_READ_START_OF);
		SiTask_data_resend_status_set(false);
	}
	CLI_PRINT("NETWORK_SEND %s\r\n", status ? "OK":"FAIL");

	#if !(WIRELESS_MODE_NBIoT_TEST_CODE || WIRELESS_MODE_RAK3172_TEST_CODE)
	if(SiTask_data_resend_status_get() == true)
	{
		/* 재전송 시도  */
		if(evt_cmd == SI_LGUPLUS_SOCKET_DATA_SEND_F)
		{
			MainTask_common_messageput(MAIN_LGUPLUS_QUALITYREPORT_SEND_F);
		}
		else if(evt_cmd == SI_LORA_INFO_SEND_F)
		{
			MainTask_common_messageput(MAIN_NETWORK_INFO_SEND_F);
		}
		else
		{
			MainTask_common_messageput(MAIN_NETWORK_SEND_F);
		}
		CLI_PRINT("NETWORK RESEND START\r\n");
	}
	else
	{
		/* [BLE-VEHICLE-ID] 설정(threshold=15/period=7)은 NV 미설정 디바이스는 펌웨어 기본값 자동사용.
		 *  이 데스크유닛은 1회 enforce로 NV에 적용 완료(15,7). 부팅 flash-write enforce는 WDT(HSEM) 유발해 제거.
		 *  현장 튜닝은 CS+A121로(serial). */
		first_boot_send_set();
		/* 1초 타이머 종료 */
		AlarmTask_common_messageput(ALARM_1SEC_STOP_F);
		/* 데이터 전송 시도가 끝나고 다시 센서 측정 시도 */
		MainTask_common_messageput(MAIN_SENSREAD_START_SET_F);
	}
	#endif/* !(WIRELESS_MODE_NBIoT_TEST_CODE || WIRELESS_MODE_RAK3172_TEST_CODE) */

	if(repeat_datasend_set)
	{
		AlarmTask_common_messageput(ALARM_1SEC_START_F);
		MainTask_common_messageput(MAIN_NETWORK_SEND_F);
		ScheduleEvents_refresh(SEI_SENSOR_READ_ERR); // 리셋 방지용..
	}
	#if WIRELESS_MODE_NBIoT_TEST_CODE
	// datasend_check_wait = true;
	AlarmTask_common_messageput(ALARM_1SEC_START_F);
	MainTask_common_messageput(MAIN_NETWORK_RSSI_F);
	MainTask_common_messageput(MAIN_NETWORK_SEND_F);
	ScheduleEvents_refresh(SEI_SENSOR_READ_ERR); // 리셋 방지용..
	#elif WIRELESS_MODE_RAK3172_TEST_CODE
	// datasend_check_wait = true;
	AlarmTask_common_messageput(ALARM_1SEC_START_F);
	MainTask_common_messageput(MAIN_NETWORK_SEND_F);
	ScheduleEvents_refresh(SEI_SENSOR_READ_ERR); // 리셋 방지용..
	#endif
}
/*===========================================================================
FUNCTION network_suspension_process

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
static void network_suspension_process(bool status)
{
	uint32_t interval = 0;
	if(status)
	{
		ScheduleEvents_control(SEI_24HOUR_SEND_OF, false);
		ScheduleEvents_control(SEI_25HOUR_SERVER_SEND_ERR, false);
		// ScheduleEvents_control(SEI_LGUPLUS_ERRORREPORT_SEND, false);
		/* 스케줄 활성화 */
		interval = ScheduleEvents_set_next_delay();// 2분-> 8분 -> 32분 -> 24시간 -> 48시간 -> 48시간 반복 
		ScheduleEvents_set_timer(SEI_LGUPLUS_SUSPENSION_SEND, true, interval); 
		LGUPLUS_TEST_PRINT(" Next suspension timer set for %d seconds from now",(int)interval);
	} 
	else
	{
		ScheduleEvents_control(SEI_24HOUR_SEND_OF, true);
		ScheduleEvents_control(SEI_25HOUR_SERVER_SEND_ERR, true);
		// ScheduleEvents_control(SEI_LGUPLUS_ERRORREPORT_SEND, true);
		/* 스케줄 비활성화 */
		ScheduleEvents_set_next_delay_clear();
		ScheduleEvents_set_timer(SEI_LGUPLUS_SUSPENSION_SEND, false, 0xFFFFFFFF); //  사용안하니까 인터벌은 맥스값으로 설정
	}
	EVT_PRINT("suspension schedule %s", status ? "enabled":"disabled");
}
/*===========================================================================
FUNCTION network_key_check_process

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
static bool network_key_check_process(void)
{
#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172)
	/* lora 키가 설정되어 있는 지 확인하고, 없으면 짧게 광고하도록 함. */
	if(strlen((char*)&si_info.lora))
	{
		return true;
	}
	else
	{
		return false;
	}
#else
	return true;
#endif
}
/*===========================================================================
FUNCTION sensor_read_process

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
static void sensor_read_process(main_evt_result_type evt, bool result)
{
	if(sensor_read_stop)
	{
		return;
	}

	if(activation_check())
	{
		AlarmTask_set_messageput(ALARM_SENSOR_READ_STOP_F,0);
	}
	else
	{
		uint32_t sensor_read_time_ms = 0;
		bool ready = false, force = false;
		bool ble_defer_send = false; /* [BLE] 점유 onset시 BLE스캔 끝까지 occupancy 송신 보류(단일송신) */

		ready = parking_car_detection(evt, &sensor_read_time_ms);
		update_temperature_status(evt, &fire_check_var); /* 온도상태 갱신/로그용 — 화재 송신·표시는 detection bit2(급상승)로 일원화 */
		force = parking_car_force_datasend();
#if PRODUCT_BLE_VEHICLE_ID
		/* [BLE-VEHICLE-ID] 점유 발생(free→occupied 확정) 순간에만 차량 비콘 1회 스캔(별도 비콘프레임).
		 *  occupancy는 아래에서 즉시 송신(사이클·알람 보존=WDT 안전). 비콘은 ~1.5s 후 capture_end가 추가 송신.
		 *  표시 시간차는 백엔드 '확인중'으로 처리. 주차 후 재스캔 안 함(옆자리 비콘 무시), 출차시 비콘 무효화. */
		{
			extern volatile uint8_t g_vehicle_beacon_valid;
			uint8_t occ_now = (evt.ptr && (((def_a121_info*)evt.ptr)->detection & 0x01)) ? 1 : 0;
			if(ready && occ_now)
			{
				/* 점유 onset → BLE 1회 스캔. occupancy 즉시송신 보류:
				 *  스캔 끝(capture_end)에서 점유+비콘을 '단일 프레임'으로 1번만 송신
				 *  → 점유와 차량식별 동시 마무리(확인중 분리/이중송신 제거). */
				BLETask_common_messageput(BLE_SCAN_ONCE_F, false);
				ble_defer_send = true;
			}
			else if(ready && !occ_now)
			{
				g_vehicle_beacon_valid = 0; /* 출차 → 비콘 무효화, 즉시송신(보류안함) */
			}
		}
#endif
		/* 센서 측정 시간 설정 */
		if((ready || force) && !ble_defer_send)
		{
			/* 측정이 다되어 데이터 전송 */
			if(network_key_check_process())
			{
				MainTask_common_messageput(MAIN_NETWORK_SEND_F);
				SiTask_data_resend_status_set(false);
				{ extern uint8_t g_hb_cnt; g_hb_cnt = 0; } /* [송신충돌FIX] 변화송신 직후 하트비트 카운터 리셋 */
				/* [출차 FIX] 송신해도 다음 측정알람 즉시 등록 → 센서 측정이 송신과 독립적으로 7초주기 지속(LOCK제거와 짝). */
				AlarmTask_set_messageput(ALARM_SENSOR_READ_START_F, sensor_read_time_ms);
			}
			else
			{
				/* 키가 없으면 광고만 하도록 함. */
				BLETask_common_messageput(BLE_FAST_ADV_ENABLED_F, true);
				/* 평소대로 알람 등록  */
				AlarmTask_set_messageput(ALARM_SENSOR_READ_START_F, sensor_read_time_ms);
			}
		}
		else
		{
			/* 평소대로 알람 등록  */
			AlarmTask_set_messageput(ALARM_SENSOR_READ_START_F, sensor_read_time_ms);
		}
		/* 센서 측정 결과 */
		if(result)
		{
			ScheduleEvents_refresh(SEI_SENSOR_READ_ERR);
		}
	}	
}
/*===========================================================================
FUNCTION schdule_evt_process

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
static void schdule_evt_process(schedule_evt_id_def evt_id, bool used, uint32_t time)
{
	uint32_t sec = 0;
	bool used_flag = true;

	switch(evt_id)
	{
		case SEI_24HOUR_SEND_OF:
		{
			sec = FORCED_SERVER_SEND_MAX;
			sec += lguplus_distributed_time_get();
		}
		break;
		case SEI_25HOUR_SERVER_SEND_ERR:
		{

		}
		break;
		case SEI_SENSOR_READ_ERR:
		{

		}
		break;
		case SEI_23HOUR_ACTIVATION_OF:
		{

		}
		break;
		case SEI_24HOUR_BATTERY_READ_OF:
		{

		}
		break;
		case SEI_BATTERY_READ_START_OF:
		{

		}
		break;
		case SEI_LGUPLUS_QUALITYREPORT_SEND:
		{
			sec = LGUPLUS_QUALITYREPORT_SEND_MAX;
			sec += lguplus_distributed_time_get();
			EVT_PRINT("LGU+ Quality Report send time set:%d", (int)sec);
		}
		break;
		case SEI_LGUPLUS_ERRORREPORT_SEND:
		{

		}
		break;	
		case SEI_LGUPLUS_SUSPENSION_SEND:
		{

		}
		break;
		case SEI_LGUPLUS_MODULE_FOTA_REQ:
		{
			sec = LGUPLUS_MODULE_FOTA_REQ_MAX;
			sec += lguplus_distributed_time_get();
		}
		break;
		case SEI_ONCE_WAKEUP:
		{
			sec = time;
			// EVT_PRINT("wakeup set sec:%d", (int)time);
		}
		break;		
		default:
		break;
	}
	if(!sec)
	{
		used_flag = false;
	}
	ScheduleEvents_set_timer(evt_id, used_flag, sec);
	// EVT_PRINT("schedule event set, id:%d, used:%d, sec:%d", (int)evt_id, used_flag, (int)sec);
}
/*===========================================================================
FUNCTION maintask_mode_process

DESCRIPTION
0: 사용안함(기본 기능), 1: debug(debug level 0으로 함), 2: Test(슬립에 안들어가도록 함)
3: PIN 활성화(테스트용이며 슬립에 안들어감)
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
static void maintask_mode_process(main_mode_type mode)
{
	switch(mode)
	{
		case MM_NONE_F:
		{
			/* 초기 기본 */
			debug_level_set = DBG_LV_CLI;
		}
		break;
		case MM_ALL_LOG_F:
		{
			/* 초기 기본 */
			debug_level_set = DBG_LV_INFO;
		}
		break;		
		case MM_INFO_SLEEP_F:
		{
			BLETask_common_messageput(BLE_ADV_DISABLED_F, true);
			debug_level_set = DBG_LV_INFO;			
		}
		break;
		case MM_INFO_NONE_SLEEP_F:// LGU+ 기본 인증용
		{
			BLETask_common_messageput(BLE_ADV_DISABLED_F, true);
			debug_level_set = DBG_LV_INFO;
			WakeupTask_common_messageput(WAKEUP_ENABLE_FOREVER_E);
		}
		break;
		case MM_REPEAT_DATASEND_NONE_SLEEP_F:// LGU+ 지속적으로 데이터를 쏘는 기능
		{
			repeat_datasend_set = true;
			BLETask_common_messageput(BLE_ADV_DISABLED_F, true);
			debug_level_set = DBG_LV_INFO;
			WakeupTask_common_messageput(WAKEUP_ENABLE_FOREVER_E);			
		}
		break;
		case MM_PSM_DISABLED_NONE_SLEEP_F:// LGU+ PSM모드 끄는 기능
		{
			BLETask_common_messageput(BLE_ADV_DISABLED_F, true);
			psm_mode_set(0); // PSM OFF
			debug_level_set = DBG_LV_INFO;
			WakeupTask_common_messageput(WAKEUP_ENABLE_FOREVER_E);			
		}
		break;
		case MM_DISABLE_NONE_SLEEP_F:// LGU+ PIN화면 MODE 테스트용
		{
			BLETask_common_messageput(BLE_ADV_DISABLED_F, true);
			MainTask_pin_check_messageput(NULL, PIN_CP_RES_PIN_SET_START, 0);
			debug_level_set = DBG_LV_DISABLE;
			WakeupTask_common_messageput(WAKEUP_ENABLE_FOREVER_E);
		}
		break;
		case MM_AT_CMD_NONE_SLEEP_F:// LGU+ 네트워크 통신 모듈 커맨드 테스트용
		{
			debug_level_set = DBG_LV_ATCMD;
			WakeupTask_common_messageput(WAKEUP_ENABLE_FOREVER_E);			
		}
		break;					
		default:
		break;
	}
}
/*===========================================================================
FUNCTION maintask_systemcheck

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void maintask_systemcheck(void)
{
	/* 와치독 체크 */
	if(RESET != __HAL_RCC_GET_FLAG(RCC_FLAG_IWDGRST))
	{
		/* Reset : IWDG */
		FATAL_PRINT("Reset : IWDG");
		__HAL_RCC_CLEAR_RESET_FLAGS();
		set_system_reset_code_bit(SYSRST_WDT);
	}
	/* 시스템리셋 체크  */
	if(system_reset_check() == true)
	{
		/* Reset : IWDG */
		FATAL_PRINT("Reset : Software reset");
		system_reset_check_set(false);
	}	
}
/*===========================================================================
FUNCTION maintask_init

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void maintask_init(void)
{
	ScheduleEvents_init();
	MainTask_common_messageput(MAIN_TIMER_TIMEOUT_E);
	MainTask_common_messageput(MAIN_ACTIVATION_F); // NvTask init이 끝날때  처리해야함.
	MainTask_system_init_check_process_start();// nv_init보다 먼저 해야함..
	UART_PRINT("\r\nFirmware version:%s%s\r\n",CS_FIRMWARE_VERSION_FIRST,CS_FIRMWARE_VERSION_LAST_PACKET);
	osDelay(1000);// 다른 Task 일처리 끝내도록 딜레이 추가
	user_device_mode_start();
}
/*===========================================================================
FUNCTION maintask_timer_process

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void maintask_timer_process(uint32_t cnt)
{
	iwdg_refresh();
	maintask_Timer_start(MAINTASK_TEST_TIMER_TIMEOUT_MS);
	CheckAndProcessEvent(MAINTASK_TEST_TIMER_TIMEOUT_SEC);
	
	uint32_t lp_enter_cnt = user_sleep_start_time_get();
	uint32_t lp_enter_exit_cnt = user_sleep_end_time_get();
	uint32_t sleeptime = lp_enter_exit_cnt - lp_enter_cnt;
	uint32_t lp_exit_cnt = user_sleep_exit_cnt_get();
	uint32_t sleep_time_sec = user_get_tick();
	// DBG_PRINT(TT_C_YELLOW, "MAINTASK TIMEOUT cnt:%d,lp_en:%u,lp_ex:%u,sleeptime:%d,lp_exit_cnt:%d,AccumTime:%d[sec]", (int)cnt,(int)lp_enter_cnt,(int)lp_enter_exit_cnt,(int)sleeptime,(int)lp_exit_cnt,(int)sleep_time_sec);
	DBG_PRINT(TT_C_YELLOW, "Timeout, %d,%u,%u,%d,%d,%d,0x%X", (int)cnt,(int)lp_enter_cnt,(int)lp_enter_exit_cnt,(int)sleeptime,(int)lp_exit_cnt,(int)sleep_time_sec,(int)get_full_system_resetcode());
	user_sleep_time_clear();
	
}
/*===========================================================================
FUNCTION maintask_firmware_update

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void maintask_firmware_update(uint8_t* ptr, uint16_t len)
{
	static uint32_t fw_tickstart;
	static bool once_check;
	main_fwupdate_protocol_type pt = fwu_pt_interface; 
	uint8_t data[MAX_RECV_DEBUGMSG_LEN] = {0,};
	uint32_t size = len;

	firmware_update_def state = FUD_NONE;

	/* 여기에 들어오는 데이터는 무조건 hex값으로 들어와야함.. hexstring으로 들어오게되면 처리 못함. */
	/* start packet 5초간 기다리기 */
	iwdg_refresh();
	if(fw_update_start_packet_wait(ptr, size))
	{
		if(once_check == false)
		{
			osDelay(1000);// 모든 스트링데이터 처리하도록 딜레이 처리 
			maintask_Timer_stop();
			maintask_senread_process_stop();
			/* start packet 확인 완료 */
			osDelay(1000);// 모든 스트링데이터 처리하도록 딜레이 처리 
			size = 0;
			once_check = true;
			fw_tickstart = HAL_GetTick();
			WakeupTask_common_messageput(WAKEUP_ENABLE_E);
		}
		else
		{
			/* 5분마다 리프래쉬 */
			if((HAL_GetTick() - fw_tickstart) > (60 * 5 * 1000))
			{
				WakeupTask_common_messageput(WAKEUP_ENABLE_E);
				fw_tickstart = HAL_GetTick();						
				// EVT_PRINT("WAKEUP START:%d",(int)(HAL_GetTick()-fw_tickstart));		
			}							
			/* 원본 데이터 복사  */
			if( (size != 0) && (size < MAX_RECV_DEBUGMSG_LEN) )
			{
				memcpy(data, ptr, size);
				memset(ptr, 0 , MAX_RECV_DEBUGMSG_LEN);
			}
		}
		/* fw update 처리 */
		bool success = false;
		bool fw_status = fw_update_process(data, &size, &state, &success);
		UNUSED(fw_status);
		/* 예외 처리 */
		if( (state == FUD_REQUEST) || (state == FUD_END_REQ) )
		{
			MainTask_fwu_pt_tx(pt, data, size);
			main_etc_timer_start(ETC_TIMER_FWUPDATE, 2000); // timeout
		}
		else
		if(state == FUD_END_RES)
		{
			/* 펌웨어 업데이트 종료 */
			WakeupTask_common_messageput(WAKEUP_DISABLE_E);
			once_check = false;
			fwupdate_packet_wait_cnt = 0;
			main_etc_timer_stop();
			MainTask_fwu_pt_interface_restore(pt);
			maintask_Timer_start(MAINTASK_TEST_TIMER_TIMEOUT_MS);
			MainTask_common_messageput(MAIN_SENSREAD_START_SET_F);	// maintask_senread_process_start();
			fw_update_type info = {0,};
			fw_update_init_info_get(&info);

			CLI_PRINT("\r\nFW update %s, size:%d, CRC16:0x%X,ver:%.3f\r\n",success ? "Success":"Fail",(int)info.binary_total_size, (int)info.binary_total_crc16, (float)info.fw_ver/1000);
			if(success)
			{
				/* 펌웨어업데이트 정상 완료, 부트로더 점프 시작 */
				osDelay(1000);
				system_reset_with_resetcode(SYSRST_FWUPDATTE);
			}
		}
	}
	else
	{
		if(fwupdate_packet_wait_cnt < 5)
		{
			/* 데이터 전송 구간 */
			switch(pt)
			{
				case MF_SERIAL_F:
				break;
				case MF_BLE_F:
				break;
				case MF_RAK3172_F:
				break;
				case MF_BC95G_F:
				break;
				default:
				break;
			}
			fwupdate_packet_wait_cnt++;
			main_etc_timer_start(ETC_TIMER_FWUPDATE, 1000);
			// CLI_PRINT("wait start packet %d/5[sec]\r\n",(int)fwupdate_packet_wait_cnt);
		}
		else
		{
			fwupdate_packet_wait_cnt = 0;
			MainTask_fwu_pt_interface_restore(pt);
			CLI_PRINT("wait start packet timeout 5[sec]\r\n");
		}
	}
}
/*===========================================================================
FUNCTION activation_process

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void activation_process(void)
{
	if(activation_check())
	{
		/* Activation 스케줄러 활성화 */
		ScheduleEvents_control(SEI_23HOUR_ACTIVATION_OF, true);
		/* 센서 읽기 스케줄러 비활성화 */
		ScheduleEvents_control(SEI_SENSOR_READ_ERR, false); 
		AlarmTask_common_messageput(ALARM_SENSOR_READ_STOP_F);
		// DBG_PRINT(TT_C_RED,"ACTIVATION START");
	}
	else
	{
		/* Activation 스케줄러 비활성화 */
		ScheduleEvents_control(SEI_23HOUR_ACTIVATION_OF, false);
		/* 센서 측정 스케줄러 활성화 */
		// ScheduleEvents_control(SEI_SENSOR_READ_ERR, true); 
		/* 센서 측정 시작 */
		MainTask_evt_messageput(MAIN_SENSREAD_PROCESS_F,0, false, true, NULL);
		// DBG_PRINT(TT_C_BLACK,"ACTIVATION PASS");
	}
}
/*===========================================================================
FUNCTION maintask_network_check_process

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void maintask_network_check_process(void)
{
	#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT)
	si_data_request(SI_SOCKET_DATA_SEND_F,false,false,0);
	// MainTask_common_messageput(MAIN_NETWORK_NUESTATS_F);
	#elif (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172) 
	si_data_request(SI_LORA_JOIN_F,false,false,0);
	/* 센서 타이머 정지 */
	maintask_senread_process_stop();
	MainTask_common_messageput(MAIN_NETWORK_INFO_SEND_F);
	#endif
}
/*===========================================================================
FUNCTION maintask_network_send_process

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void maintask_network_send_process(void)
{
	#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT)
	si_data_request(SI_SOCKET_DATA_SEND_F,false,false,0);
	// MainTask_common_messageput(MAIN_NETWORK_NUESTATS_F);
	#elif (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172) 
	si_data_request(SI_LORA_DATA_SEND_F,false,false,0);
	#endif
	/* [출차 FIX] 데이터 송신 중 센서 LOCK 제거 → 송신지연(LBT/듀티) 중에도 센서가 7초주기로 계속 측정,
	 *  출차(car=0) 즉시감지·다음송신 탑재(검증: 실주차 출차 4초). A121=SPI/RAK=UART 별개라 동시동작 가능. */
	// maintask_senread_process_stop();
	/* 1초 타이머 시작 */
	AlarmTask_common_messageput(ALARM_1SEC_START_F);
	CLI_PRINT("MAIN_NETWORK_SEND_F START\r\n");
}
/*===========================================================================

								Shared Func.

===========================================================================*/
/*===========================================================================
FUNCTION user_device_mode_set

DESCRIPTION
디바이스 모드는 말 그대로 장치 모드상태이며, 부팅 시 정해지는 모드이다.
이 기능은 기본기능에 추가로 디버깅 및 테스트를 할 수 있으며, 코드 수정을 통해서만 
모드를 바꿀 수 있다.
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void user_device_mode_set(user_deivce_mode_type mode)
{
	device_mode = mode;
}
/*===========================================================================
FUNCTION user_device_mode_get

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
user_deivce_mode_type user_device_mode_get(void)
{
	return device_mode;
}
/*===========================================================================
FUNCTION MainTask_common_messageput

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void MainTask_common_messageput(main_name_type cmd)
{
	osStatus_t status;
	main_cmd_type msg = {0,};
	msg.common.hdr.cmd = cmd;
	msg.common.hdr.id = osThreadGetId();
	status = osMessageQueuePut(Main_MsgQueueHandle, &msg, 0, osWaitForever);
	if (status != osOK)
	{
		FreeRTOS_exceptionCb();
	}
}
/*===========================================================================
FUNCTION MainTask_common_data_messageput

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void MainTask_common_data_messageput(main_name_type cmd, bool stat, uint32_t data)
{
	osStatus_t status;
	main_cmd_type msg = {0,};
	msg.common.hdr.cmd = cmd;
	msg.common.hdr.id = osThreadGetId();
	msg.common.status = stat;
	msg.common.data = data;
	status = osMessageQueuePut(Main_MsgQueueHandle, &msg, 0, osWaitForever);
	if (status != osOK)
	{
		FreeRTOS_exceptionCb();
	}
}
/*===========================================================================
FUNCTION MainTask_net_usim_suspension_messageput

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void MainTask_net_usim_suspension_messageput(bool suspension)
{
	osStatus_t status;
	main_cmd_type msg = {0,};
	msg.net.hdr.cmd = MAIN_NETWORK_SUSPENSION_INIT_F;
	msg.net.hdr.id = osThreadGetId();
	msg.net.suspension = suspension;
	status = osMessageQueuePut(Main_MsgQueueHandle, &msg, 0, osWaitForever);
	if (status != osOK)
	{
		FreeRTOS_exceptionCb();
	}
}
/*===========================================================================
FUNCTION MainTask_common_isr_messageput

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void MainTask_common_isr_messageput(main_name_type cmd)
{
	osStatus_t status;
	main_cmd_type msg = {0,};
	msg.common.hdr.cmd = cmd;
	msg.common.hdr.id = osThreadGetId();
	status = osMessageQueuePut(Main_MsgQueueHandle, &msg, 0, 0);
	if (status != osOK)
	{
		FreeRTOS_exceptionCb();
	}
}
/*===========================================================================
FUNCTION MainTask_common_messageput

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void MainTask_cli_messageput(char* ptr, bool sync, bool* cli_status)
{
	osStatus_t status;
	main_cmd_type msg = {0,};
	msg.cli.hdr.cmd = MAIN_CLI_F;
	msg.cli.hdr.id = osThreadGetId();
	msg.cli.sync = sync;
	safe_strncpy((char*)msg.cli.data, ptr);
	msg.cli.status = cli_status;
	status = osMessageQueuePut(Main_MsgQueueHandle, &msg, 0, osWaitForever);
	if (status != osOK)
	{
		FreeRTOS_exceptionCb();
	}

	if(sync)
	{
		osThreadFlagsWait(MAINTASK_FLAG, osFlagsWaitAny, osWaitForever);
	}
}
/*===========================================================================
FUNCTION MainTask_fw_update_messageput

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void MainTask_fw_update_messageput(uint8_t* ptr, uint16_t len)
{
	osStatus_t status;
	main_cmd_type msg = {0,};
	msg.fwu.hdr.cmd = MAIN_FWUPDATE_F;
	msg.fwu.hdr.id = osThreadGetId();
	memcpy(msg.fwu.data, ptr, len);
	msg.fwu.len = len;
	status = osMessageQueuePut(Main_MsgQueueHandle, &msg, 0, osWaitForever);
	if (status != osOK)
	{
		FreeRTOS_exceptionCb();
	}
}
/*===========================================================================
FUNCTION MainTask_evt_messageput

DESCRIPTION
result: 센서 측정 여부 -> 성공/실패
init_flag : 먼가 센서 처리하기전에 초기화같은걸 하고싶을때 하는거.. 이거가지고 어떻게 처리할지는 알아서..
data_ptr : 여러개 포인터 값을 받을 수 있도록 함.. 뒷단에서 알아서 포인터에 맞게 처리 하세요~
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void MainTask_evt_messageput(main_name_type cmd, uint8_t evt_cmd, bool result, bool init_flag, void* data_ptr)
{
	osStatus_t status;
	main_cmd_type msg = {0,};
	msg.evt.hdr.cmd = cmd;
	msg.evt.hdr.id = osThreadGetId();
	msg.evt.evt_cmd = evt_cmd;
	msg.evt.result = result;
	if(data_ptr != NULL)
	{
		msg.evt.ptr = data_ptr;
	}
	msg.evt.init_flag = init_flag;
	status = osMessageQueuePut(Main_MsgQueueHandle, &msg, 0, osWaitForever);
	if (status != osOK)
	{
		FreeRTOS_exceptionCb();
	}
}
/*===========================================================================
FUNCTION MainTask_evt_messageput

DESCRIPTION
result: 센서 측정 여부 -> 성공/실패
init_flag : 먼가 센서 처리하기전에 초기화같은걸 하고싶을때 하는거.. 이거가지고 어떻게 처리할지는 알아서..
data_ptr : 여러개 포인터 값을 받을 수 있도록 함.. 뒷단에서 알아서 포인터에 맞게 처리 하세요~
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void MainTask_led_status_ctrl_messageput(main_led_status_ctrl_type stat)
{
	osStatus_t status;
	main_cmd_type msg = {0,};
	msg.led.hdr.cmd = MAIN_NETWORK_LED_STATUS_CTRL_F;
	msg.led.hdr.id = osThreadGetId();
	msg.led.status = stat;
	status = osMessageQueuePut(Main_MsgQueueHandle, &msg, 0, osWaitForever);
	if (status != osOK)
	{
		FreeRTOS_exceptionCb();
	}
}
/*===========================================================================
FUNCTION MainTask_common_data_messageput

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void MainTask_sch_evt_messageput(schedule_evt_id_def id, bool used, uint32_t time)
{
	osStatus_t status;
	main_cmd_type msg = {0,};
	msg.sch.hdr.cmd = MAIN_SCHDULE_EVT_SET_F;
	msg.sch.hdr.id = osThreadGetId();
	msg.sch.id = id;
	msg.sch.used = used;
	msg.sch.sec = time;
	status = osMessageQueuePut(Main_MsgQueueHandle, &msg, 0, osWaitForever);
	if (status != osOK)
	{
		FreeRTOS_exceptionCb();
	}
}
/*===========================================================================
FUNCTION lguplus_distributed_time_get

DESCRIPTION
분산시간 계산
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
uint32_t lguplus_distributed_time_get(void)
{
    uint32_t sec = 0;
    char *endptr;
    unsigned long val;
    char imei_suffix[9]; // 뒤 8자리와 널 종단 문자

    // IMEI 문자열의 길이 계산
    uint32_t imei_len = strnlen_s(si.imei);

    // IMEI의 뒤에서 8자리만 복사
    if (imei_len > 8) {
        strncpy(imei_suffix, si.imei + (imei_len - 8), 8);
    } else {
        // IMEI가 8자리 이하라면 전체를 복사
        strncpy(imei_suffix, si.imei, imei_len);
    }
    imei_suffix[8] = '\0'; // 널 종단 문자 추가

    // strtoul을 사용하여 변환
    val = strtoul(imei_suffix, &endptr, 10);
    sec = (uint32_t)(val % 600);

    return sec;
}
/*===========================================================================
FUNCTION MainTask_pin_check_messageput

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void MainTask_pin_check_messageput(char* ptr, pin_check_process_res_def res, uint8_t count)
{
	osStatus_t status;
	main_cmd_type msg = {0,};
	msg.pin.hdr.cmd = MAIN_PIN_CHECK_F;
	msg.pin.hdr.id = osThreadGetId();
	if(ptr != NULL)
	{
		safe_strncpy((char*)msg.pin.data, ptr);
	}
	msg.pin.res = res;
	msg.pin.count = count;
	status = osMessageQueuePut(Main_MsgQueueHandle, &msg, 0, osWaitForever);
	if (status != osOK)
	{
		FreeRTOS_exceptionCb();
	}
}
/*===========================================================================
FUNCTION first_boot_send_get

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool first_boot_send_get(void)
{
	return first_boot_send;
}
/*===========================================================================
FUNCTION first_boot_send_set

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void first_boot_send_set(void)
{
	if(first_boot_send) return;

	first_boot_send = true;
}
/*===========================================================================
FUNCTION MainTask

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void MainTask(void *argument)
{
	main_cmd_type msg = {0,};
	osStatus_t status;
	uint32_t cnt=0;

	maintask_systemcheck();
	maintask_init();
	for(;;)
	{
		status = osMessageQueueGet(Main_MsgQueueHandle, &msg, NULL, osWaitForever);   // wait for message
		if (status == osOK)
		{
			switch(msg.hdr.cmd)
			{
				case MAIN_MSG_TEST_F:
				{
					/* code */
				}
					break;
				case MAIN_TIMER_TIMEOUT_E:
				{
					maintask_timer_process(cnt);
					cnt++;
				}
					break;
				case MAIN_ETC_TIMER_TIMEOUT_E:
				{
					switch(etc_timer_mode)
					{
						case ETC_TIMER_SYSINIT:
						{
							MainTask_common_messageput(MAIN_SYSINIT_CHECK_F);
						}
						break;
						case ETC_TIMER_FWUPDATE:
						{
							MainTask_common_messageput(MAIN_FWUPDATE_F);
						}
						break;
						default:
						break;
					}
				}
				break;
				case MAIN_SLIDE_SW_E:
				{
					slide_sw_evt_process(msg.common.status);
				}
				break;
				case MAIN_EVEVT_KEY_E:
				{
					event_key_evt_process();
				}
				break;
				case MAIN_NETWORK_DETACH_RESULT_F:
				{
					EVT_PRINT("Switch off, Detach Success");
					MainTask_common_data_messageput(MAIN_SLIDE_SW_E, msg.common.status, 0);
				}
				break;
				case MAIN_SYSINIT_CHECK_F:
				{
					MainTask_system_init_check_process();
				}
				break;
				case MAIN_CLI_F:
				{
					bool status = false;

					osDelay(1);// signal wait task switching.
					status = cliMain((char*)msg.cli.data);
					cli_use_id = msg.hdr.id;
					if(msg.cli.sync)
					{
						if(msg.cli.status != NULL)
						{
							*msg.cli.status = status;
						}
						osThreadFlagsSet(msg.hdr.id, MAINTASK_FLAG);  
					}
				}
				break;
				case MAIN_MODE_F:
				{
					maintask_mode_process((main_mode_type)msg.common.data);
				}
				break;
				case MAIN_PIN_CHECK_F:
				{
					/* PIN Enable이 활성화가 되면 네트워크 사용 못함.. */
					#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT)
					pinMain((char*)msg.pin.data, msg.pin.res, msg.pin.count);
					#endif /* (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT) */					
				}
				break;
				case MAIN_ACTIVATION_F:
				{
					activation_process();
				}
				break;
				case MAIN_SCHDULE_EVT_SET_F:
				{
					schdule_evt_process(msg.sch.id, msg.sch.used, msg.sch.sec);
				}
				break;
				case MAIN_SENSREAD_START_SET_F:
				{
					maintask_senread_process_start();
				}
				break;
				case MAIN_SENSREAD_PROCESS_F:
				{
					sensor_read_process(msg.evt, msg.evt.result);
				}
				break;
				case MAIN_NETWORK_CHECK_F:
				{
					maintask_network_check_process();
				}
				break;
				case MAIN_NETWORK_SEND_F:
				{
					maintask_network_send_process();
				}
				break;	
				case MAIN_NETWORK_INFO_SEND_F:
				{
					#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT)
					#elif (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172) 
					si_data_request(SI_LORA_INFO_SEND_F,false,false,0);
					/* 센서 타이머 정지 */
					maintask_senread_process_stop();	
					#endif					
				}
				break;
				case MAIN_NETWORK_SEND_RESULT_F:
				{
					network_send_result_process(msg.evt.evt_cmd, msg.evt.result);
				}
				break;			
				case MAIN_NETWORK_RSSI_F:
				{
					#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT)
					si_data_request(SI_RSSI_F,false,false,0);
					#elif (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172) 
					si_data_request(SI_LORA_RSSI_F,false,false,0);
					#endif
					CLI_PRINT("RSSI READ START\r\n");
				}
				break;
				case MAIN_NETWORK_RSSI_RESULT_F:
				{
					if(msg.evt.result)
					{
						#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT)
						CLI_PRINT("RSSI READ OK, RSSI:%d, BER:%d\r\n",si.rssi, si.ber);
						#elif (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172) 
						CLI_PRINT("RSSI READ OK, RSSI:%d, SNR:%d\r\n",si.lora_rssi, si.lora_snr);
						#endif					
					}
					else
					{
						CLI_PRINT("RSSI READ FAIL\r\n");
					}					
				}
				break;
				case MAIN_NETWORK_NUESTATS_F:
				{
					si_data_request(SI_NUESTATS_F,false,false,0);
				}
				break;						
				case MAIN_NETWORK_NUESTATS_RESULT_F:
				{
					if(msg.common.data)//rsrp
					{
						uint32_t rsrp = msg.common.data;
						/* RSRP=-110dBm 이하 : 약전계, 만약 rsrp 값이 3276(-32768) 일 경우에는 안테나 자체를 안읽은 거기에 읽는 타이밍 또는 안테나가 빠져있는 지 확인해야함.*/
						if(rsrp >= 110)
						{
							/* 약전계 : 보라색 LED 킴  */
							MainTask_led_status_ctrl_messageput(MLSC_NET_OTA_LOW_RSRP_F);
						}
						else
						{
							/* 강전계 : 파란색 LED 킴 */
							MainTask_led_status_ctrl_messageput(MLSC_NET_OTA_HIGH_RSRP_F);
						}
					}
					else
					{

					}
				}	
				break;
				case MAIN_NETWORK_LED_STATUS_CTRL_F:
				{
					MainTask_led_status_ctrl(msg.led.status);
				}
				break;
				case MAIN_NETWORK_SUSPENSION_INIT_F:
				{
					network_suspension_process(msg.net.suspension);
				}
				break;		
				case MAIN_NETWORK_SUSPENSION_CHECK_F:
				{
					si_data_request(SI_USIM_DEACTIVATION_F,false,false,0);
				}
				break;
				case MAIN_NETWORK_TERMINATION_INIT_F:
				{
					/* 유심 해지 상태: 어떠한 동작 없이 항상 슬립에 들어가 있어야함., 해제방법은 단말 전원 껐다 켜야함. 어차피 유심끼울 때 전원 끄고 해야하니 문제 없음 */
					ScheduleEvents_control(SEI_24HOUR_SEND_OF, false);
					ScheduleEvents_control(SEI_25HOUR_SERVER_SEND_ERR, false);
					ScheduleEvents_control(SEI_LGUPLUS_QUALITYREPORT_SEND, false);
					// ScheduleEvents_control(SEI_LGUPLUS_ERRORREPORT_SEND, false);
					EVT_PRINT("USIM termination");
				}
				break;
				case MAIN_LGUPLUS_QUALITYREPORT_SEND_F:
				{
					LGUPLUS_TEST_PRINT("Quality report send start");
					maintask_senread_process_stop(); // 센서 동작 멈춤
					si_data_request(SI_CGMR_F,false,false,0);
					si_data_request(SI_NUESTATS_F,false,false,0);
					si_data_request(SI_LGUPLUS_SOCKET_DATA_SEND_F,false,false,0);
					MainTask_sch_evt_messageput(SEI_LGUPLUS_QUALITYREPORT_SEND, true, LGUPLUS_QUALITYREPORT_SEND_MAX);
				}
				break;
				case MAIN_FWUPDATE_INIT_F:
				{
					EVT_PRINT("FW update start");
					MainTask_fwu_pt_interface_set(cli_use_id);
					MainTask_common_messageput(MAIN_FWUPDATE_F);
				}	
				break;
				case MAIN_FWUPDATE_F:
				{
					maintask_firmware_update(msg.fwu.data, msg.fwu.len);
				}
					break;	
				case MAIN_DFWUPDATE_INIT_F:
				{
					LGUPLUS_TEST_PRINT("NB-IoT update start");
					// uint32_t interval = LGUPLUS_MODULE_FOTA_REQ_MAX + lguplus_distributed_time_get();
					// MainTask_sch_evt_messageput(SEI_LGUPLUS_MODULE_FOTA_REQ, true, interval);
					maintask_senread_process_stop(); // 센서 동작 멈춤					
					si_data_request(SI_LGUPLUS_DFOTA_F,false,false,0);
				}
				break;					
				case MAIN_DFWUPDATE_F:
				{

				}
				break;
				default:
					break;
			}
		}
	}
	/* USER CODE END 5 */
}
