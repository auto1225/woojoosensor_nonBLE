/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*

							sitask.c

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

    Created on: 2024. 2. 20.
    Author: songkw
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/
#include "user_common.h"
/*===========================================================================

								M A C R O

===========================================================================*/
#define SITASK_FLAG 0x00000030U

#define RESEND_CNT_MAX 1
/*===========================================================================

								T Y P E   D E F

===========================================================================*/
/*===========================================================================

								Local Variable

===========================================================================*/
uint32_t si_rsp_timeout_max;
static char *modem_argv[MODEM_ARGC_SIZE_MAX];
/*===========================================================================

								Variable

===========================================================================*/
#define SI_REQUEST_Q_BUFF_SIZE_MAX 5
#define SI_TIMEOUT_DATA_Q_BUFF_SIZE_MAX 6
lguplus_qualityreport_type lguplus_qr;

si_state_var_type si;
si_info_var_type si_info;
static q_type      si_request_q;       
static q_type      si_request_free_q;  
si_request_info_type si_request_q_buff[ SI_REQUEST_Q_BUFF_SIZE_MAX ];

static q_type      si_timeout_data_q;       
static q_type      si_timeout_data_free_q;  
si_timeout_data_type si_timeout_data_q_buff[ SI_TIMEOUT_DATA_Q_BUFF_SIZE_MAX ];

