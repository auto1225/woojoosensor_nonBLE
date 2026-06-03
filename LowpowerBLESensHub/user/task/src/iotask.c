/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*

							iotask.c

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

    Created on: 2024. 1. 23.
    Author: songkw
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/
#include "user_common.h"
/*===========================================================================

								M A C R O

===========================================================================*/
#define IOTASK_FLAG 0x00000005U

#define IO_IDLE_TIMER_TIMEOUT_MS 200
#define IO_MESSAGE_Q_BUFF_SIZE_MAX 3

#define ADC_READ_MAX 10
#define ADC_DELETE_DATA_MAX 3
#define REF_ADC_RESOLUTION_1V 1375
#define BATTERY_MIN 2.97f 
#define BATTERY_MAX 3.65f 
#define BATTERY_TABLE_SIZE_MAX 12
#define BATTERY_READ_TIME_MS_MAX ( (24*60*60) * 1000 )
#define IO_TASK_RUN_TIMEOUT_MS 20000
#define IO_LED_TIMER_MS_MAX (10 * 60 * 1000)
#define IO_LED_BLINK_MS_MAX 500// 0.5sec
/*===========================================================================

								T Y P E   D E F

===========================================================================*/
typedef struct
{
	uint16_t delta;
	uint16_t percent;
}battery_table_type;

/*===========================================================================

								Local Variable

===========================================================================*/
static bool io_led_timer_disabled_flag;
static io_led_ctrl_def io_led_timer_ctrl;
static uint32_t io_led_timer_delay_ms;
static uint32_t io_led_timer_timeout_ms;
static io_uart_rx_def Rxrecv_mode; 
static io_uart_tx_def Tx_mode;
char msg_buf[MAX_RECV_DEBUGMSG_LEN];
static bool wakeuptask_run;
#if (USER_DEBUGGER_SUPPORTED == 1)
debug_level debug_level_set = DBG_LV_NORMAL;
#else
debug_level debug_level_set = DBG_LV_CLI;
#endif
ADC_HandleTypeDef hadc1;

bool io_task_run;
bool io_task_tick_refresh;
uint32_t io_task_tickstart;
uint32_t io_task_wait;
uint32_t battery_old_tick=0xFFFFFFFF;
/*===========================================================================

								Variable

===========================================================================*/
uint16_t io_attach_len = 0;
uint16_t io_recv_len = 0;
uint16_t io_str_recv_len = 0;
uint8_t io_dma_uart_buf[MAX_RECV_DEBUGMSG_LEN]; // DMA uart 통신용 버퍼 ;
uint8_t io_attatch_buf[MAX_RECV_DEBUGMSG_LEN];
/*===========================================================================

								callback Func.

===========================================================================*/
/* IoTaskTimerCb function */
void IoTaskTimerCb(void *argument)
{
  /* USER CODE BEGIN IoTaskTimerCb */
	messageput_io_common(IO_TIMER_TIMEOUT_E, false);
  /* USER CODE END IoTaskTimerCb */
}
/*===========================================================================
FUNCTION io_idle_timer_cb

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void io_idle_timer_cb(void *argument)
{
	messageput_io_common(IO_RECV_F, false);
	////NETWORK_MSG_DEBUG("idle_timer_timeout\r\n", MSG_NONE, MSG_NONE, MSG_NONE);
}
/*===========================================================================
FUNCTION io_led_timer_cb

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void io_led_timer_cb(void *argument)
{
  /* USER CODE BEGIN IoTaskTimerCb */
	messageput_io_common(IO_LED_TIMER_TIMEOUT_E, false);
  /* USER CODE END IoTaskTimerCb */
}
/*===========================================================================
FUNCTION io_adc_timer_cb

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void io_adc_timer_cb(void *argument)
{
  /* USER CODE BEGIN IoTaskTimerCb */
	messageput_io_common(IO_ADC_TIMER_TIMEOUT_E, false);
  /* USER CODE END IoTaskTimerCb */
}
/*===========================================================================

								Local Func.

===========================================================================*/

