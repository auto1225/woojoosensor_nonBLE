/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*

							bletask.c

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

    Created on: 2024. 2. 3.
    Author: songkw
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/
#include "user_common.h"
/*===========================================================================

								M A C R O

===========================================================================*/
#define BLE_DEBUGG_ON 0
#define BLETASK_FLAG 0x00000003U
#define BLE_BUFFER_SIZE 512

#define BLE_MAINTIMER_SHORT_TIMEOUT_MS (5  * 1000)//(3660 * 1000)//(60 * 1000)
#define BLE_MAINTIMER_TIMEOUT_MS (1 * 60 * 1000)//(3660 * 1000)//(60 * 1000)
#define BLE_SCAN_WINDOW_MS (1500)  // [BLE-VEHICLE-ID] 점유시 차량 비콘 1회 스캔 윈도우(1.5초, 빠른 식별)
/*===========================================================================

								T Y P E   D E F

===========================================================================*/

/*===========================================================================

								Local Variable

===========================================================================*/
static bool ble_conn_status;
static bool fw_update_mode;
static bool ble_adv_status;
static bool s_scan_window;   // [BLE-VEHICLE-ID] true=차량 비콘 캡처 스캔 진행중(타이머 타임아웃 의미 분기)
/*===========================================================================

								Variable

===========================================================================*/
/*===========================================================================

								callback Func.

===========================================================================*/
/*===========================================================================
FUNCTION BLETaskTimerCb

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void BLETaskTimerCb(void *argument)
{
  /* USER CODE BEGIN BLETaskTimerCb */
	BLETask_common_messageput(BLE_TIMER_TIMEOUT_E, false);
  /* USER CODE END BLETaskTimerCb */
}
/*===========================================================================

								Local Func.

===========================================================================*/
/*===========================================================================
FUNCTION bletask_Timer_start

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void bletask_Timer_start(uint32_t ms)
{
	osStatus_t status;
	status = osTimerStart(BLETaskTimerHandle, ms);       // start timer
	if (status != osOK)
	{
		// Timer could not be started
		FreeRTOS_exceptionCb();
	}
}
/*===========================================================================
FUNCTION bletask_Timer_stop

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void bletask_Timer_stop(void)
{
	osStatus_t status;
	status = osTimerStop(BLETaskTimerHandle);       // start timer
	if((status != osOK) && (status != osErrorResource))
	{
		// Timer could not be started
		FreeRTOS_exceptionCb();
	}
}
/*===========================================================================

								Shared Func.

===========================================================================*/
/*===========================================================================
FUNCTION BLETask_common_messageput

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void BLETask_connect_status_set(bool connection)
{
	/* ble disconnected staus read wait */
	APP_BLE_ConnStatus_t BLE_status;
	uint32_t timeout_ms = 5000;
	uint32_t timeout_cnt_ms = 0;
	uint32_t delay = 1;
	while(timeout_cnt_ms < timeout_ms)
	{
		BLE_status = APP_BLE_Get_Server_Connection_Status();
		if(connection == true)
		{
			if(BLE_status == APP_BLE_CONNECTED_SERVER)
			{
				ble_conn_status = connection;
				break;
			}
			else
			{
				osDelay(delay);
			}
		}
		else
		{
			if(BLE_status != APP_BLE_CONNECTED_SERVER)
			{
				ble_conn_status = connection;
				break;
			}
			else
			{
				osDelay(delay);
			}
		}
		timeout_cnt_ms += delay;
	}
}
/*===========================================================================
FUNCTION BLETask_connect_status_get

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool BLETask_connect_status_get(void)
{
	return ble_conn_status;
}
/*===========================================================================
FUNCTION BLETask_common_messageput

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool BLETask_adv_status_get(void)
{
	return ble_adv_status;
}
/*===========================================================================
FUNCTION BLETask_fwupdate_mode_set

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void BLETask_fwupdate_mode_set(bool mode)
{
	fw_update_mode = mode;
}
/*===========================================================================
FUNCTION BLETask_fwupdate_mode_get

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool BLETask_fwupdate_mode_get(void)
{
	return fw_update_mode;
}
/*===========================================================================
FUNCTION BLETask_common_messageput

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void BLETask_common_messageput(ble_name_type cmd, bool sync)
{
	osStatus_t status;
	ble_cmd_type msg = {0,};
	msg.common.hdr.cmd = cmd;
	msg.common.hdr.id = osThreadGetId();
	status = osMessageQueuePut(BLE_MsgQueueHandle, &msg, 0, osWaitForever);
	if (status != osOK)
	{
		/* error */
		FreeRTOS_exceptionCb();
	}

	if(sync)
	{
		osThreadFlagsWait(BLETASK_FLAG, osFlagsWaitAny, osWaitForever);
	}
}
/*===========================================================================
FUNCTION BLETask_isr_common_messageput

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void BLETask_isr_common_messageput(ble_name_type cmd)
{
	osStatus_t status;
	ble_cmd_type msg = {0,};
	msg.common.hdr.cmd = cmd;
	msg.common.hdr.id = osThreadGetId();
	status = osMessageQueuePut(BLE_MsgQueueHandle, &msg, 0, 0);
	if (status != osOK)
	{
		/* error */
		FreeRTOS_exceptionCb();
	}
}
/*===========================================================================
FUNCTION BLETask_conn_messageput

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void BLETask_conn_messageput(bool conn)
{
	osStatus_t status;
	ble_cmd_type msg = {0,};
	msg.conn.hdr.cmd = BLE_CONNECTION_E;
	msg.conn.hdr.id = osThreadGetId();
	msg.conn.status = conn;
	status = osMessageQueuePut(BLE_MsgQueueHandle, &msg, 0, osWaitForever);
	if (status != osOK)
	{
		/* error */
		FreeRTOS_exceptionCb();
	}
}
/*===========================================================================
FUNCTION BLETask_recv_messageput

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void BLETask_recv_messageput(uint8_t* ptr, uint8_t len)
{
	osStatus_t status;
	ble_cmd_type msg = {0,};
	msg.data.hdr.cmd = BLE_DATA_RECV_F;
	msg.data.hdr.id = osThreadGetId();
	memcpy(msg.data.buffer, ptr, len);
	msg.data.len = len;
	status = osMessageQueuePut(BLE_MsgQueueHandle, &msg, 0, osWaitForever);
	if (status != osOK)
	{
		/* error */
		FreeRTOS_exceptionCb();
	}
}
/*===========================================================================
FUNCTION BLETask_send_messageput

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void BLETask_send_messageput(uint8_t* ptr, uint8_t len)
{
	osStatus_t status;
	ble_cmd_type msg = {0,};
	msg.data.hdr.cmd = BLE_DATA_SEND_F;
	msg.data.hdr.id = osThreadGetId();
	memcpy(msg.data.buffer, ptr, len);
	msg.data.len = len;
	status = osMessageQueuePut(BLE_MsgQueueHandle, &msg, 0, osWaitForever);
	if (status != osOK)
	{
		/* error */
		FreeRTOS_exceptionCb();
	}
}
/*===========================================================================
FUNCTION BLETask

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void BLETask(void *argument)
{
	ble_cmd_type msg={0,};
	osStatus_t status;
  /* Infinite loop */
	BLETask_common_messageput(BLE_ADV_DISABLED_F, false);
	BLETask_common_messageput(BLE_FAST_ADV_ENABLED_F, false);
	for(;;)
	{
		status = osMessageQueueGet(BLE_MsgQueueHandle, &msg, NULL, osWaitForever);   // wait for message
		if (status == osOK)
		{
			// DBG_PRINT(TT_C_BLACK, "get msg => cmd:%d, id:%p",msg.hdr.cmd, msg.hdr.id);
			switch(msg.hdr.cmd)
			{
				case BLE_PRIORITY_TEST_E:
				break;
				case BLE_TIMER_TIMEOUT_E:
				{
					// DBG_PRINT(TT_C_BLACK, "BLE_TIMER_TIMEOUT_E");
					if(s_scan_window)
					{
						/* [BLE-VEHICLE-ID] 캡처 윈도우 종료 → 스캔 OFF + 결과확정 + (있으면)LoRa 보고 트리거 */
						s_scan_window = false;
						user_ble_capture_end();
						WakeupTask_common_messageput(WAKEUP_DISABLE_E);  /* 스캔 끝 → 슬립 허용 */
							/* [BLE-VEHICLE-ID] 점유+비콘 단일 송신: maintask onset에서 보류한 occupancy를
							 * 비콘결과와 묶어 1프레임 송신(비콘 유무 무관 반드시 송신=점유 유실방지). */
							MainTask_common_messageput(MAIN_NETWORK_SEND_F);
					}
					else
					{
						/* disconnection 시작*/
						BLETask_common_messageput(BLE_FORCE_DISCONNECTION_F, false);
					}
				}
					break;
				case BLE_SCAN_ONCE_F:
				{
					/* [BLE-VEHICLE-ID] 점유 발생시 차량 비콘 1회 스캔. 연결중/스캔중만 제외(광고중이면 광고 끄고 스캔) */
					if(BLETask_connect_status_get() || s_scan_window)
					{
						DBG_PRINT(TT_C_YELLOW, "BLE_SCAN_ONCE skip (conn=%d scanning=%d)", BLETask_connect_status_get(), s_scan_window);
						/* 스캔 불가(연결중/이미스캔중) → maintask가 보류했으므로 여기서 occupancy 즉시 송신(비콘없이) */
						MainTask_common_messageput(MAIN_NETWORK_SEND_F);
					}
					else
					{
						if(ble_adv_status) { user_adv_cancel(); ble_adv_status = false; bletask_Timer_stop(); }
						WakeupTask_common_messageput(WAKEUP_ENABLE_E);   /* 스캔윈도우 동안 STOP 슬립 방지(LPM=1 양산 대비) */
						s_scan_window = true;
						user_ble_capture_begin();
						bletask_Timer_start(BLE_SCAN_WINDOW_MS);
					}
				}
					break;
				case BLE_CONNECTION_E:
				{
					BLETask_connect_status_set(msg.conn.status);
					if(msg.conn.status)
					{
						// WakeupTask_common_messageput(WAKEUP_ENABLE_E);
						bletask_Timer_start(BLE_MAINTIMER_TIMEOUT_MS);
						MainTask_led_status_ctrl_messageput(MLSC_BLE_CONN_F);
						// DBG_PRINT(TT_C_GREEN,"BLE_CONNECTION OK");
					}
					else
					{
						BLETask_common_messageput(BLE_FORCE_DISCONNECTION_F,false);
						// DBG_PRINT(TT_C_RED,"BLE_DISCONNECT");
					}
				}
				break;
				case BLE_FAST_ADV_ENABLED_F:
				{
					if(BLETask_connect_status_get())
					{
						// DBG_PRINT(TT_C_BLACK, "BLE_FAST_ADV_ENABLED_F, Already Connected");
					}
					else
					{
						ble_adv_status = true;
						user_adv_Request(APP_BLE_FAST_ADV);
						osThreadFlagsSet(msg.hdr.id, BLETASK_FLAG);
	
						bletask_Timer_start(BLE_MAINTIMER_SHORT_TIMEOUT_MS);
						MainTask_led_status_ctrl_messageput(MLSC_BLE_ADV_F);
						// DBG_PRINT(TT_C_BLACK, "BLE_FAST_ADV_ENABLED_F");
						// WakeupTask_common_messageput(WAKEUP_ENABLE_E);
					}

				}
					break;
				case BLE_LP_ADV_ENABLED_F:
				{
					if(BLETask_connect_status_get())
					{
						// DBG_PRINT(TT_C_BLACK, "BLE_LP_ADV_ENABLED_F, Already Connected");
					}
					else
					{
						ble_adv_status = true;
						user_adv_Request(APP_BLE_LP_ADV);
						osThreadFlagsSet(msg.hdr.id, BLETASK_FLAG);
						bletask_Timer_start(BLE_MAINTIMER_TIMEOUT_MS);
						// DBG_PRINT(TT_C_BLACK, "BLE_LP_ADV_ENABLED_F");
						// WakeupTask_common_messageput(WAKEUP_ENABLE_E);
					}
				}
					break;
				case BLE_ADV_DISABLED_F:
				{
					bool status = false;
					ble_adv_status = false;
					status = user_adv_cancel();
					bletask_Timer_stop();
					osThreadFlagsSet(msg.hdr.id, BLETASK_FLAG);
					system_init_check_set(SYSINIT_BLE, status);
					MainTask_led_status_ctrl_messageput(MLSC_LED_OFF);
					// WakeupTask_common_messageput(WAKEUP_DISABLE_E);
					// DBG_PRINT(TT_C_BLACK,"BLE_ADV_DISABLED_F,%s", status ? "Success" : "Fail");
				}
					break;
				case BLE_RF_TEST_F:
				{
					osThreadFlagsSet(msg.hdr.id, BLETASK_FLAG);
					// DBG_PRINT(TT_C_BLACK,"BLE_RF_TEST_START");
				}
				break;
				case BLE_FORCE_DISCONNECTION_F:
				{
					bool status;
					bool ble_timeout_adv_disabled = false;

					if(BLETask_connect_status_get())
					{
						status = use_ble_disconnection_start();
						if(status)
						{
							// DBG_PRINT(TT_C_BLACK,"BLE_FORCE_DISCONNECTION_F, OK");
							/* adv 비활성화 시작 */
							ble_timeout_adv_disabled = true;
						}
						else
						{
							// DBG_PRINT(TT_C_BLACK,"BLE_FORCE_DISCONNECTION_F, FAIL");
						}

					}
					else
					{
						// DBG_PRINT(TT_C_BLACK,"BLE_FORCE_DISCONNECTION_F, Already DISCONNECTED");
						/* adv 비활성화 시작 */
						ble_timeout_adv_disabled = true;
					}

					if(ble_timeout_adv_disabled)
					{
						BLETask_connect_status_set(false);
						ble_timeout_adv_disabled = false;
						BLETask_common_messageput(BLE_ADV_DISABLED_F, false);
					}
				}
				break;
				case BLE_DATA_RECV_F:
				{
					#if (BLE_DEBUGG_ON == 1)
					if(BLETask_fwupdate_mode_get())
					{
						char debug[384]={0,};
						bin2ascii(msg.data.buffer, debug, msg.data.len);
						UART_PRINT("BLE Rx->%s\r\n", debug);
						// CLI1_PRINT("BLE Rx->%s\r\n", debug);
					}
					else
					{
						UART_PRINT("BLE Rx->%s\r\n", msg.data.buffer);
					}
					#endif

					bletask_Timer_start(BLE_MAINTIMER_TIMEOUT_MS);
					if(BLETask_fwupdate_mode_get())
					{
						/* 펌웨어 업데이트 */
						MainTask_fw_update_messageput(msg.data.buffer, msg.data.len);
					}
					else
					{
						/* CLI */
						MainTask_cli_messageput((char*)msg.data.buffer, false, NULL);
					}
					// DBG_PRINT(TT_C_BLACK,"BLE_DATA_RECV_F");
				}
				break;
				case BLE_DATA_SEND_F:
				{
					bool status;
					if(BLETask_connect_status_get())
					{
						#if (BLE_DEBUGG_ON == 1)
						char debug[384];
						// 디버그용
						if(BLETask_fwupdate_mode_get())
						{
							bin2ascii(msg.data.buffer, debug, msg.data.len);
							UART_PRINT("BLE Tx->%s\r\n", debug);
							// CLI1_PRINT("BLE Tx->%s\r\n", debug);
						}
						else
						{
							UART_PRINT("BLE Tx->%s\r\n", msg.data.buffer);
						}

						#endif
						// osDelay(30);// 수신하고 바로 보내면 먼가 오류 일으키는 듯? // 1ms:실패,5ms: 실패, 10ms:실패, 20ms:
						status = user_p2ps_ble_data_send(msg.data.buffer, msg.data.len);
						if(status)
						{
							// DBG_PRINT(TT_C_BLACK,"BLE_DATA_SEND_F, OK");
							bletask_Timer_start(BLE_MAINTIMER_TIMEOUT_MS);
						}
						else
						{
							// DBG_PRINT(TT_C_BLACK,"BLE_DATA_SEND_F, FAIL");
							// CLI_PRINT("BLE_DATA_SEND_F, FAIL\r\n");
						}
					}
				}
				break;								
				default:
					break;
			}
		}
	}
  /* USER CODE END WakeupTask */
}