/*===========================================================================

								callback Func.

===========================================================================*/
/*===========================================================================
FUNCTION SiTaskTimerCb

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void SiTaskTimerCb(void *argument)
{
  /* USER CODE BEGIN SiTaskTimerCb */
	SiTask_common_messageput(SI_TIMER_TIMEOUT_E);
  /* USER CODE END SiTaskTimerCb */
}
/*===========================================================================

								Local Func.

===========================================================================*/
/*===========================================================================
FUNCTION si_q_init

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
static void si_q_init(void)
{
	uint32_t i;
	
	/* event q init */
	q_init(&si_request_q);
	q_init(&si_request_free_q);

	for( i=0; i<SI_REQUEST_Q_BUFF_SIZE_MAX; i++ )
	{
		si_request_q_buff[i].hdr.done_q_ptr = &si_request_free_q;
		q_put( &si_request_free_q, q_link( &si_request_q_buff[i], &si_request_q_buff[i].hdr.link ));
	}

	/* event q init */
	q_init(&si_timeout_data_q);
	q_init(&si_timeout_data_free_q);

	for( i=0; i<SI_TIMEOUT_DATA_Q_BUFF_SIZE_MAX; i++ )
	{
		si_timeout_data_q_buff[i].hdr.done_q_ptr = &si_timeout_data_free_q;
		q_put( &si_timeout_data_free_q, q_link( &si_timeout_data_q_buff[i], &si_timeout_data_q_buff[i].hdr.link ));
	}
}
/*===========================================================================
FUNCTION si_request_q_put

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
static void si_request_q_put(si_request_info_type data)
{
	si_request_info_type* ret_ptr = NULL;
	if((ret_ptr = (si_request_info_type*)q_get(&si_request_free_q)) != NULL)
	{
		ret_ptr->alarm_req_check = data.alarm_req_check;
		ret_ptr->ui_req_check = data.ui_req_check;
		ret_ptr->req_cmd = data.req_cmd;
		ret_ptr->id_index = data.id_index;
		q_put(&si_request_q, (q_link_type*)ret_ptr);
	}
}
/*===========================================================================
FUNCTION si_request_q_get

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
static bool si_request_q_get(si_request_info_type* inout)
{
	si_request_info_type* ret_ptr = NULL;
	if((ret_ptr = (si_request_info_type*)q_get(&si_request_q)) != NULL)
	{
		inout->alarm_req_check = ret_ptr->alarm_req_check;
		inout->ui_req_check = ret_ptr->ui_req_check;
		inout->req_cmd = ret_ptr->req_cmd;
		inout->id_index = ret_ptr->id_index;

		ret_ptr->alarm_req_check = false;
		ret_ptr->ui_req_check = false;
		ret_ptr->req_cmd = SI_NONE_F;
		q_put(&si_request_free_q, (q_link_type*)ret_ptr);
	}

	if(inout->req_cmd != SI_NONE_F)
	{
		return true;
	}
	else
	{
		return false;
	}
}
/*===========================================================================
FUNCTION si_timeout_data_q_test

DESCRIPTION
큐에서 데이터 삭제
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void si_timeout_data_q_test(void)
{
	si_timeout_data_type timeout;
	uint32_t i;
	UNUSED(i);
	timeout.data.unixtime = 1 ;
	timeout.data.a121.detection = 2;
	timeout.data.battery_life = 7 ;
    si_timeout_data_q_put(timeout);
	timeout.data.unixtime = 2 ;
	timeout.data.a121.detection = 3;
	timeout.data.battery_life = 8 ;	
	si_timeout_data_q_put(timeout);
	timeout.data.unixtime = 3 ;
	timeout.data.a121.detection = 4;
	timeout.data.battery_life = 9 ;	
	si_timeout_data_q_put(timeout);

	memset(&timeout, 0, sizeof(si_timeout_data_type));
	si_timeout_data_q_peek(&timeout);
	si_timeout_data_q_remove();
	memset(&timeout, 0, sizeof(si_timeout_data_type));
	si_timeout_data_q_peek(&timeout);
	si_timeout_data_q_remove();
	memset(&timeout, 0, sizeof(si_timeout_data_type));
	si_timeout_data_q_peek(&timeout);
	memset(&timeout, 0, sizeof(si_timeout_data_type));
	si_timeout_data_q_remove();
	memset(&timeout, 0, sizeof(si_timeout_data_type));
	si_timeout_data_q_peek(&timeout);
	si_timeout_data_q_remove();

}
/*===========================================================================
FUNCTION network_resendcmd_cb

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void si_rsp_timeout_cb(void *argument)
{
	SiTask_common_messageput(SI_CMD_RSP_TIMEOUT_E);

}
/*===========================================================================
FUNCTION si_recv_wait_timeout_cb

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void si_recv_wait_timeout_cb(void *argument)
{
	SiTask_common_messageput(SI_RECV_WAIT_E);
}
/*===========================================================================
FUNCTION process_recv_socket_data

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void set_si_rsp_timeout(user_deivce_mode_type mode)
{
	switch(mode)
	{
		case UDM_PARKING_LORAWAN:
		{
			si_rsp_timeout_max = SI_RSP_TIMEOUT_1MIN;
		}
		break;
		case UDM_PARKING_NBIOT:
		{
			si_rsp_timeout_max = SI_RSP_TIMEOUT_1MIN;
		}
		break;
		case UDM_PARKING_LORAWAN_RF_TEST:
		{
			si_rsp_timeout_max = SI_RSP_TIMEOUT_1MIN;	
		}
		break;
		case UDM_PARKING_NBIOT_RF_TEST:
		{
			si_rsp_timeout_max = SI_RSP_TIMEOUT_1MIN;	
		}
		break;
		case UDM_BLE_RF_TEST:
		{
			si_rsp_timeout_max = SI_RSP_TIMEOUT_1MIN;	
		}
		break;				
		default:
		{
			si_rsp_timeout_max = SI_RSP_TIMEOUT_1MIN;
		}
		break;
	}
}
/*===========================================================================

								Shared Func.

===========================================================================*/
/*===========================================================================
FUNCTION si_timeout_data_q_put

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool si_timeout_data_q_put(si_timeout_data_type in)
{
	si_timeout_data_type* ret_ptr = NULL;
	if((ret_ptr = (si_timeout_data_type*)q_get(&si_timeout_data_free_q)) != NULL)
	{
		ret_ptr->timeout_set_sec = in.timeout_set_sec;
		ret_ptr->data.unixtime = in.data.unixtime ;
		ret_ptr->data.a121.detection = in.data.a121.detection;
		ret_ptr->data.battery_life = in.data.battery_life ;
		q_put(&si_timeout_data_q, (q_link_type*)ret_ptr);

		return true;
	}

	return false;
}
/*===========================================================================
FUNCTION si_timeout_data_q_peek

DESCRIPTION
큐에서 꺼내기만하고 지우진 않기 
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool si_timeout_data_q_peek(si_timeout_data_type* ptr)
{
	si_timeout_data_type* ret_tpr = NULL;
	ret_tpr = (si_timeout_data_type*)q_check(&si_timeout_data_q);
	if(ret_tpr != NULL)
	{
		if(ptr != NULL)
		{
			memcpy(ptr, ret_tpr, sizeof(si_timeout_data_type));
		}
		return true;
	}

	return false;
}
/*===========================================================================
FUNCTION si_timeout_data_q_remove

DESCRIPTION
큐에서 데이터 삭제
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool si_timeout_data_q_remove(void)
{
	si_timeout_data_type* ret_ptr = NULL;
	if((ret_ptr = (si_timeout_data_type*)q_get(&si_timeout_data_q)) != NULL)
	{
		memset(ret_ptr,0,sizeof(si_timeout_data_type));
		q_put(&si_timeout_data_free_q, (q_link_type*)ret_ptr);
		return true;
	}
	else
	{
		return false;
	}
}
/*===========================================================================
FUNCTION si_timeout_data_send_status_set

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void si_timeout_data_send_status_set(bool set)
{
	si.timeout_data_send_status = set;
	// DBG_PRINT(TT_C_BLACK,"TIMEOUT DATA SEND SET:%s", si.timeout_data_send_status ? "TRUE":"FALSE" );
}
/*===========================================================================
FUNCTION si_timeout_data_send_status_get

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool si_timeout_data_send_status_get(void)
{
	return si.timeout_data_send_status;
}
/*===========================================================================
FUNCTION timeout_data_get

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool timeout_data_get(sensor_protocol_set_type protocol_type, def_sensor_info* inout)
{
	bool status = false;
	if(si_timeout_data_send_status_get())
	{
		switch(protocol_type)
		{
			case SPS_A121:
			{
				si_timeout_data_type ptr = {0,};
				if(si_timeout_data_q_peek(&ptr))
				{
					inout->unixtime	= user_get_tick() - ptr.timeout_set_sec;
					inout->a121.detection   = ptr.data.a121.detection   ;
					inout->battery_life	= ptr.data.battery_life;		
					// DBG_PRINT(TT_C_RED,"timeout_data_get, time:%d(%d-%d)",(int)inout->unixtime, (int)user_get_tick(), (int)ptr.timeout_set_sec);			
					status = true;
				}
				else
				{
					status = false;
				}
			}
			break;
			default:
			break;		
		}
	}

	return status;
}
/*===========================================================================
FUNCTION si_sensor_backup_data_clear

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void si_sensor_backup_data_clear(void)
{
}
/*===========================================================================
FUNCTION si_sensor_backup_data_set

DESCRIPTION
ptr : 데이터를 백업 할 버퍼 포인터
len : 데이터 크기  
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void si_sensor_backup_data_set(uint32_t timestamp, uint8_t* ptr, uint16_t len)
{
}
/*===========================================================================
FUNCTION si_sensor_backup_data_get

DESCRIPTION
ptr : 복사 할 버퍼의 포인터
size : 복사 할 버퍼의 크기
idx : 버퍼 인덱스 
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool si_sensor_backup_data_get(uint32_t* timestamp, uint8_t* ptr, uint16_t* len, uint8_t idx)
{
	return true;
}
/*===========================================================================
FUNCTION si_rsp_timeout_timer_start

DESCRIPTION
	si statemachine에서 Hang 걸림 방지용 타이머이며, 무조건 SI_POWER_OFF로 가도록 함.
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void si_rsp_timeout_timer_start(uint32_t timeout)
{
	osStatus_t status;
	status = osTimerStart(si_rsp_timeout_Handle, timeout);       // start timer
	if (status != osOK)
	{
		// Timer could not be started
		FreeRTOS_exceptionCb();
	}		
}
/*===========================================================================
FUNCTION si_rsp_timeout_timer_stop

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void si_rsp_timeout_timer_stop(void)
{
	osStatus_t status;
	status = osTimerStop(si_rsp_timeout_Handle);       // start timer
	if((status != osOK) && (status != osErrorResource))
	{
		// Timer could not be started
		FreeRTOS_exceptionCb();
	}		
	si.req_cmd = SI_NONE_F;
	si.need_stateM = false;
	si.ui_req_check = false;
	si.alarm_req_check = false;
	si.resp_ptr = NULL;
	si.len = 0;
	si.event = SI_NONE_F;
	//MSG_DEBUG("SI_RSP_TIMER_STOP", MSG_NONE, MSG_NONE, MSG_NONE);
}
/*===========================================================================
FUNCTION si_recv_wait_timeout_timer_start

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void si_recv_wait_timeout_timer_start(uint32_t timeout)
{
	osStatus_t status;
	status = osTimerStart(si_recv_wait_timeout_Handle, timeout);       // start timer
	if (status != osOK)
	{
		// Timer could not be started
		FreeRTOS_exceptionCb();
	}	
}
/*===========================================================================
FUNCTION si_recv_wait_timeout_timer_stop

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void si_recv_wait_timeout_timer_stop(void)
{
	osStatus_t status;
	status = osTimerStop(si_recv_wait_timeout_Handle);       // start timer
	if((status != osOK) && (status != osErrorResource))
	{
		// Timer could not be started
		FreeRTOS_exceptionCb();
	}	
}
/*===========================================================================
FUNCTION set_si_state_var

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void set_si_state_var(si_state_var_type in)
{
	memcpy(&si, &in, sizeof(si_state_var_type));
}
/*===========================================================================
FUNCTION get_si_state_var

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void get_si_state_var(si_state_var_type* inout)
{
	memcpy(inout, &si, sizeof(si_state_var_type));
}
/*===========================================================================
FUNCTION set_si_info_var

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void set_si_info_var(si_info_var_type in)
{
	memcpy(&si_info, &in, sizeof(si_info_var_type));
}
/*===========================================================================
FUNCTION get_si_info_var

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void get_si_info_var(si_info_var_type* inout)
{
	memcpy(inout, &si_info, sizeof(si_info_var_type));
}
/*===========================================================================
FUNCTION buffer_shift

DESCRIPTION
1. 시프트 한 자리는 0으로 초기화
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void buffer_shift(uint8_t* inout,uint16_t buffer_size, uint16_t len, uint16_t shift)
{
	if( (len + shift) < buffer_size )
	{
		memmove(inout + shift, inout, len);
		/* 시프트 한 만큼 0으로 초기화 */
		for(uint8_t idx=0; idx < shift; idx++)
		{
			inout[idx] = 0;
		}
	}
	else
	{
		/* memory overflow */
	}
}
/*===========================================================================
FUNCTION si_data_request

DESCRIPTION
alarm 또는 ui에서 모뎀 관련 데이터를 요청할 때 사용 하는 함수, ui 또는 alarm만 가능해서
둘다 사용하도록 하면 에러 발생 시킴.
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool si_data_request(si_name_type cmd, bool ui, bool alarm, uint8_t id_index)
{
	/* 에러 발생 - ui, alarm 둘 중 하나만 사용해야함*/
	if(ui && alarm)
	{
		return false;
	}

	/* alarm 또는 ui에서 요청함 */
	si_cmd_type mptr;
	mptr.hdr.cmd = cmd;
	mptr.req.ui = ui;
	mptr.req.alarm = alarm;
	mptr.req.id_index = id_index;
	// /* Send message */
	osMessageQueuePut(Si_MsgQueueHandle, &mptr, 0, osWaitForever);
	// DBG_PRINT(TT_C_MAGENTA,"si_message q put cmd:%d",cmd);
	return true;
}
/*===========================================================================
FUNCTION modem_resp_parsing
DESCRIPTION
delimiter: 구분자
in : rawdata
argc : argv의 개수 값을 받을 주소
argv : 기본 argv 버퍼랑 연결 할 argv의 주소
out_argv : 외부 argv 버퍼 주소 
out_argv_size 외부 argv 버퍼 크기 
DEPENDENCIES
SIDE EFFECTS

===========================================================================*/
void modem_resp_parsing(const char* delimiter, char* in, uint8_t* argc, char*** argv, char** out_argv, uint8_t out_argv_size)
{
	uint8_t modem_argc = 0;	
	char **ptr;
	char *tok;
	char *str_ptr = in;	
	uint8_t argc_size = 0;

	if(out_argv != NULL)
	{
		ptr = out_argv;
		argc_size = out_argv_size;
	}
	else
	{
		ptr = modem_argv;
		argc_size = MODEM_ARGC_SIZE_MAX;
	}
	while((tok = strtok_r(str_ptr, delimiter, &str_ptr)) != NULL)
	{
		/* ptr 저장 */
		ptr[modem_argc] = tok;
		modem_argc++;
		if(modem_argc >= argc_size)
		{
			/* overflow */
			break;
		}
	}
	if(argc != NULL)
	{
		*argc = modem_argc;
	}
	if(argv != NULL)
	{
		*argv = modem_argv;
	}
}
/*===========================================================================
FUNCTION SiTask_init

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void SiTask_init(void)
{
	si_q_init();
}
/*===========================================================================
FUNCTION IoTask_common_messageput

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void SiTask_common_messageput(si_name_type cmd)
{
	si_cmd_type msg = {0,};
	msg.hdr.cmd = cmd;
	osMessageQueuePut(Si_MsgQueueHandle, &msg, 0, osWaitForever);
}
/*===========================================================================
FUNCTION SiTask_socket_ota_status_set

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void SiTask_socket_ota_status_set(bool active)
{
	si.socket_ota_active = active;
}
/*===========================================================================
FUNCTION SiTask_socket_ota_status_get

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool SiTask_socket_ota_status_get(void)
{
	return si.socket_ota_active;
}
/*===========================================================================
FUNCTION SiTask_socket_ota_send

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void SiTask_socket_ota_send(uint8_t* ptr, uint16_t len, common_main2si_mode_def mode)
{
	si_cmd_type mptr;
	mptr.hdr.cmd = SI_RESPONSE_FROM_MAIN_F;
	if(ptr != NULL)
	{
		mptr.main.resp_ptr = ptr;
		memcpy(mptr.main.resp_buffer, ptr, len);
	}
	mptr.main.resp_len = len;
	mptr.main.mode = mode;
	osMessageQueuePut(Si_MsgQueueHandle, &mptr, 0, osWaitForever);
	memset(ptr, 0, len);
}
/*===========================================================================
FUNCTION SiTask_fwupdate_mode_set

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void SiTask_fwupdate_mode_set(bool mode)
{
	si.fw_update_mode = mode;
}
/*===========================================================================
FUNCTION SiTask_fwupdate_mode_get

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool SiTask_fwupdate_mode_get(void)
{
	return si.fw_update_mode;
}
/*===========================================================================
FUNCTION SiTask_data_resend_status_set

DESCRIPTION
- 재전송은 최대 한번만 하도록 해야 함.. 늘려봤자 밑도 끝도 없음..
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void SiTask_data_resend_status_set(bool flag)
{
	if(flag)
	{
		si.data_resend_flag = flag;
	}
	else
	{
		si.data_resend_flag = flag;
		si.data_resend_cnt = 0;
	}
}
/*===========================================================================
FUNCTION SiTask_data_resend_status_get

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool SiTask_data_resend_status_get(void)
{
	bool ret = false;
	if(si.data_resend_cnt < RESEND_CNT_MAX) // 1 까지 허용
	{
		if(si.data_resend_flag)
		{
			si.data_resend_cnt++;
		}
		else
		{
			si.data_resend_cnt = 0 ;
		}
		ret = si.data_resend_flag;
	}
	else
	{
		ret = false; // 무조건 재전송 금지 
	}

	if(ret)
	{
		EVT_PRINT("Resend start");
	}
	return ret;
}
/*===========================================================================
FUNCTION set_lguplus_qualityreport

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void set_lguplus_qualityreport(lguplus_qualityreport_type in)
{
	memcpy(&lguplus_qr, &in, sizeof(lguplus_qualityreport_type));
}
/*===========================================================================
FUNCTION get_lguplus_qualityreport

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void get_lguplus_qualityreport(lguplus_qualityreport_type* inout)
{
	memcpy(inout, &lguplus_qr, sizeof(lguplus_qualityreport_type));
}
/*===========================================================================
FUNCTION get_siTask_wroking_status

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool get_siTask_working_status(void)
{
	return si.task_working;
}
/*===========================================================================
FUNCTION SiTask

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void SiTask(void *argument)
{
	osStatus_t status;
	osPriority_t priority;
	osThreadId_t id;
	UNUSED(priority);
	UNUSED(id);
	si_cmd_type msg_ptr = {0,};
	SiTask_init();
	for(;;)
	{
		status = osMessageQueueGet(Si_MsgQueueHandle, &msg_ptr, NULL, osWaitForever);   // wait for message
		if (status == osOK)
		{
			// DBG_PRINT(TT_C_BLACK, "get msg => cmd:%d, id:%p",msg_ptr.hdr.cmd, msg_ptr.hdr.id);
			/* processing */
			switch (msg_ptr.hdr.cmd)
			{
				case SI_THREAD_INIT_F:
					break;
				case SI_RECV_WAIT_E:
					si.need_stateM = true;
					break;
				case SI_CMD_RSP_TIMEOUT_E:
					si.need_stateM = true;
					// DBG_PRINT(TT_C_BLACK,"si rsp timeout");
					break;
				case SI_RESPONSE_FROM_NETWORK_F:
				{
					/* network에서 보낸 메시지 들어오는 곳 */
					si.resp_ptr = msg_ptr.si.resp_ptr;
					memset(si.resp_buffer, 0, sizeof(si.resp_buffer));
					memcpy(si.resp_buffer, msg_ptr.si.resp_buffer, msg_ptr.si.resp_len);
					si.len = msg_ptr.si.resp_len;
					si.net_cmd = msg_ptr.si.net_cmd;
					si.nw_result = msg_ptr.si.result;
					si.need_stateM = true;
					// DBG_PRINT(TT_C_GREEN,"SI_RESPONSE_FROM_NETWORK_F,net_cmd:%d, recv:%s",si.net_cmd,si.resp_buffer);
				}
					break;
				case SI_RESPONSE_FROM_MAIN_F:
				{
					si.len = 0;
					memset(si.resp_buffer, 0, sizeof(si.resp_buffer));
					if(msg_ptr.main.resp_len != 0)
					{
						si.resp_ptr = msg_ptr.main.resp_ptr;
						if(msg_ptr.main.resp_len != 0)
						{
							memcpy(si.resp_buffer, msg_ptr.main.resp_buffer, msg_ptr.main.resp_len);					
						}
						si.len = msg_ptr.main.resp_len;
						//  DBG_PRINT(TT_C_GREEN,"SI_RESPONSE_FROM_MAIN_F,net_cmd:%d, recv:%s",si.net_cmd,si.resp_buffer);
					}
					si.main2si_mode = msg_ptr.main.mode;
					si.need_stateM = true;

				}
					break;
				case SI_OTA_REQ_START_E:
				{
					si.ota_req_start = true;
					//teraterm_debugPrintf(DBG_LV_NORMAL,__FILE__,__LINE__,NULL,"SI_OTA_REQ_START");
					// DBG_PRINT(TT_C_BLACK,"SI_OTA_REQ_START");
				}
					break;
				case SI_SOCKET_DATA_SEND_F:
				case SI_REMS_HTTP_DATA_SEND_F:
				case SI_FOTA_F:
				case SI_LGUPLUS_SOCKET_DATA_SEND_F:
				case SI_LGUPLUS_DFOTA_F:
				case SI_LORA_JOIN_F:
				case SI_LORA_RSSI_F:
				case SI_LORA_DATA_SEND_F:
				case SI_LORA_INFO_SEND_F:
				case SI_LORA_RF_TEST_F:
				case SI_NBIOT_RF_TEST_F:
				case SI_CNUM_F:
				case SI_RSSI_F:
				case SI_TIME_F:
				case SI_NVR_SERIAL_F:
				case SI_NUESTATS_F:		
				case SI_CGMR_F:
				case SI_DETACH_F:
				case SI_ATTACH_F:
				case SI_USIM_DEACTIVATION_F:	
				{
					/* 등록 된 센서 id 값을 확인하여 등록 된 수 마다 CID, auth 키를 바꿔가면서 전송 할 수 있도록 여기에서 메시지 전송 */
					/*mux 0번째 id에 들어있는 개수 확인 */

					/* 만약 다른 시나리오 수행 중에 새로운 요청이 들어오면 큐에다 저장하고
					그 시나리오가 끝날 경우에는 큐를 확인하여 예약 된 것이 있으면 그걸 수행 함.
					조건은 POWER_OFF_S에서 모뎀 전원 OFF 명령어 전달하기 전*/
					set_si_rsp_timeout(user_device_mode_get());
					if(si.stmachine_run)
					{
						si_request_info_type info;
						
						info.alarm_req_check = msg_ptr.req.alarm;
						info.ui_req_check = msg_ptr.req.ui;
						info.req_cmd = (si_name_type)msg_ptr.hdr.cmd;
						info.id_index = msg_ptr.req.id_index;
						/* 들어온 요청 예약 - queue에 저장 */
						si_request_q_put(info);
						// DBG_PRINT(TT_C_GREEN,"SI THREAD busy, queue input, cmd:%d", (int)info.req_cmd);
					}
					else
					{	
						/* 알람 또는 UI에서 요청 한 커맨드 */
						si.id_idx = msg_ptr.req.id_index;
						si.alarm_req_check = msg_ptr.req.alarm;
						si.ui_req_check = msg_ptr.req.ui;
						si.req_cmd = (si_name_type)msg_ptr.hdr.cmd;
						/* 예약 없으므로 바로 수행 */
						si.stmachine_run = true;
						si.need_stateM = true;
						if((msg_ptr.hdr.cmd == SI_SOCKET_DATA_SEND_F) || 
							(msg_ptr.hdr.cmd == SI_LORA_DATA_SEND_F) ||
							(msg_ptr.hdr.cmd == SI_LORA_INFO_SEND_F) ||
							(msg_ptr.hdr.cmd == SI_LGUPLUS_SOCKET_DATA_SEND_F))
						{
							si.data_send_ready = true;
							si.backup_cmd = msg_ptr.hdr.cmd;
						}
						WakeupTask_common_messageput(WAKEUP_ENABLE_E);
						// DBG_PRINT(TT_C_GREEN,"SI THREAD free, request start, cmd:%d", (int)si.req_cmd);
					}
				}
					break;
				default:
					break;
			}

			if (si.need_stateM == true)
			{
				si.need_stateM = false;
				if(si.stmachine_run)
				{
					si.task_working = true;
					si_rsp_timeout_timer_start(si_rsp_timeout_max);
					si_do_event(msg_ptr.hdr.cmd);
				}
			}

			/* queue 확인 후 저장되어 있던 내용을 si 메시지로 재전달  */
			if(si.stmachine_run == false)
			{
				/* SI 시작 */
				memset(&si.reqest_info,0,sizeof(si_request_info_type));
				if(si_request_q_get(&si.reqest_info))
				{
					WakeupTask_common_messageput(WAKEUP_ENABLE_E);
					/* 스테이트머신이 도는 동안  쌓였던 디버그 메시지 처리하도록 SI thread 잠시 wait 상태로 빠지게 함.*/
					/* 메시지 전송 */
					si_data_request(si.reqest_info.req_cmd,si.reqest_info.ui_req_check,si.reqest_info.alarm_req_check,si.reqest_info.id_index);
					DBG_PRINT(TT_C_GREEN,"SI Task request queue get cmd:%d",si.reqest_info.req_cmd);
				}
				else
				{
					/* si 종료 */
					WakeupTask_common_messageput(WAKEUP_DISABLE_E);
					si.task_working = false;
					DBG_PRINT(TT_C_GREEN,"SI Task nothing to do, thread exit");
				}
				/* MainTask에 최종보고 */
				if(si.data_send_ready)
				{
					si.data_send_ready = false;
					MainTask_evt_messageput(MAIN_NETWORK_SEND_RESULT_F, si.backup_cmd, si.data_send_success, false, NULL);
					si.data_send_success = false;
					osDelay(100);// maintask가 다 처리하는데 걸리는 시간
				}
			}			
		}
	}
  /* USER CODE END SiTask */
}