/*===========================================================================
FUNCTION except_dirpath_str

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
char* except_dirpath_str(char* file_path)
{
	uint32_t str_len = strnlen_s(file_path);
	uint32_t idx;

	for (idx = str_len; (idx > 0) && (file_path[idx] != '/'); idx--);

	if (idx != 0)	idx++;

	return ((char*)&file_path[idx]);

}
/*===========================================================================
FUNCTION io_idle_timer_start

DESCRIPTION
	
DEPENDENCIES0

SIDE EFFECTS

===========================================================================*/
void io_timer_start(uint32_t timeout)
{
	osStatus_t status;
	status = osTimerStart(IoTaskTimerHandle, timeout);       // start timer
	if (status != osOK)
	{
		// Timer could not be started
		FreeRTOS_exceptionCb();
	}
}
/*===========================================================================
FUNCTION io_idle_timer_start

DESCRIPTION
	
DEPENDENCIES0

SIDE EFFECTS

===========================================================================*/
void io_idle_timer_start(uint32_t timeout)
{
	osStatus_t status;
	status = osTimerStart(io_idle_timer_Handle, timeout);       // start timer
	if (status != osOK)
	{
		// Timer could not be started
		FreeRTOS_exceptionCb();
	}
}
/*===========================================================================
FUNCTION io_led_timer_start

DESCRIPTION
	
DEPENDENCIES0

SIDE EFFECTS

===========================================================================*/
void io_led_timer_start(io_led_ctrl_def ctrl, uint32_t delay_ms, uint32_t timeout)
{
	if(!timeout)
	{
		/* 무시 */
		return;
	}
	osStatus_t status;
	uint32_t timer_ms = 0;
	if(ctrl <= IO_LED2_CTRL_BLINK) 
	{
		/* 점멸 */
		timer_ms = delay_ms;
	}
	else
	{
		/* 점등 & 점소 */
		timer_ms = timeout;
	}
	status = osTimerStart(io_led_timer_Handle, timer_ms);       // start timer
	if (status != osOK)
	{
		// Timer could not be started
		FreeRTOS_exceptionCb();
	}
	io_led_timer_disabled_flag = false;
	io_led_timer_ctrl = ctrl;
	io_led_timer_delay_ms = delay_ms;
	io_led_timer_timeout_ms = timeout;
}
/*===========================================================================
FUNCTION io_led_timer_stop

DESCRIPTION
	
DEPENDENCIES0

SIDE EFFECTS

===========================================================================*/
void io_led_timer_stop(void)
{
	osStatus_t status;
	uint32_t running_check = 0;
	io_led_timer_disabled_flag = true;
	running_check = osTimerIsRunning(io_led_timer_Handle);
	if(running_check == 1)
	{
		status = osTimerStop(io_led_timer_Handle);       // start timer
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
FUNCTION io_adc_timer_start

DESCRIPTION
	
DEPENDENCIES0

SIDE EFFECTS

===========================================================================*/
void io_adc_timer_start(uint32_t timeout)
{
	osStatus_t status;
	status = osTimerStart(io_adc_timer_Handle, timeout);       // start timer
	if (status != osOK)
	{
		// Timer could not be started
		FreeRTOS_exceptionCb();
	}
}

/*===========================================================================
FUNCTION io_led_ctrl

DESCRIPTION
■ ctrl
- IO_LED_CTRL_OFF : LED 끄는거
- IO_LED_CTRL_ON : LED 킬수 있고, 무제한으로도 킬수있고 시간설정도 가능함.
- IO_LED_CTRL_BLING : 깜빡깜빡 거리는거, 딜레이 설정 가능 
■ delay_ms 
- 0xFFFFFFFF : 무제한
- 1 ~ 0xFFFFFFFE : ms만큼 딜레이
- 0 : 무시 
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void io_led_ctrl(io_led_ctrl_def ctrl, uint32_t delay_ms, uint32_t timeout_ms)
{
	static bool led1_togle, led2_togle;
	static uint32_t led_overflow_sec;
	bool led1 = false, led2 = false;

	/* LED 제어 설정 구간 */
	switch(ctrl)
	{
		/* BLINK */
		case IO_LED12_ALTERNATE_BLINK:
		{
			if(led1_togle)
			{
				led1_togle = false;
				led2_togle = true;
			}
			else
			{
				led1_togle = true;
				led2_togle = false;
			}
		}
		break;		
		case IO_LED12_CTRL_BLINK:
		{
			led1_togle = !led1_togle;
			led2_togle = !led2_togle;
		}
		break;
		case IO_LED1_CTRL_BLINK:
		{
			led1_togle = !led1_togle;
			led2_togle = false;
		}
		break;
		case IO_LED2_CTRL_BLINK:
		{
			led1_togle = false;
			led2_togle = !led2_togle;
		}
		break;				
		/* ON */
		case IO_LED12_CTRL_ON:
		{
			led1 = true;
			led2 = true;
		}
		break;
		case IO_LED1_CTRL_ON:
		{
			led1 = true;
			led2 = false;
		}
		break;
		case IO_LED2_CTRL_ON:
		{
			led1 = false;
			led2 = true;
		}
		break;
		/* OFF */
		case IO_LED12_CTRL_OFF:
		{
			led1 = false;
			led2 = false;
		}
		break;
		default:
		break;
	}
	/* LED 제어 구간 */
	if(ctrl <= IO_LED2_CTRL_BLINK)
	{
		/* 점멸 제어 */
		if(led_overflow_sec > timeout_ms)
		{
			/* LED off 시나리오 */
			led1_togle = false;
			led2_togle = false;
			state_led1(led1_togle);
			state_led2(led2_togle);
			led_overflow_sec = 0;
		}
		else
		{
			/* 최소 딜레이 500ms */
			if(delay_ms < IO_LED_BLINK_TIMER_MS)
			{
				delay_ms = IO_LED_BLINK_TIMER_MS;
			}
			state_led1(led1_togle);
			state_led2(led2_togle);
			io_led_timer_start(ctrl, delay_ms, timeout_ms);
			led_overflow_sec += delay_ms;
		}
	}
	else if(ctrl <= IO_LED2_CTRL_ON)
	{
		/* 상시 ON 제어 */
		io_led_timer_stop();
		led_overflow_sec = 0; // 점멸 기능쓰다가 갑짜기 바뀌게될 경우 초기화
		state_led1(led1);
		state_led2(led2);
		if(timeout_ms != IO_LED_TIMER_FOREVER_MS)
		{
			io_led_timer_start(IO_LED12_CTRL_OFF,0, timeout_ms);
		}
	}
	else// 6 ~
	{
		/* OFF 제어 */
		io_led_timer_stop();
		state_led1(false);
		state_led2(false);
		led1 = false;
		led2 = false;
		led1_togle = false;
		led2_togle = false;
		led_overflow_sec = 0;
	}
	// DBG_PRINT(TT_C_YELLOW, "IO_LED_CTRL:%d(%dms), timeout:%dms",(int)ctrl, (int)delay_ms,(int)timeout_ms);
}
/*===========================================================================

								Shared Func.

===========================================================================*/
/*===========================================================================
FUNCTION MX_ADC1_Init

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void MX_ADC1_Init(void)
{

 /* USER CODE BEGIN ADC1_Init 0 */

 /* USER CODE END ADC1_Init 0 */

 ADC_ChannelConfTypeDef sConfig = {0};

 /* USER CODE BEGIN ADC1_Init 1 */

 /* USER CODE END ADC1_Init 1 */

 /** Common config
 */
 hadc1.Instance = ADC1;
 hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
 hadc1.Init.Resolution = ADC_RESOLUTION_12B;
 hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
 hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;
 hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
 hadc1.Init.LowPowerAutoWait = DISABLE;
 hadc1.Init.ContinuousConvMode = ENABLE;
 hadc1.Init.NbrOfConversion = 1;
 hadc1.Init.DiscontinuousConvMode = DISABLE;
 hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
 hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
 hadc1.Init.DMAContinuousRequests = DISABLE;
 hadc1.Init.Overrun = ADC_OVR_DATA_OVERWRITTEN;
 hadc1.Init.OversamplingMode = ENABLE;
 hadc1.Init.Oversampling.Ratio = ADC_OVERSAMPLING_RATIO_16;
 hadc1.Init.Oversampling.RightBitShift = ADC_RIGHTBITSHIFT_4;
 hadc1.Init.Oversampling.TriggeredMode = ADC_TRIGGEREDMODE_SINGLE_TRIGGER;
 hadc1.Init.Oversampling.OversamplingStopReset = ADC_REGOVERSAMPLING_CONTINUED_MODE;
 if (HAL_ADC_Init(&hadc1) != HAL_OK)
 {
   Error_Handler();
 }

 /** Configure Regular Channel
 */
 sConfig.Channel = ADC_CHANNEL_5;
 sConfig.Rank = ADC_REGULAR_RANK_1;
 sConfig.SamplingTime = ADC_SAMPLETIME_92CYCLES_5;
 sConfig.SingleDiff = ADC_SINGLE_ENDED;
 sConfig.OffsetNumber = ADC_OFFSET_NONE;
 sConfig.Offset = 0;
 if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
 {
   Error_Handler();
 }
 /* USER CODE BEGIN ADC1_Init 2 */

 /* USER CODE END ADC1_Init 2 */

}
/*===========================================================================
FUNCTION state_led1

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void state_led1(bool on)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	__HAL_RCC_GPIOA_CLK_ENABLE();
	if(on)
	{
		GPIO_InitStruct.Pin = LED1_Pin;
		GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		HAL_GPIO_Init(LED1_GPIO_Port, &GPIO_InitStruct);
		HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_RESET);
	}
	else
	{
		HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_SET);
		GPIO_InitStruct.Pin = LED1_Pin;
		GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
		GPIO_InitStruct.Pull = GPIO_PULLUP;
		HAL_GPIO_Init(LED1_GPIO_Port, &GPIO_InitStruct);
	}
}
/*===========================================================================
FUNCTION state_led2

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void state_led2(bool on)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	__HAL_RCC_GPIOB_CLK_ENABLE();

	#if FEATURE_LED2_ENABLE
	/* 활성화 */
	if(on)
	{
		GPIO_InitStruct.Pin = LED2_Pin;
		GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		HAL_GPIO_Init(LED2_GPIO_Port, &GPIO_InitStruct);
		HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, GPIO_PIN_RESET);
	}
	else
	{
		HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, GPIO_PIN_SET);
		GPIO_InitStruct.Pin = LED2_Pin;
		GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
		GPIO_InitStruct.Pull = GPIO_PULLUP;
		HAL_GPIO_Init(LED2_GPIO_Port, &GPIO_InitStruct);
	}
	#else
	/* 비활성화 */
	GPIO_InitStruct.Pin = LED2_Pin;
	GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	HAL_GPIO_Init(LED2_GPIO_Port, &GPIO_InitStruct);
	#endif
}
/*===========================================================================
FUNCTION uart_debugPrintf

DESCRIPTION
1바이트 당 전송속도
9600 : 0.833333ms
115200 : 0.069444ms

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void uart_debugPrintf(char* ptr)
{
	double wait_ms_d = 0.0;
	uint32_t wait_ms = 0;
	double Bps = 0.069444;
	Bps = Bps * 2;
	uint16_t len;
	len = strnlen_s(ptr);
	wait_ms_d = ((len * 1.0) * Bps) + 0.5;
	wait_ms += (uint32_t)wait_ms_d;
	if(wait_ms < 1)
	{
		wait_ms = 1;
	}
	uart_tx(DEF_LPUART1, DEF_CP_TTL,(uint8_t *)ptr, len);
	user_HAL_Delay(wait_ms);
}
/*===========================================================================
FUNCTION uart_hexPrintf

DESCRIPTION
1바이트 당 전송속도
9600 : 0.833333ms
115200 : 0.069444ms

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void uart_hexPrintf(uint8_t* ptr, uint16_t len)
{
	double wait_ms_d = 0.0;
	uint32_t wait_ms = 0;
	double Bps = 0.069444;
	Bps = Bps * 2;
	wait_ms_d = ((len * 1.0) * Bps) + 0.5;
	wait_ms += (uint32_t)wait_ms_d;
	if(wait_ms < 1)
	{
		wait_ms = 1;
	}
	uart_tx(DEF_LPUART1, DEF_CP_TTL,(uint8_t *)ptr, len);
	user_HAL_Delay(wait_ms);
}
/*===========================================================================
FUNCTION messageput_network_common

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void messageput_io_common(io_name_type name, bool isr_used)
{
	io_cmd_type msg = {0,};
	msg.hdr.cmd = name;
	msg.hdr.id = osThreadGetId();
	/* Send message */
	if(isr_used)
	{
		osMessageQueuePut(Io_MsgQueueHandle, &msg, 0, 0);
	}
	else
	{
		osMessageQueuePut(Io_MsgQueueHandle, &msg, 0, osWaitForever);
	}
}
/*===========================================================================
FUNCTION IoTask_common_messageput

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void IoTask_uartprint_messageput(char* ptr)
{
	io_cmd_type msg = {0,};
	
	msg.dbg.hdr.cmd = IO_UARTPRINT_F;
	msg.dbg.hdr.id = osThreadGetId();
	safe_strncpy(msg.dbg.msg,ptr);
	osMessageQueuePut(Io_MsgQueueHandle, &msg, 0, osWaitForever);
	osDelay(1);// task 스위칭용
}
/*===========================================================================
FUNCTION IoTask_uart_hex_messageput

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void IoTask_uart_hex_messageput(uint8_t* ptr, uint16_t len)
{
	io_cmd_type msg = {0,};
	
	msg.dbg.hdr.cmd = IO_UARTHEX_F;
	msg.dbg.hdr.id = osThreadGetId();
	memcpy((uint8_t*)&msg.dbg.msg, ptr, len);
	msg.dbg.len = len;
	osMessageQueuePut(Io_MsgQueueHandle, &msg, 0, osWaitForever);
	osDelay(1);// task 스위칭용
}
/*===========================================================================
FUNCTION IoTask_uart_rx_mode_set

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void IoTask_uart_rx_mode_set(io_uart_rx_def mode)
{
	Rxrecv_mode = mode;
}
/*===========================================================================
FUNCTION IoTask_uart_tx_mode_set

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void IoTask_uart_tx_mode_set(io_uart_tx_def mode)
{
	Tx_mode = mode;
}
/*===========================================================================
FUNCTION messageput_io_led_ctrl

DESCRIPTION
ctrl: LED 상태 설정
- LED1 = 파랑
- LED2 = 빨강
- LED12 = 보라
delay_ms : 주기 설정- 현재는 점멸할때만 사용
timeout_ms: 언제까지 사용할지 설정
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void messageput_io_led_ctrl(io_led_ctrl_def ctrl, uint32_t delay_ms, uint32_t timeout_ms)
{
	io_cmd_type msg = {0,};
	msg.led.hdr.cmd = IO_LED_CTLR_F;
	msg.led.hdr.id = osThreadGetId();
	msg.led.ctrl = ctrl;
	msg.led.delay_ms = delay_ms;
	msg.led.timeout_ms = timeout_ms;
	/* Send message */
	osMessageQueuePut(Io_MsgQueueHandle, &msg, 0, osWaitForever);
}
/*===========================================================================
FUNCTION IoTask

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void IoTask(void *argument)
{
	osStatus_t status;
	osPriority_t priority = osPriorityNone;
	osThreadId_t id = NULL;
	io_cmd_type msg = {0,};
	cliInit();
	messageput_io_common(IO_BATTERY_READ_F, false);
	for(;;)
	{
		status = osMessageQueueGet(Io_MsgQueueHandle, &msg, NULL, osWaitForever);   // wait for message
		if (status == osOK)
		{
			/* 우선순위 올리기 */
			switch(msg.hdr.cmd)
			{
				case IO_PRIORITY_TEST_E:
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
				case IO_TIMER_TIMEOUT_E:
				{
					/* code */
					wakeuptask_run = false;
					WakeupTask_common_messageput(WAKEUP_DISABLE_E);
					osDelay(1);// wakeup task에서 cnt값 바뀌도록 잠시 대기시킴
					/* sleep 확인용 */
					if(wakeupTask_enable_status() == false)
					{
						UART_PRINT("\r\ngo to sleep\r\n");
						osDelay(10);
					}
				}
					break;
				case IO_LED_TIMER_TIMEOUT_E:
				{
					/* 등록 된 led 타이머 수행 */
					if(io_led_timer_disabled_flag == false)
					{
						messageput_io_led_ctrl(io_led_timer_ctrl, io_led_timer_delay_ms, io_led_timer_timeout_ms);
					}
				}
				break;
				case IO_ADC_TIMER_TIMEOUT_E:
				{

				}
				break;			
				case IO_UART_PIN_MODE_E:
				{
					static bool once_pin_mode_set;
					if(once_pin_mode_set == false)
					{
						once_pin_mode_set = true;
						debug_level_set = DBG_LV_DISABLE;
					}
				}
				break;
				case IO_LED_CTLR_F:
				{
					io_led_ctrl(msg.led.ctrl, msg.led.delay_ms, msg.led.timeout_ms);		
				}
				break;	
				case IO_BATTERY_READ_F:
				{
					/* 배터리 읽기 시도 */
					user_battery_read();
					ScheduleEvents_refresh(SEI_24HOUR_BATTERY_READ_OF);
				}
				case IO_UARTPRINT_F:
				{
					/* code */
					if(Tx_mode == IO_UART_TX_ASCII)
					{
						uart_debugPrintf(msg.dbg.msg);
					}
				}
					break;
				case IO_UARTHEX_F:
				{
					if(Tx_mode == IO_UART_TX_HEX)
					{
						uart_hexPrintf((uint8_t*)&msg.dbg.msg, msg.dbg.len);
					}
				}
				break;
				case IO_IDLE_RECV_F:
				{
					/*timer start*/
					io_idle_timer_start(IO_IDLE_TIMER_TIMEOUT_MS);
				}
				break;					
				case IO_RECV_F:
				{
					io_recv_len = 0;
					if(uart_data_process(DEF_LPUART1, io_dma_uart_buf, &io_recv_len))
					{
						/* 정상 */
						if(Rxrecv_mode == IO_UART_RX_HEX)
						{
							MainTask_fw_update_messageput(io_dma_uart_buf, io_recv_len);
							memset(io_attatch_buf,0,sizeof(io_attatch_buf));
							io_attach_len = 0;
						}
						else
						{
							io_str_recv_len = strnlen_s((char*)io_dma_uart_buf);
							if(io_str_recv_len == io_recv_len)
							{
								uart_debugPrintf((char*)io_dma_uart_buf);
								if(wakeuptask_run == false)
								{
									wakeuptask_run = true;
									WakeupTask_common_messageput(WAKEUP_ENABLE_E);
								}
								io_timer_start(IO_TASK_RUN_TIMEOUT_MS);
							}
							else
							{
								/* NULL 체크 및 예외처리  */
								io_recv_len = 0;
							}
							/* overflow */
							if(io_attach_len >= sizeof(io_attatch_buf))
							{
								memset(io_attatch_buf,0,sizeof(io_attatch_buf));
								io_attach_len = 0;
							}            

							/* backspace 확인*/
							if(strstr((char*)io_dma_uart_buf,"\b"))
							{
								for(uint8_t idx=0; idx < io_recv_len; idx++)
								{
									if(io_dma_uart_buf[idx] =='\b')
									{
										/* 삭제 */
										if(io_attach_len != 0)
										{
											io_attatch_buf[--io_attach_len] = 0;
										}
										else
										{
										//debugPrintf(__FILE__,__LINE__,"not exist data");
										}
									}
									else
									{
									/* 넣기 */
										io_attatch_buf[io_attach_len++] = io_dma_uart_buf[idx];
									}
								}
							}
							else
							{
								/* 전체 복사 */
//								memcpy(io_attatch_buf + io_attach_len,io_dma_uart_buf, io_recv_len);
								strncpy((char*)(io_attatch_buf +io_attach_len), (char*)io_dma_uart_buf, (int)io_recv_len);
								io_attach_len+= io_recv_len;
							}

							/* 엔터값이 들어왔는지 확인하여 이벤트 처리 */
							if(strchr((char*)io_attatch_buf,'\r'))
							{
								/* 이벤트 처리 구간 */
								if(debug_level_set <= DBG_LV_CLI)
								{
									MainTask_cli_messageput((char*)io_attatch_buf, false, NULL);
								}
								else
								if(debug_level_set == DBG_LV_DISABLE)
								{
									/* PIN MODE */
									MainTask_pin_check_messageput((char*)io_attatch_buf, PIN_CP_RES_INPUT, 0);
								}
								else
								if(debug_level_set == DBG_LV_ATCMD)
								{
									/* PIN MODE */
									if(strstr((char*)io_attatch_buf,"exit"))
									{
										debug_level_set = DBG_LV_CLI;
										UART_PRINT("\r\nSuccess, go to CLI mode\r\n");
									}
									else if(io_attach_len == 1)
									{
										UART_PRINT("\r\ncommand: ");
									}
									else
									{
										NetworkTask_atcmd_bypass_messageput((char*)io_attatch_buf);
									}
								}
								else
								{
									
								}
								/* 초기화 */
								memset(io_attatch_buf,0,sizeof(io_attatch_buf));
								io_attach_len = 0;
								io_recv_len = 0;
							}
						}
					}
				}
				break;					
				default:
					break;
			}

			/* 우선순위 설정 원복*/
			switch(msg.hdr.cmd)
			{
				case IO_PRIORITY_TEST_E:
				{
					status = osThreadSetPriority(id, priority);  // Set thread priority
					UNUSED(id);
					UNUSED(priority);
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
