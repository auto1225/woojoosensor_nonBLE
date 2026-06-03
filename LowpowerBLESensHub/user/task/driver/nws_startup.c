/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*


					N W S _ S T A R T U P    C O D E

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

  Copyright (c) 2022 by CS INCORPORATED.
  All Rights Reserved.
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/


/* <EJECT> */
/*===========================================================================
						EDIT HISTORY FOR MODULE


when           who     what, where, why
--------     ---     ----------------------------------------------------------

===========================================================================*/

/*===========================================================================
                        EDIT HISTORY FOR MODULE

$Header:   thtimer.h

when      who   what, where, why
--------  ---   ----------------------------------------------------------
00/00/00  aaa   bbb
===========================================================================*/

/*===========================================================================

                     INCLUDE FILES FOR MODULE

===========================================================================*/
/* Every thread including : except main thread body file */
#include "user_common.h"
/*===========================================================================

                         M A C R O

===========================================================================*/
#define AT_RSP_CREG_OK	",1"

#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172)
#define DEFAULT_SET_SIZE_MAX 11
#elif (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT)
#define DEFAULT_SET_SIZE_MAX 7
#define LWM2M_SET_SIZE_MAX 10
#endif
#define LORA_NETWORK_JOIN_RETRY_COUNT_MAX 10
#define LORAWAN_NJS_DELAY_MS 5000
#define LORAWAN_ERROR_DELAY_MS 3000

#define HW_RESET_MASK  0b01 // 하드웨어 리셋 비트 마스크
#define SW_RESET_MASK  0b10 // 소프트웨어 리셋 비트 마스크

#define LWM2M_TIMEOUT_CNT_MAX 1
#define LWM2M_CNT_MAX 255
/*===========================================================================

                         T Y P E   D E F

===========================================================================*/

/* minor states */
typedef enum
{
	NONE_S,							// no state
	ENTER_S,						// entering this state
	POWER_ON_S,						// 모뎀 키기
	PIN_CHECK_S,					// PIN 상태 확인
	PIN_INPUT_S,					// PIN 입력 
	MODEM_RESET_S,					// 모뎀 리셋
	CPSMS_RD_S,						//PSM 모드 확인
	CPSMS_WR_S,						// PSM 모드 설정
    NETWORK_SET_S,                    // 네트웍 설정
    BOOT_CHECK_S,                    // 모뎀 부팅 메시지 확인.
    ECHO_OFF_S,                        // 명령어 에코를 off 함
    AUTH_NETWORK_S,                    // 네트워크 상태 확인
	CIMI_S,							// IMSI 정보 읽어옴
	CFUN_S,							// 안테나 설정 켬/끔, 모듈 리셋하면 안테나 다시 켜짐 
	LWM2M_SET,						// LGU+ LWM2M 설정
	LWM2M_CHECK,					// LGU+ LWM2M 상태 확인
	LWM2M_DFOTA_CHECK,				// LGU+ LWM2M DFOTA 상태 확인
	/* LoRa  */
	DEVEUI_RD_S,
	DEVEUI_WR_S,
	APPEUI_RD_S,
	APPEUI_WR_S,
	APPKEY_RD_S,
	APPKEY_WR_S,		
	JOIN_CHECK_S,					// 네트워크 상태 확인 
	LINK_CHECK_S,		// LINK Check
	JOIN_S,					// 네트워크 상태 확인

	/* common */
	DEFAULT_SET,					// 네트웍 설정





	EXIT_S							// exiting
} min_type;

typedef enum
{
	MODULE_SW_RST,
	MODULE_HW_RST,
	MODULE_SW_HW_RST
} module_reset_type;

typedef enum
{
	MODULE_PIN_NONE,
	MODULE_PIN_READY,
	MODULE_PIN_SIMPIN,
	MODULE_PIN_PUK,
	MODULE_PIN_PUK_BLOCKED,

	MODULE_PIN_MAX
} module_pin_type;
/*===========================================================================

                         Global Variable

===========================================================================*/

/*===========================================================================

                         Local Variable

===========================================================================*/
static min_type state = ENTER_S;   	// entry state
static min_type new_state;          // new state if any
static nw_maj_type ret_state;      	// return state
static int retry;
int attach_retry_max = NETWORK_SW_ATTACH_RETRY_COUNT_MAX;
int reset_retry_cnt;
module_reset_type reset_type;

static int setting_idx;
static uint8_t set_psm_mode = 1; // 0 : 끄기, 1: 켜기
#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172)
typedef struct{
	int at_cmd;
	char attach_msg[3];
} default_set_type;
static const default_set_type default_set[DEFAULT_SET_SIZE_MAX]=
{
	{MODEM_CMD_RAK3172_NWM,"1"},// LoRaWAN mode [0:Point-to-point, 1:LoRaWAN]
	{MODEM_CMD_RAK3172_NJM,"1"}, //OTAA 설정
	{MODEM_CMD_RAK3172_CFM,"0"}, // [출차지연 FIX] 비확인형(UNCONFIRMED). 확인형(1)은 ACK대기·내부재전송으로 송신1회 15~40초→그동안 센서 LOCK→출차 지연. 주차센서는 비확인형이 표준(주기보고로 손실보완).
	{MODEM_CMD_RAK3172_CLASS,"A"},
	{MODEM_CMD_RAK3172_BAND,"7"}, // KR920설정
	{MODEM_CMD_RAK3172_DR,"5"}, // [출차 FIX] SF7(DR5). airtime ~0.05s로 듀티사이클 거의 무시 → 변화송신+하트비트가 가까워도 위반 없음(출차지연/실패 제거). 데스크 RSSI-49 강함. 필드 장거리는 ADR.
	{MODEM_CMD_RAK3172_LPM,"1"}, // Low power mode of the device
	{MODEM_CMD_RAK3172_LPMLVL,"2"}, //(1 = STOP1 Mode; 2 = STOP2 Mode)
	#if 1
	{MODEM_CMD_RAK3172_ADR,"0"}, //ADR on/off (0 = OFF, 1 = ON)
	{MODEM_CMD_RAK3172_TXP,"0"}, // index 9, KR920: 0(max power) ~ 7(lower power), default: 0	
	{MODEM_CMD_RAK3172_LBT,"1"}, //LBT가 활성화되면 장치는 먼저 RSSI 레벨을 확인하고, 다른 장치가 이미 전송하고 있는 것으로 보이면 잠시 후 패킷 전송을 다시 시도합니다.
	#else
	{MODEM_CMD_RAK3172_ADR,"1"}, //ADR on/off (0 = OFF, 1 = ON)
	{MODEM_CMD_RAK3172_TXP,"0"}, // index 9, KR920: 0(max power) ~ 7(lower power), default: 0
	{MODEM_CMD_RAK3172_LBT,"0"}, 
	#endif
};
#elif (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT)
typedef struct{
	int at_cmd;
	modem_at_cmd_direction dir;
	char attach_msg[32];
} bc95_default_set_type;

typedef struct{
	int at_cmd;
	modem_at_cmd_direction dir;
	char attach_msg[1];
} bc95_lwm2m_set_type;
static const bc95_default_set_type bc95_default_set[DEFAULT_SET_SIZE_MAX]=
{
	{MODEM_CMD_BC95_NNUESTATS,AT_DIR_NORMAL,""},
	{MODEM_CMD_BC95_CIMI,AT_DIR_NORMAL,""},
	{MODEM_CMD_BC95_NCCID,AT_DIR_NORMAL,""},
	{MODEM_CMD_BC95_CGSN,AT_DIR_WRITE,"1"},
	{MODEM_CMD_BC95_CFUN,AT_DIR_WRITE,"0"}, 
	{MODEM_CMD_BC95_NBAND,AT_DIR_WRITE,"5"},
	{MODEM_CMD_BC95_NCONFIG,AT_DIR_WRITE,"CELL_RESELECTION,TRUE"},
};

static const bc95_lwm2m_set_type bc95_lwm2m_set[LWM2M_SET_SIZE_MAX]=
{
	{MODEM_CMD_BC95_CIMI,AT_DIR_NORMAL,""},
	{MODEM_CMD_BC95_NCCID,AT_DIR_NORMAL,""},
	{MODEM_CMD_BC95_CGSN,AT_DIR_WRITE,"1"},
	{MODEM_CMD_BC95_QGMR,AT_DIR_NORMAL,""},
	{MODEM_CMD_BC95_QLWSERVERIP,AT_DIR_READ,""}, 
	{MODEM_CMD_BC95_QLWEPNS,AT_DIR_READ,""},
	{MODEM_CMD_BC95_QLWMBSPS,AT_DIR_READ,""},
	{MODEM_CMD_BC95_QBOOTSTRAPHOLDOFF,AT_DIR_READ,""},
	{MODEM_CMD_BC95_QREGSWT,AT_DIR_READ,""},
	{MODEM_CMD_BC95_NRB,AT_DIR_NORMAL,""},// 리셋 이후 +QLWEVTIND:8 이 뜨는 지 확인
	// {MODEM_CMD_BC95_QGMR,AT_DIR_NORMAL}
};
#endif



#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT)
#if NB_IOT_TEST_SET
#define TEST_SET_SIZE_MAX 5
typedef struct{
	int at_cmd;
	modem_at_cmd_direction dir;
	char attach_msg[32];
} test_set_type;
static int test_idx;
static const test_set_type test_set[TEST_SET_SIZE_MAX]=
{
	{MODEM_CMD_BC95_NRB,AT_DIR_NORMAL, ""},// AT+NRB
	{MODEM_CMD_BC95_CPSMS, AT_DIR_WRITE, "0"}, //AT+CPSMS=0
	{MODEM_CMD_BC95_QREGSWT, AT_DIR_WRITE, "2"}, // AT+QREGSWT=2
	{MODEM_CMD_BC95_NCONFIG, AT_DIR_WRITE, "AUTOCONNECT,TRUE"},//AT+NCONFIG=AUTOCONNECT,TRUE
	{MODEM_CMD_BC95_NCONFIG, AT_DIR_WRITE, "IPV6_GET_PREFIX_TIME,65535"}, // at+nconfig=IPV6_GET_PREFIX_TIME,65535
};
#endif/* NB_IOT_TEST_SET */
#endif/* (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT) */
/*===========================================================================

                         Prototype

===========================================================================*/

/*===========================================================================

                         TIMER Define

===========================================================================*/

/*===========================================================================

                         TIMER Callback Func.

===========================================================================*/



/*===========================================================================

                        Local Func.

===========================================================================*/
#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT)
/*===========================================================================
FUNCTION bc95_default_set_data_get

DESCRIPTION
	Minor State
DEPENDENCIES


SIDE EFFECTS

===========================================================================*/
bool bc95_default_set_data_get(int at_cmd, char* data)
{
	static uint8_t rsrp_err_cnt;
	bool ret = true;
	char debug_msg[64]={0,};
	int debug_len = 0;
	uint8_t modem_argc = 0;
	char **argv;
	modem_resp_parsing(":,\r\n", data, &modem_argc, &argv, NULL, 0);	
	switch(at_cmd)
	{
		case MODEM_CMD_BC95_NNUESTATS:
		{
			uint8_t idx = 0;
			for(uint8_t i=0; i < modem_argc; i++)
			{
				if(strstr(argv[i],"Signal power"))
				{
					idx = i;
					break;
				}
			}
			int rsrp = abs(atoi(argv[idx+1]));
			rsrp = rsrp/ 10;
			if(rsrp < 3000) // overflow 32768
			{
				MainTask_common_data_messageput(MAIN_NETWORK_NUESTATS_RESULT_F, true, (uint32_t)rsrp);
			}
			else
			{
				/* 재시도 */
				if(rsrp_err_cnt >= 1)
				{
					rsrp_err_cnt = 0;
					ret = true;
				}
				else
				{
					ret = false;
					rsrp_err_cnt++;
				}
			}
		}
		break;
		case MODEM_CMD_BC95_CIMI:
		{
			rsrp_err_cnt = 0;
			safe_strncpy(si.cimi,argv[0]);
			if(si.cimi[5] == '9')
			{
				ret = false;
			}
			debug_len = snprintf(debug_msg,sizeof(debug_msg),"GET CIMI:%s",si.cimi);
		}
		break;
		case MODEM_CMD_BC95_NCCID:
		{
			if(strnlen_s(argv[1]))
			{
//				bool status = false;
				nv_setting_value_type setval = {0,};
				uint32_t setval_size = sizeof(nv_setting_value_type);
				uint32_t addr = FLASH_SETTING_VALUE_START_ADDR;

				safe_strncpy(si.nccid,argv[1]);
				if(nv_flash_read(addr, (uint8_t *)&setval, setval_size))
				{
					/* ICCID의 길이만큼만 비교함 */
					if(memcmp(si.nccid, setval.lg.iccid, 19) == 0)
					{
						/* ICCID가 동일 할 경우 */
					}
					else
					{
						/* 다를 경우, 최신 업데이트 수행 */
						if(nv_flash_write(addr, (uint8_t *)&setval, setval_size))
						{
							/* 정상적으로 저장 했을 경우 */
//							status = true;
							/* Debug LOCK 걸러 가야함 */
						}

					}
				}
				debug_len = snprintf(debug_msg,sizeof(debug_msg),"GET NCCID:%s[%s]",si.nccid, setval.lg.iccid);	
			}
		}
		break;
		case MODEM_CMD_BC95_CGSN:
		{
			if(modem_argc >=1)
			{
				safe_strncpy(si.imei,argv[1]);
				debug_len = snprintf(debug_msg,sizeof(debug_msg),"GET IMEI:%s",si.imei);
			}
		}
		break;
		case MODEM_CMD_BC95_CFUN:
		{

		}
		break;
		case MODEM_CMD_BC95_NBAND:
		{

		}
		break;
		case MODEM_CMD_BC95_NCONFIG:
		{

		}
		break;
		default:
		break;										
	}
	if(debug_len)
	{
		DBG_PRINT(TT_C_BLACK,"%s",debug_msg);
	}
	return ret;
}
/*===========================================================================
FUNCTION bc95_default_set_data_get

DESCRIPTION

AT+CPIN?
+CPIN: READY
+CPIN: SIM PIN
+CPIN: SIM PUK    -> NW Detach 수행 해야 함.
+CPIN: SIM PUK BLOCKED -> NW Detach 수행 해야 함.
DEPENDENCIES
SIDE EFFECTS

===========================================================================*/
module_pin_type bc95_cpin_check_process(char* data)
{
	module_pin_type ret = MODULE_PIN_NONE;
	uint8_t modem_argc = 0;
	char **argv;
	modem_resp_parsing(":\r\n", data, &modem_argc, &argv, NULL, 0);	

	for(uint8_t i=0; i < modem_argc; i++)
	{
		if(strstr(argv[i], "READY"))
		{
			ret = MODULE_PIN_READY;
			break;
		}
		else if(strstr(argv[i], "SIM PIN"))
		{
			ret = MODULE_PIN_SIMPIN;
			break;
		}
		else if(strstr(argv[i], "SIM PUK"))
		{
			ret = MODULE_PIN_PUK;
			break;
		}
		else if(strstr(argv[i], "SIM PUK BLOCKED"))
		{
			ret = MODULE_PIN_PUK_BLOCKED;
			break;
		}	
	}

	return ret;
}
/*===========================================================================
FUNCTION bc95_default_set_data_get

DESCRIPTION

	PIN_CP_RES_NONE, // 아무런 이벤트도 없음.
	PIN_CP_RES_INPUT, // 입력
	PIN_CP_RES_OK,//"OK", Successful configuration.
	PIN_CP_RES_PIN_ALREADY_ENABLED, //"PIN already enabled", PIN already enabled.
	PIN_CP_RES_ERR_PIN_DISABLED, //"ERROR PIN disabled", PIN is disabled.
	PIN_CP_RES_ERR_PIN_RETRY, // "ERROR wrong PIN <PIN_retries_remaining>", remaining PIN retries.
	PIN_CP_RES_ERR_PIN_BLOCK, // "ERROR PIN blocked", PIN is locked.
	PIN_CP_RES_ERR_PUK_RETRY, // "ERROR wrong PUK <puk_retries_remaining>", remaining PUK retries.
	PIN_CP_RES_ERR_PUK_BLOCK, // "ERROR PUK blocked", PUK blocked.
	PIN_CP_RES_ERR_WRONG, // "ERROR wrong format", Format is wrong.
	PIN_CP_RES_ERR, // "ERROR", Failed configuration.
DEPENDENCIES
SIDE EFFECTS

===========================================================================*/
pin_check_process_res_def bc95_npin_check_process(char* data, uint8_t* count_ptr)
{
	bool error = false;
	pin_check_process_res_def ret = PIN_CP_RES_NONE;
	uint8_t modem_argc = 0;
	char **argv;
	uint8_t* count = count_ptr;
	uint8_t i = 0, idx = 0;
	modem_resp_parsing(":()\r\n", data, &modem_argc, &argv, NULL, 0);	
	for(idx=0; idx < modem_argc; idx++)
	{
		if(strstr(argv[idx], "NPIN"))
		{
			i = idx;
			break;
		}
		else if(strstr(argv[idx], "ERROR"))
		{
			error = true;
			break;
		}
	}

	if(error)
	{
		ret = PIN_CP_RES_ERR;
	}
	else
	{
		for(i=idx; i < modem_argc; i++)
		{
			if(strstr(argv[i], "PIN already enabled"))
			{
				ret = PIN_CP_RES_PIN_ALREADY_ENABLED;
				break;
			}
			else if(strstr(argv[i], "ERROR PIN disabled"))
			{
				ret = PIN_CP_RES_ERR_PIN_DISABLED;
				break;
			}
			else if(strstr(argv[i], "ERROR wrong PIN")) // +NPIN: ERROR wrong PIN (2)
			{
				if(count != NULL)
				{
					*count = (uint8_t)(argv[i+1][0] - '0');
				}
				ret = PIN_CP_RES_ERR_PIN_RETRY;
				break;
			}
			else if(strstr(argv[i], "ERROR PIN blocked"))
			{
				ret = PIN_CP_RES_ERR_PIN_BLOCK;
				break;
			}
			else if(strstr(argv[i], "ERROR wrong PUK")) //+NPIN: ERROR wrong PUK (8)
			{
				if(count != NULL)
				{
					*count = (uint8_t)(argv[i+1][0] - '0');
				}
				ret = PIN_CP_RES_ERR_PUK_RETRY;
				break;
			}
			else if(strstr(argv[i], "ERROR PUK blocked"))
			{
				ret = PIN_CP_RES_ERR_PUK_BLOCK;
				break;
			}
			else if(strstr(argv[i], "ERROR wrong format"))
			{
				ret = PIN_CP_RES_ERR_WRONG;
				break;
			}
			else if(strstr(argv[i], "OK")) 
			{
				ret = PIN_CP_RES_OK;
				break;
			}
			else if(strstr(argv[i], "ERROR"))
			{
				ret = PIN_CP_RES_ERR;
				break;
			}										
		}
	}

	return ret;
}
#endif
/*===========================================================================
FUNCTION power_on_next_evt_check

DESCRIPTION
	Minor State
DEPENDENCIES


SIDE EFFECTS

===========================================================================*/
void power_on_next_evt_check(network_name_type event)
{
	bool status = true;//false
	
	switch(event)
	{
		case NETWORK_MODEM_DETACH_E:
		{
			net.detach_evt = true;
			// new_state = POWER_ON_S;
			// net.event = NETWORK_SET_CMD_E;	

			// reset_type = MODULE_SW_RST;
			new_state = CFUN_S;
			net.event = NETWORK_SET_CMD_E;				
		}
		break;
		case NETWORK_MODEM_ATTACH_E:
		{
			net.detach_evt = false;
			new_state = MODEM_RESET_S;
			net.event = NETWORK_RESET_MODEM_E;
			reset_type = MODULE_HW_RST;			
		}
		break;
		case NETWORK_LWM2M_DFOTA_E:
		{
			net.module_lwm2m_init = true;
			new_state = POWER_ON_S;
			net.event = NETWORK_SET_CMD_E;	
		}
		break;
		default:
		{
			if( network_modem_reset_flag_get() == true )
			{
				new_state = MODEM_RESET_S;
				net.event = NETWORK_RESET_MODEM_E;
				reset_type = MODULE_SW_HW_RST;
				network_modem_reset_flag_set(false);
				net.modem_resp.check_func = NULL;
			}
			else
			{
				if(status)
				{
					MainTask_led_status_ctrl_messageput(MLSC_NET_POWER_ON_F); 
					new_state = POWER_ON_S;
					net.event = NETWORK_SET_CMD_E;
				}
				else
				{
					response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX,NETWORK_POWER_ON_F, NETWORK_PROCESS_FAIL);
					new_state = POWER_ON_S;
					net.event = NETWORK_POWER_OFF_F;
				}
			}
		}
		break;
	}
}
/*===========================================================================
FUNCTION power_on_next_state_check

DESCRIPTION
	Minor State
DEPENDENCIES


SIDE EFFECTS

===========================================================================*/
void power_on_next_state_check(void)
{
	/* AT의 응답 값 확인 */
	#if NB_IOT_DM_PORT_ENABLE 
	if( send_at_cmd(NETWORK_SET_CMD_E, MODEM_CMD_BC95_NLOGLEVEL,AT_DIR_WRITE,"PROTOCOL,normal",NULL) )
	{
		set_rsp_timer(RSP_TIMEOUT_5SEC);
	}
	osDelay(3000);
	if( send_at_cmd(NETWORK_SET_CMD_E, MODEM_CMD_BC95_NLOGLEVEL,AT_DIR_WRITE,"APPLICATION,normal",NULL) )
	{
		set_rsp_timer(RSP_TIMEOUT_5SEC);
	}
	osDelay(3000);
	#endif /* NB_IOT_DM_PORT_ENABLE */

	#if NB_IOT_DM_PORT_DISABLE
	if( send_at_cmd(NETWORK_SET_CMD_E, MODEM_CMD_BC95_NLOGLEVEL,AT_DIR_WRITE,"PROTOCOL,none",normal_rsp_msg_handler) )
	{
		set_rsp_timer(RSP_TIMEOUT_5SEC);
	}
	osDelay(3000);
	if( send_at_cmd(NETWORK_SET_CMD_E, MODEM_CMD_BC95_NLOGLEVEL,AT_DIR_WRITE,"APPLICATION,none",normal_rsp_msg_handler) )
	{
		set_rsp_timer(RSP_TIMEOUT_5SEC);
	}
	osDelay(3000);
	#endif /* NB_IOT_DM_PORT_DISABLE */
	if(net.module_lwm2m_init == true)
	{
		net.module_lwm2m_init = false;
		new_state = LWM2M_SET;
		net.event = NETWORK_SET_CMD_E;
	}
	else	
	if(net.module_init == true)
	{
		MainTask_led_status_ctrl_messageput(MLSC_NET_ATTACH_TRY_F); 
		/* 만약 리셋 시도하였을 경우 */
		if(net.reset_check)
		{
			net.reset_check = false; // 
			new_state = NETWORK_SET_S;
			net.event = NETWORK_SET_CMD_E; 
		}
		else
		{
			new_state = BOOT_CHECK_S;
			net.event = NETWORK_WAIT_MSG_E; 
		}
	}
	else
	{
		if(net.module_default_init)
		{
			net.module_default_init = false;
			new_state = NETWORK_SET_S;
			net.event = NETWORK_SET_CMD_E; 			
		}
		else
		{
			new_state = DEFAULT_SET;
			net.event = NETWORK_SET_CMD_E;
		}	
	}
	EVT_PRINT("%s",net.module_init ? "Attach verification started":"Network init started");
	
	/* 
	해지 - 망접속 차단 및 USIM 변경확인용
	
	해지 했을 경우에는 "AT+CFUN=0" 으로 안테나를 끄는데, 
	이걸 끄게되면 USIM번호도 읽어올 수 없기에 읽는 기능을 제거함. 
	그냥 해지상태면 그냥 아예 어떠한 동작도 안하도록 함.
	*/
	if(net.usim_Termination == true)
	{
		// new_state = CIMI_S;
		// net.event = NETWORK_SET_CMD_E; 
		retry = 0;
		response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX,NETWORK_POWER_ON_F, NETWORK_PROCESS_FAIL);
		new_state = POWER_ON_S;
		net.event = NETWORK_POWER_OFF_F;							
	}
	/* 일시정지 - 주기적으로 리셋하여 망상태 확인 */
	if(net.usim_suspension == true)
	{
		new_state = NETWORK_SET_S;
		net.event = NETWORK_SET_CMD_E; 
		// reset_type = MODULE_HW_RST;
		// new_state = MODEM_RESET_S;
		// net.event = NETWORK_RESET_MODEM_E;
	}
	/* Slide sw event - detach */
	if(net.detach_evt == true)
	{
		reset_type = MODULE_SW_RST;
		new_state = CFUN_S;
		net.event = NETWORK_SET_CMD_E;
	}		
}
/*===========================================================================
FUNCTION bc95_lwm2m_set_data

DESCRIPTION
	Minor State
DEPENDENCIES


SIDE EFFECTS

===========================================================================*/
bool bc95_lwm2m_set_data(int at_cmd, char* write_data)
{
	bool ret = true;
	if (send_at_cmd(NETWORK_SET_CMD_E, at_cmd, AT_DIR_WRITE, write_data, normal_rsp_msg_handler))
	{
		set_rsp_timer(RSP_TIMEOUT_5SEC);
	}

	return ret;
}
/*===========================================================================
FUNCTION bc95_lwm2m_set_data_get

DESCRIPTION
	Minor State
DEPENDENCIES


SIDE EFFECTS

===========================================================================*/
#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT)
bool bc95_lwm2m_set_data_get(int at_cmd, char* data)
{
	bool ret = false;
	uint8_t modem_argc = 0;
	char **argv;
	char buffer[128] = {0,}; // "PE95","864898064587381","01222991303","942932","PEN95-01"

	if(at_cmd != MODEM_CMD_BC95_QLWMBSPS)
	{
		modem_resp_parsing(":,\r\n", data, &modem_argc, &argv, NULL, 0);	
	}

	switch(at_cmd)
	{
		case MODEM_CMD_BC95_CIMI:
		{
			if(modem_argc >=1)
			{
				safe_strncpy(si.cimi,argv[0]);
				if(si.cimi[5] == '1')
				{
					ret = true;
				}
			}
		}
		break;
		case MODEM_CMD_BC95_NCCID:
		{
			if(modem_argc >=1)
			{
				safe_strncpy(si.nccid,argv[1]);
				ret = true;
			}
		}
		break;
		case MODEM_CMD_BC95_CGSN:
		{
			if(modem_argc >=1)
			{
				safe_strncpy(si.imei,argv[1]);
				ret = true;
			}
		}
		break;
		case MODEM_CMD_BC95_QGMR:
		{
			/* BC95GVBAR02A01_LGU_BETA0520 중에 BC95글자만 확인하고 OK처리 */
			for(uint8_t idx = 0; idx < modem_argc; idx++)
			{
				if (strstr(argv[idx], "BC95") == 0)
				{
					ret = true;
				}
			}
		}
		break;
		case MODEM_CMD_BC95_QLWSERVERIP:
		{
			/* 
				+QLWSERVERIP:BS,106.103.233.155,5783 << 이게 있으면 정상
				+QLWSERVERIP:LWM2M,106.103.233.155,5783
			 */
			si_info_var_type si_info = {0,};
			get_si_info_var(&si_info);
			for(uint8_t idx = 0; idx < modem_argc; idx++)
			{
				if (strstr(argv[idx],"BS"))
				{
					uint8_t error = 0;
					if(strstr(argv[idx+1],si_info.lg.lwm2m.host))
					{
					}
					else
					{
						error++;
					}
					if(strstr(argv[idx+2],si_info.lg.lwm2m.port))
					{
					}
					else
					{
						error++;
					}

					if(error == 0)
					{
						/* 정상적으로 설정되어 있음. */
						ret = true;
					}
					else
					{
						/* 설정되어 있지 않음. */
						ret = false;
					}
					break;
				}
			}			

			if(ret == false)
			{
				/* BS,106.103.233.155,5783 */
				snprintf(buffer,sizeof(buffer),"BS,%s,%s",(char*)si_info.lg.lwm2m.host, (char*)si_info.lg.lwm2m.port);
			}
		}
		break;
		case MODEM_CMD_BC95_QLWEPNS:
		{
			/* +QLWEPNS: ASN_CSE-D-dbf3a5dbbc-PE95 */
			/* PE95가 있는지 탐색, 있으면 정상 */
			for(uint8_t idx = 0; idx < modem_argc; idx++)
			{
				if (strstr(argv[idx], "PE95"))
				{
					ret = true;
				}
			}			
			
			if(ret == false)
			{
				snprintf(buffer,sizeof(buffer),"0,\"%s\"",si_info.lg.service_code);
			}				
		}
		break;
		case MODEM_CMD_BC95_QLWMBSPS:
		{
			si_info_var_type si_info={0,};
			get_si_info_var(&si_info);
			/* +QLWMBSPS: "PE95","864898064587381","01222991303","942932","PEN95-01" */
			char ctn[16]={0,};
			char usim_num[32]={0,}; // ICCID의 마지막 6자리 입력
			/* CTN */
			ctn[0] = '0';
			copy_last_n_chars((ctn + 1), (sizeof(ctn) - 1), si.cimi, 10);
			/* 유심번호 6자리 */
			copy_last_n_chars(usim_num, sizeof(usim_num), si.nccid, 6);

			/* 최종데이터 */
			/* AT+QLWMBSPS="PE95","864898064587381","01222991303","942932","PEN95-01" */
			snprintf(buffer,sizeof(buffer),"\"%s\",\"%s\",\"%s\",\"%s\",\"%s\"",si_info.lg.service_code, si.imei, ctn, usim_num, si_info.lg.device_name);
			char *found = strstr(data, buffer);

			if(found)
			{
				ret= true;
			}
			else
			{
				snprintf(buffer,sizeof(buffer),"%s,%s,%s,%s,%s",si_info.lg.service_code, si.imei, ctn, usim_num, si_info.lg.device_name);
				ret = false;
			}
		}
		break;
		case MODEM_CMD_BC95_QBOOTSTRAPHOLDOFF:
		{
			/* +QBOOTSTRAPHOLDOFF:0 */
			for(uint8_t idx = 0; idx < modem_argc; idx++)
			{
				if (strstr(argv[idx], "+QBOOTSTRAPHOLDOFF"))
				{
					if(argv[idx+1][0] == '0')
					{
						ret = true;
					}
					else
					{
						buffer[0] = '0';
						ret = false;
					}
				}
			}			
		}
		break;
		case MODEM_CMD_BC95_QREGSWT:
		{
			/* +QREGSWT:1 */
			for(uint8_t idx = 0; idx < modem_argc; idx++)
			{
				if (strstr(argv[idx], "+QREGSWT"))
				{
					if(argv[idx+1][0] == '1')
					{
						ret = true;
					}
					else
					{
						buffer[0] = '1';
						ret = false;
					}					
				}
			}			
		}
		break;	
		case MODEM_CMD_BC95_NRB:
		{
			ret = true;
		}
		break;							
		default:
		break;										
	}

	/* 데이터확인에 실패했을 경우 설정 시작 */
	if(ret == false)
	{
		osDelay(500); // 대기시간을 가진다음 전송 시작
		bc95_lwm2m_set_data(at_cmd, buffer);
	}
	return ret;
}
#endif

/*===========================================================================

                        Shared Func.

===========================================================================*/
/*===========================================================================
FUNCTION psm_mode_set

DESCRIPTION
	// 0 : 끄기, 1: 켜기
DEPENDENCIES


SIDE EFFECTS

===========================================================================*/
void psm_mode_set(uint8_t on)
{
	set_psm_mode = on;
}
/*===========================================================================
FUNCTION nwstate_startup

DESCRIPTION
	Minor State
DEPENDENCIES


SIDE EFFECTS

===========================================================================*/
nw_maj_type nwstate_startup(void)
{
	//int net_event;
	ret_state = NW_NOSTATE_S;      //don't assume a return state
	new_state = state;
#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT)
	while (new_state != NONE_S)
	{
		//net_event = net.event;
		state = new_state;
		new_state = NONE_S;
		switch (state)
		{
			//######################################################
			case ENTER_S:
			//######################################################
			{
				// DBG_PRINT(TT_C_BLACK,"ENTER_S");
				network_idle_timer_set(NETWORK_IDLE_TIMER_TIMEOUT_MS);
				network_wakeup();
				/* 전원을 올리는 부분이 있어야 함. */
				power_on_next_evt_check(net.event);
				network_state_timer_stop();	// set_rsp_timer & set_rsp_timer stop
				/* 사용하는 변수 초기화 */
				setting_idx = 0;
			}
				break;
			//######################################################
			case POWER_ON_S:
			//######################################################
			{
				// DBG_PRINT(TT_C_BLACK,"POWER_ON_S:%d",(int)net.event);
				/* 모뎀 ON  */
				switch(net.event)
				{	
				//******************************************************************
					case NETWORK_POWER_OFF_F:	// All state must process this cmd!!
					case NETWORK_POWER_RESET_F:
				//******************************************************************						
					{
						ret_state = NW_OFF_S;
						state = EXIT_S;
						net.event = NETWORK_NONE_F;						
					}
						break;					
					case NETWORK_SET_CMD_E:
					{
						if( send_at_cmd(NETWORK_SET_CMD_E, MODEM_CMD_BC95_AT,AT_DIR_NORMAL,NULL,normal_rsp_msg_handler) )
						{
							set_rsp_timer(RSP_TIMEOUT_2SEC);
						}
						else
						{
							new_state = MODEM_RESET_S;
							net.event = NETWORK_RESET_MODEM_E;
							reset_type = MODULE_HW_RST;
							set_rsp_timer(RSP_TIMEOUT_2SEC);
						}						
					}
						break;
					case NETWORK_CMD_PROCESS_OK_E:
					{
						/* AT의 응답 값이 확인되어 network init 상태 확인 */
						system_init_check_set(SYSINIT_NETWORK, true);
						new_state = PIN_CHECK_S;
						net.event = NETWORK_SET_CMD_E;

						network_state_timer_stop();
						retry = 0;		
						reset_retry_cnt = 0;				
					}
					break;
					case NETWORK_CMD_PROCESS_NOTOK_E:
						/* 실패 */
						if(retry < NETWORK_POWER_ON_RETRY_COUNT_MAX)
						{
//							DBG_PRINT(TT_C_RED,"NETWORK_CMD_PROCESS_NOTOK_E:%d",(int)retry);
							// osDelay(2000);
							retry++;
							new_state = POWER_ON_S;
							net.event = NETWORK_SET_CMD_E;
						}
						else
						{
							// DBG_PRINT(TT_C_RED,"NETWORK_CMD_PROCESS_NOTOK_E, ERROR MAX");
							network_modem_reset_flag_set(true);
							retry = 0;
							response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX,NETWORK_POWER_ON_F, NETWORK_PROCESS_FAIL);
							new_state = POWER_ON_S;
							net.event = NETWORK_POWER_OFF_F;
						}						
						break;
					case NETWORK_CMD_RSP_TIMEOUT_E:
					{
						if(retry < NETWORK_POWER_ON_RETRY_COUNT_MAX)
						{
							// DBG_PRINT(TT_C_RED,"NETWORK_CMD_RSP_TIMEOUT_E:%d",(int)retry);
							retry++;
							new_state = POWER_ON_S;
							net.event = NETWORK_SET_CMD_E;
						}
						else
						{
							// DBG_PRINT(TT_C_RED,"NETWORK_CMD_RSP_TIMEOUT MAX");
							retry = 0;
							network_modem_reset_flag_set(true);
							new_state = POWER_ON_S;
							net.event = NETWORK_POWER_OFF_F;
						}						
					}
						break;
					default:
					break;
				}		
			}
			break;
			//######################################################
			case PIN_CHECK_S:
			//######################################################
			{
				/* 모뎀 ON  */
				switch(net.event)
				{	
				//******************************************************************
					case NETWORK_POWER_OFF_F:	// All state must process this cmd!!
					case NETWORK_POWER_RESET_F:
				//******************************************************************						
					{
						ret_state = NW_OFF_S;
						state = EXIT_S;
						net.event = NETWORK_NONE_F;						
					}
						break;					
					case NETWORK_SET_CMD_E:
					{
						if( send_at_cmd(NETWORK_SET_CMD_E, MODEM_CMD_BC95_CPIN,AT_DIR_READ,NULL,normal_rsp_msg_handler) )
						{
							set_rsp_timer(RSP_TIMEOUT_2SEC);
						}
					}
						break;
					case NETWORK_CMD_PROCESS_OK_E:
					{
						/* 다음 스테이트 체크  */
						module_pin_type pin_state = bc95_cpin_check_process((char*)net.at_buff);
						// UART_PRINT("PIN_CHECK_S:%d\r\n",(int)pin_state);
						if(pin_state == MODULE_PIN_READY)
						{
							/* PIN 비활성화 상태 */
							power_on_next_state_check();
						}
						else if(pin_state == MODULE_PIN_SIMPIN)
						{
							/* PIN 확인하는 곳으로 이동 */
							new_state = PIN_INPUT_S;
							net.event = NETWORK_SET_CMD_E;
						}
						else if((pin_state == MODULE_PIN_PUK) || (pin_state == MODULE_PIN_PUK_BLOCKED))
						{
							/* PUK 상태 */

							/* PUK 상태 메시지 전달 */

							/* 시나리오 강제 종료 */
							network_modem_reset_flag_set(true);
							/* detach 시도함 */
							new_state = CFUN_S;
							net.event = NETWORK_SET_CMD_E;
							// new_state = PIN_CHECK_S;
							// net.event = NETWORK_POWER_OFF_F;
							// reset_type = MODULE_SW_RST;
						}
						else
						{
							/* 파싱이 잘못되어 다시 재시도 */
							new_state = PIN_CHECK_S;
							net.event = NETWORK_CMD_PROCESS_NOTOK_E;							
						}

						/* 재시도 할 때 retry값 초기화 못하도록 함 */
						if(pin_state != MODULE_PIN_NONE)
						{
							retry = 0;		
						}
						network_state_timer_stop();
					}
					break;
					case NETWORK_CMD_PROCESS_NOTOK_E:
						/* 실패 */
						osDelay(1000);
						if(retry < NETWORK_AT_RETRY_COUNT_MAX)
						{
							retry++;
							new_state = PIN_CHECK_S;
							net.event = NETWORK_SET_CMD_E;
						}
						else
						{
							network_modem_reset_flag_set(true);
							retry = 0;
							response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX,NETWORK_POWER_ON_F, NETWORK_PROCESS_FAIL);
							new_state = PIN_CHECK_S;
							net.event = NETWORK_POWER_OFF_F;
						}						
						break;
					case NETWORK_CMD_RSP_TIMEOUT_E:
					{
						if(retry < NETWORK_AT_RETRY_COUNT_MAX)
						{
							retry++;
							new_state = PIN_CHECK_S;
							net.event = NETWORK_SET_CMD_E;
						}
						else
						{
							retry = 0;
							network_modem_reset_flag_set(true);
							new_state = PIN_CHECK_S;
							net.event = NETWORK_POWER_OFF_F;
						}						
					}
						break;
					default:
					break;
				}		
			}
			break;	
			//######################################################
			case PIN_INPUT_S:
			//######################################################
			{
				/* 모뎀 ON  */
				switch(net.event)
				{	
				//******************************************************************
					case NETWORK_POWER_OFF_F:	// All state must process this cmd!!
					case NETWORK_POWER_RESET_F:
				//******************************************************************						
					{
						ret_state = NW_OFF_S;
						state = EXIT_S;
						net.event = NETWORK_NONE_F;						
					}
						break;					
					case NETWORK_SET_CMD_E:
					{
						si_info_var_type get_si = {0,};
						get_si_info_var(&get_si);						
						char attach_msg[32] = {0,};

						/* AT+NPIN=0,0001 */
						snprintf(attach_msg,32,"0,%s",get_si.lg.pin_number);
						if( send_at_cmd(NETWORK_SET_CMD_E, MODEM_CMD_BC95_NPIN, AT_DIR_WRITE,attach_msg,normal_rsp_msg_handler) )
						{
							set_rsp_timer(RSP_TIMEOUT_2SEC);
						}
					}
						break;
					case NETWORK_CMD_PROCESS_OK_E:
					{
						/* 다음 스테이트 체크  */
						pin_check_process_res_def status = bc95_npin_check_process((char*)net.at_buff, NULL);
						
						if((status == PIN_CP_RES_OK))
						{
							/* 다음 스테이트로 이동 */
							retry = 0;
							power_on_next_state_check();
						}
						else if((status == PIN_CP_RES_ERR))
						{
							/* 패스워드 길이가 짧거나 길경우 */
						}
						else if((status == PIN_CP_RES_NONE))
						{
							/* 파싱이 잘못되어 다시 재시도 */
							new_state = PIN_CHECK_S;
							net.event = NETWORK_CMD_PROCESS_NOTOK_E;							
						}						
						else
						{
							/* 패스워드가 틀리거나, 락이 걸렸을 경우 */
							response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX,NETWORK_POWER_ON_F, NETWORK_PROCESS_FAIL);
							new_state = PIN_CHECK_S;
							net.event = NETWORK_POWER_OFF_F;						
						}

						if(status != PIN_CP_RES_NONE)
						{
							retry = 0;
						}
						network_state_timer_stop();
					}
					break;
					case NETWORK_CMD_PROCESS_NOTOK_E:
						/* 실패 */
						if(retry < NETWORK_AT_RETRY_COUNT_MAX)
						{
							retry++;
							new_state = PIN_CHECK_S;
							net.event = NETWORK_SET_CMD_E;
						}
						else
						{
							network_modem_reset_flag_set(true);
							retry = 0;
							response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX,NETWORK_POWER_ON_F, NETWORK_PROCESS_FAIL);
							new_state = PIN_CHECK_S;
							net.event = NETWORK_POWER_OFF_F;
						}						
						break;
					case NETWORK_CMD_RSP_TIMEOUT_E:
					{
						if(retry < NETWORK_AT_RETRY_COUNT_MAX)
						{
							retry++;
							new_state = PIN_CHECK_S;
							net.event = NETWORK_SET_CMD_E;
						}
						else
						{
							retry = 0;
							network_modem_reset_flag_set(true);
							new_state = PIN_CHECK_S;
							net.event = NETWORK_POWER_OFF_F;
						}						
					}
						break;
					default:
					break;
				}		
			}
			break;					
			//######################################################
			case DEFAULT_SET:
			//######################################################
			{
				/* 모뎀 ON  */
				switch(net.event)
				{	
				//******************************************************************
					case NETWORK_POWER_OFF_F:	// All state must process this cmd!!
					{
						ret_state = NW_OFF_S;
						state = EXIT_S;
						net.event = NETWORK_NONE_F;						
					}
					break;
					case NETWORK_POWER_RESET_F:
				//******************************************************************						
						new_state = EXIT_S;
						break;					
					case NETWORK_SET_CMD_E:
					{
						memset(net.at_buff,0,sizeof(net.at_buff));
						if (send_at_cmd(NETWORK_SET_CMD_E, bc95_default_set[setting_idx].at_cmd,  bc95_default_set[setting_idx].dir, (char*)bc95_default_set[setting_idx].attach_msg, normal_rsp_msg_handler))
						{
							set_rsp_timer(RSP_TIMEOUT_10SEC);
						}
					}
						break;
					case NETWORK_CMD_PROCESS_OK_E:
					{
						bool status = false;
						status = bc95_default_set_data_get(bc95_default_set[setting_idx].at_cmd, (char*)net.at_buff);
						if(status) 
						{
							setting_idx++;
							if(setting_idx < DEFAULT_SET_SIZE_MAX)
							{
								retry = 0;
								new_state = DEFAULT_SET;
								net.event = NETWORK_SET_CMD_E; 
							}
							else
							{
								net.module_default_init = true;
								system_init_check_set(SYSINIT_NETWORK, true);
								setting_idx = 0;
								new_state = MODEM_RESET_S;
								net.event = NETWORK_RESET_MODEM_E;
								reset_type = MODULE_SW_RST;
							}
							network_state_timer_stop();
						}
						else
						{
							/* wait timeout */
						}
					}
					break;
					case NETWORK_CMD_PROCESS_NOTOK_E:
					{
						if(bc95_default_set[setting_idx].at_cmd == MODEM_CMD_BC95_CIMI)
						{
							MainTask_led_status_ctrl_messageput(MLSC_NET_OTA_USIM_ERROR_F);
						}
						osDelay(1000);// ERROR 발생하고나서 바로 명령어 전송하면 또 에러가 발생하게 되니까 좀 쉬었다가 전송하도록 처리
					}
					case NETWORK_CMD_RSP_TIMEOUT_E:
					{
						if(retry < NETWORK_RETRY_COUNT_MAX)
						{
							retry++;
							new_state = DEFAULT_SET;
							net.event = NETWORK_SET_CMD_E;
						}
						else
						{
							response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX, NETWORK_POWER_ON_F, NETWORK_PROCESS_FAIL);
							osDelay(100);
							setting_idx = 0;
							retry = 0;
							new_state = DEFAULT_SET;
							net.event = NETWORK_POWER_OFF_F;
						}					
					}
						break;
					default:
					break;
				}		
			}
			break;
			//######################################################
			case LWM2M_SET:
			//######################################################
			{
				/* 모뎀 ON  */
				switch(net.event)
				{	
					case NETWORK_POWER_OFF_F:	// All state must process this cmd!!
					{
						ret_state = NW_OFF_S;
						state = EXIT_S;
						net.event = NETWORK_NONE_F;						
					}
					break;
				//******************************************************************
					case NETWORK_POWER_RESET_F:
				//******************************************************************						
						new_state = EXIT_S;
						break;					
					case NETWORK_SET_CMD_E:
					{
						memset(net.at_buff,0,sizeof(net.at_buff));
						/* 해당 커맨드에 맞는 write값 설정하는 함수 추가 -> ptr에 주소 지정하도록 함 */
						if (send_at_cmd(NETWORK_SET_CMD_E, bc95_lwm2m_set[setting_idx].at_cmd,  bc95_lwm2m_set[setting_idx].dir, (char*)bc95_lwm2m_set[setting_idx].attach_msg, normal_rsp_msg_handler))
						{
							set_rsp_timer(RSP_TIMEOUT_5SEC);
						}
					}
						break;
					case NETWORK_CMD_PROCESS_OK_E:
					{
						static uint8_t block_check;
						bool normal = false;
						/* 응답 값이 오게되면 설정 된 값이 맞는 지 비교*/
						normal = bc95_lwm2m_set_data_get(bc95_lwm2m_set[setting_idx].at_cmd, (char*)net.at_buff);
						if(normal)
						{
							/* 맞으면 다음 커맨드 준비 */
							setting_idx++;
							block_check = 0;
						}
						/* SW리셋까지 다 끝났을 경우, 정상적으로 끝나게되면 펌웨어 업데이트가 처리할 수 있도록 기다림 */
						if(setting_idx < LWM2M_SET_SIZE_MAX)
						{
							if(block_check)
							{
								block_check = 0;
								response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX, NETWORK_POWER_ON_F, NETWORK_PROCESS_FAIL);
								setting_idx = 0;
								retry = 0;
								new_state = LWM2M_SET;
								net.event = NETWORK_POWER_OFF_F;
							}
							else
							{
								if(normal == false)
								{
									block_check++;
								}
								retry = 0;
								new_state = LWM2M_SET;
								net.event = NETWORK_SET_CMD_E; 
							}
						}
						else
						{
							block_check = 0;
							setting_idx = 0;
							new_state = LWM2M_CHECK;
							net.event = NETWORK_SET_CMD_E;
						}

						network_state_timer_stop();
					}
					break;
					case NETWORK_CMD_PROCESS_NOTOK_E:
					{
						osDelay(1000);// ERROR 발생하고나서 바로 명령어 전송하면 또 에러가 발생하게 되니까 좀 쉬었다가 전송하도록 처리 		
						/*  LWM2M 관련 커맨드 설정값이 없을 떄 읽으면 "ERROR" 발생하기에 따로 처리 해야 하며, 일단 정상처리로 만들어서 설정 할 수 있는 기능을 수행하도록 함.*/
						new_state = LWM2M_SET;
						net.event = NETWORK_CMD_PROCESS_OK_E;
						if(retry < NETWORK_RETRY_COUNT_MAX)
						{
							/* retry 값이 오버만 안되면 여기서 break */
							retry++;
						}
					}
					break;
					case NETWORK_CMD_RSP_TIMEOUT_E:
					{
						if(retry < NETWORK_RETRY_COUNT_MAX)
						{
							retry++;
							new_state = LWM2M_SET;
							net.event = NETWORK_SET_CMD_E;
						}
						else
						{
							response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX, NETWORK_POWER_ON_F, NETWORK_PROCESS_FAIL);
							setting_idx = 0;
							retry = 0;
							new_state = LWM2M_SET;
							net.event = NETWORK_POWER_OFF_F;
						}					
					}
						break;
					default:
					break;
				}		
			}
			break;					
			//######################################################
			case MODEM_RESET_S:
			//######################################################
			{
				/* SW reset or HW reset 실행 */
				switch(net.event)
				{	
					case NETWORK_POWER_OFF_F:	// All state must process this cmd!!
					{
						ret_state = NW_OFF_S;
						state = EXIT_S;
						net.event = NETWORK_NONE_F;						
					}
					break;
				//******************************************************************
					case NETWORK_POWER_RESET_F:
				//******************************************************************						
						new_state = EXIT_S;
						break;					
					case NETWORK_RESET_MODEM_E:
					{
						// EVT_PRINT("MODEM_RESET_S: %s",reset_type ? "HW RST":"SW RST");
						EVT_PRINT("MODEM_RESET_S: %s\n", 
						(reset_type == MODULE_SW_RST) ? "SW RST" : 
						(reset_type == MODULE_HW_RST) ? "HW RST" : 
						(reset_type == MODULE_SW_HW_RST) ? "SW and HW RST" : 
						"No RST");

						if(reset_type == MODULE_HW_RST)
						{
							network_modem_rst();
							// network_goto_sleep();
							osDelay(1000);
							network_uart_init();
							net.reset_check = true;
							new_state = PIN_CHECK_S;
							net.event = NETWORK_SET_CMD_E; 
						}
						else // MODULE_SW_RST or MODULE_SW_HW_RST
						{
							if( send_at_cmd(NETWORK_RESET_MODEM_E, MODEM_CMD_BC95_NRB,AT_DIR_NORMAL,NULL,normal_rsp_msg_handler) )
							{
								set_rsp_timer(RSP_TIMEOUT_5SEC);
							}
							else
							{
								// DBG_PRINT(TT_C_BLACK,"UART ERROR");
								set_rsp_timer(RSP_TIMEOUT_1SEC);
							}
						}
						break;
					}
					case NETWORK_CMD_PROCESS_OK_E:
					{
						if(reset_type == MODULE_SW_HW_RST)
						{
							/* 하드웨어 리셋 시작 */
							reset_type = MODULE_HW_RST;

							new_state = MODEM_RESET_S;
							net.event = NETWORK_RESET_MODEM_E;
						}
						else
						{
							net.reset_check = true;
							new_state = PIN_CHECK_S;
							net.event = NETWORK_SET_CMD_E; 
						}
						retry = 0 ;
					}
						break;
					case NETWORK_CMD_PROCESS_NOTOK_E:
					case NETWORK_CMD_RSP_TIMEOUT_E:
					{
						/* 실패 */
						response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX, NETWORK_POWER_ON_F, NETWORK_PROCESS_FAIL);
						new_state = MODEM_RESET_S;
						net.event = NETWORK_POWER_OFF_F;
						break;
					}	
					default:
					break;
				}
			}
				break;
			//######################################################
			case CPSMS_RD_S:
			//######################################################
			{
				/* 모뎀 ON  */
				switch(net.event)
				{	
				//******************************************************************
					case NETWORK_POWER_OFF_F:	// All state must process this cmd!!
					case NETWORK_POWER_RESET_F:
				//******************************************************************						
					{
						ret_state = NW_OFF_S;
						state = EXIT_S;
						net.event = NETWORK_NONE_F;						
					}
						break;					
					case NETWORK_SET_CMD_E:
					{
						/* AT+CPSMS? */
						if (send_at_cmd(NETWORK_SET_CMD_E, MODEM_CMD_BC95_CPSMS, AT_DIR_READ, NULL, normal_rsp_msg_handler))
						{
							set_rsp_timer(RSP_TIMEOUT_2SEC);
						}	
					}
						break;
					case NETWORK_CMD_PROCESS_OK_E:
					{
						uint8_t modem_argc = 0;
						char **argv;
						uint8_t mode = 0;
						uint8_t Req_periodic;
						uint8_t Req_active_time;
						//net.at_buff// +CPSMS:0,,,01000001,00000101
						modem_resp_parsing(":,\r\n", (char*)net.at_buff, &modem_argc, &argv, NULL, 0);
						if(modem_argc >= 5)
						{
							mode = (uint8_t)(argv[1][0] - '0');
							Req_periodic = binaryStringToByte(argv[2]);
							Req_active_time = binaryStringToByte(argv[3]);
							UNUSED(Req_periodic);
							UNUSED(Req_active_time);
							// DBG_PRINT(TT_C_BLACK,"mode:%d, req_periodic:%d, req_active_time:%d",mode,Req_periodic,Req_active_time);

							// if(mode == 1) // set_psm_mode
							if(mode == set_psm_mode)
							{
								LGUPLUS_TEST_PRINT("%s",set_psm_mode ? "Already PSM on" : "Already PSM off");
								MainTask_common_messageput(MAIN_LGUPLUS_QUALITYREPORT_SEND_F);
								MainTask_led_status_ctrl_messageput(MLSC_NET_ATTACH_TRY_F); 
								new_state = BOOT_CHECK_S;
								net.event = NETWORK_WAIT_MSG_E; 
								net.module_init = true;
							}
							else
							{
								new_state = CPSMS_WR_S;
								net.event = NETWORK_SET_CMD_E; 
							}
						}
						else
						{
							new_state = CPSMS_RD_S;
							net.event = NETWORK_CMD_PROCESS_NOTOK_E;
						}
					}
					break;
					case NETWORK_CMD_PROCESS_NOTOK_E:
					case NETWORK_CMD_RSP_TIMEOUT_E:
					{
						if(retry < NETWORK_RETRY_COUNT_MAX)
						{
							retry++;
							new_state = CPSMS_RD_S;
							net.event = NETWORK_SET_CMD_E;
						}
						else
						{
							response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX, NETWORK_POWER_ON_F, NETWORK_PROCESS_FAIL);
							retry = 0;
							new_state = CPSMS_RD_S;
							net.event = NETWORK_POWER_OFF_F;
						}
					}
						break;
					default:
					break;
				}		
			}
			break;			
			//######################################################
			case CPSMS_WR_S:
			//######################################################
			{
				/* 모뎀 ON  */
				switch(net.event)
				{	
				//******************************************************************
					case NETWORK_POWER_OFF_F:	// All state must process this cmd!!
					case NETWORK_POWER_RESET_F:
				//******************************************************************						
					{
						ret_state = NW_OFF_S;
						state = EXIT_S;
						net.event = NETWORK_NONE_F;						
					}
						break;						
					case NETWORK_SET_CMD_E:
					{
						/* AT+CPSMS=1,,,01000001,00000101\r\n 
						- 01000001: 10시간 간격으로 주기적인 TAU요청
						- 00000101: 10초동안 깨어있음.
						*/
						char attach[32]={0,};
						snprintf(attach,32,"%s",set_psm_mode ? "1,,,01000001,00000101":"0"); // PSM은 10시간짜리 대기
						if (send_at_cmd(NETWORK_SET_CMD_E, MODEM_CMD_BC95_CPSMS, AT_DIR_WRITE, attach, normal_rsp_msg_handler))
						{
							set_rsp_timer(RSP_TIMEOUT_2SEC);
						}							
					}
						break;
					case NETWORK_CMD_PROCESS_OK_E:
					{
						LGUPLUS_TEST_PRINT("Init completed");
						MainTask_common_messageput(MAIN_LGUPLUS_QUALITYREPORT_SEND_F);
						net.module_init = true;
						reset_type = MODULE_SW_RST;
						new_state = MODEM_RESET_S;
						net.event = NETWORK_RESET_MODEM_E;
					}
					break;
					case NETWORK_CMD_PROCESS_NOTOK_E:
					case NETWORK_CMD_RSP_TIMEOUT_E:
					{
						if(retry < NETWORK_RETRY_COUNT_MAX)
						{
							retry++;
							new_state = CPSMS_WR_S;
							net.event = NETWORK_SET_CMD_E;
						}
						else
						{
							response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX, NETWORK_POWER_ON_F, NETWORK_PROCESS_FAIL);
							retry = 0;
							new_state = CPSMS_WR_S;
							net.event = NETWORK_POWER_OFF_F;
						}
					}
						break;
					default:
					break;
				}		
			}
			break;						
			//######################################################
			case BOOT_CHECK_S:
			//######################################################
				// DBG_PRINT(TT_C_BLACK,"BOOT_CHECK_S:%d,recv:%s",net.event,net.at_buff);
				// NET_PRINT(TT_C_BLACK,"BOOT_CHECK_S:%d,recv:%s",net.event, net.at_buff);
				switch (net.event)
				{
				//******************************************************************
					case NETWORK_POWER_OFF_F:	// All state must process this cmd!!
					{
						ret_state = NW_OFF_S;
						state = EXIT_S;
						net.event = NETWORK_NONE_F;						
					}
						break;	
					case NETWORK_POWER_RESET_F:
				//******************************************************************						
						new_state = EXIT_S;
						break;
					case NETWORK_WAIT_MSG_E:
					{
						/* Attach 시도 후 60초 이내 정상완료 되지 않을 경우 SWreset (3회) 진행 */

						memset(net.at_buff,0,MODEM_AT_SENDBUFF_MAX);
						/* BOOT_CHECK는 일정시간마다 상태값을 읽어오는 기능이기에 Timer에 의해서 동작함. */
						osDelay(10);// 이부분은 타이머가 response callback을 NULL로 먼저 초기화시키기위해서 우선권을 전달 함.
						if( send_at_cmd(NETWORK_WAIT_MSG_E, MODEM_CMD_BC95_CEREG,AT_DIR_READ,NULL,normal_rsp_msg_handler) )
						{
							set_rsp_timer(RSP_TIMEOUT_2SEC);
						}
						else
						{
							reset_type = MODULE_HW_RST;
							new_state = MODEM_RESET_S;
							net.event = NETWORK_RESET_MODEM_E;
							set_rsp_timer(RSP_TIMEOUT_1SEC);
						}
					}
						break;
					case NETWORK_CMD_PROCESS_OK_E:
					{
						char* ptr = NULL;
						uint8_t modem_argc = 0;
						char **argv;
						uint8_t n = 0;
						uint8_t stat = 0;
						uint32_t reject_cause = 0;
						UNUSED(n);
						// NET_PRINT(TT_C_GREEN,"BOOT_CHECK_S_OK:%d,recv:%s",net.event, net.at_buff);
						if ((ptr = nextptr_strstr(net.at_buff, BC95_CEREG)) != NULL)
						{	
							modem_resp_parsing(":,\r\n", (char*)ptr, &modem_argc, &argv, NULL, 0);		
							if(modem_argc >=3)
							{
								n = (uint8_t)(argv[0][0] - '0');
								stat = (uint8_t)(argv[1][0] - '0');
								if(argv[6] != NULL)
								{
									reject_cause = strtol(argv[6], NULL, 10);
								}
							}
						}

						/* 망상태 처리 부분 */
						if(stat == 1)
						{
							MainTask_led_status_ctrl_messageput(MLSC_NET_ATTACH_COMPLETE_F); 
							EVT_PRINT("Registered, home network");
							network_state_timer_stop();
							retry = 0;
							reset_retry_cnt = 0;
							if(net.module_init == true)
							{
								new_state = ECHO_OFF_S;
								net.event = NETWORK_SET_CMD_E;
							}
							else
							{
								new_state = CPSMS_RD_S;
								net.event = NETWORK_SET_CMD_E;
							}
							net.usim_Termination = false;
							net.usim_suspension = false;
						}
						else if(stat == 3) // 
						{
							EVT_PRINT("Registration denied");
						}
						else if(stat == 0)
						{
							/* Not registered */
							/* 전원 OFF */
							EVT_PRINT("%s",net.detach_evt ? "Nework detach Success":"Not registered");
						}
						else
						{
							/* skip, wait timeout cb */
						}

						/* reject_cause 처리 부분 */
						if((reject_cause == 2) || (reject_cause == 3) || (reject_cause == 8)|| (reject_cause == 26)) // 2: 해지, 3: 블랙리스트 유심, 8: 주변에 적합한 셀이 없음.
						{
							/* 서비스 해지 상태 */
							net.usim_Termination = true;
							MainTask_led_status_ctrl_messageput(MLSC_NET_CONN_FAIL_F);
							/* 안테나 사용 OFF */
							new_state = CFUN_S;
							net.event = NETWORK_SET_CMD_E;
							retry = 0;
							reset_retry_cnt = 0;
						}
						else if(reject_cause == 17)//Non-EPS 인증이 허용되지 않음.
						{
							/* 12분간 attach 시도하기 위해서 스킵함. */
						}
						else if(reject_cause == 19) // 일시정지
						{
							/* 일시정지 상태 */
							net.usim_suspension = true;
							MainTask_led_status_ctrl_messageput(MLSC_NET_CONN_FAIL_F);
							/* 안테나 사용 OFF */
							new_state = CFUN_S;
							net.event = NETWORK_SET_CMD_E;
							retry = 0;
							reset_retry_cnt = 0;
						}
						// else if(reject_cause == 22)
						// {
						// 	/* 일시정지 상태 */
						// 	net.usim_suspension = true;
						// 	/* 안테나 사용 OFF */
						// 	new_state = CFUN_S;
						// 	net.event = NETWORK_SET_CMD_E;
						// 	retry = 0;
						// 	reset_retry_cnt = 0;
						// }						
						else
						{
							/* skip */
						}
						break;
					}
					case NETWORK_CMD_PROCESS_NOTOK_E:
						/* timeout 걸리게 skip 함 */
						break;
					case NETWORK_CMD_RSP_TIMEOUT_E:
					{
						bool power_off = false;
						/* 실패 */
						if(retry < attach_retry_max) // 2 * 30 == 60sec
						{
							retry++;
							new_state = BOOT_CHECK_S;
							net.event = NETWORK_WAIT_MSG_E; 
							response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX,NETWORK_POWER_ON_F, NETWORK_PROCESS_WAIT);
						}
						else
						{
							if(reset_retry_cnt < NETWORK_ATTACH_SW_RESET_CNT_MAX)
							{
								retry = 0;
								reset_retry_cnt++;
								response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX,NETWORK_POWER_ON_F, NETWORK_PROCESS_WAIT);
								if(reset_retry_cnt < NETWORK_ATTACH_SW_RESET_CNT_MAX )
								{
									reset_type = MODULE_SW_RST;
									attach_retry_max = NETWORK_SW_ATTACH_RETRY_COUNT_MAX; // 60초 기다림
								}
								else
								{
									reset_type = MODULE_HW_RST;
									attach_retry_max = NETWORK_HW_ATTACH_RETRY_COUNT_MAX; // 120초 기다림
								}
								new_state = MODEM_RESET_S;
								net.event = NETWORK_RESET_MODEM_E;	
							}
							else
							{
								/* 실패할 경우에는 모뎀 리셋 시도 */
								power_off = true;
							}
						}
						/* 10분이상 통신하였을 경우 강제 종료 */
						if(Alarm_GetSec() >= (600))
						{
							/*  exception */
							uint32_t getsec = Alarm_GetSec();
							uint32_t old_getsec;
							osDelay(2000);
							old_getsec = Alarm_GetSec();

							if(getsec == old_getsec)
							{
								/* 오류가 발생한 것을 확인하여 강제 클리어  */
								AlarmTask_common_messageput(ALARM_1SEC_STOP_F);
							}
							else
							{
								power_off = true;
							}
						}

						/* power off */
						if(power_off)
						{
							network_modem_reset_flag_set(true);
							attach_retry_max = NETWORK_SW_ATTACH_RETRY_COUNT_MAX;
							retry = 0;
							reset_retry_cnt = 0;
							net.event = NETWORK_POWER_OFF_F;
							new_state = BOOT_CHECK_S;
							response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX,NETWORK_POWER_ON_F, NETWORK_PROCESS_FAIL);
							EVT_PRINT("Attach Fail, go to modem power off");
						}
						else
						{
							// DBG_PRINT(TT_C_RED,"re:%d reset_retry_cnt:%d", retry,reset_retry_cnt);
						}
					}
						break;
					default:
					break;
				}
				break;		
			//######################################################
			case CIMI_S:
			//######################################################
			{
				/* 안테나 OFF  */
				switch(net.event)
				{	
				//******************************************************************
					case NETWORK_POWER_OFF_F:	// All state must process this cmd!!
					case NETWORK_POWER_RESET_F:
				//******************************************************************						
					{
						ret_state = NW_OFF_S;
						state = EXIT_S;
						net.event = NETWORK_NONE_F;						
					}
						break;				
					case NETWORK_SET_CMD_E:
					{
						if (send_at_cmd(NETWORK_SET_CMD_E, MODEM_CMD_BC95_CIMI, AT_DIR_NORMAL, NULL, normal_rsp_msg_handler))
						{
							set_rsp_timer(RSP_TIMEOUT_10SEC);
						}
					}
						break;
					case NETWORK_CMD_PROCESS_OK_E:
					{
						uint8_t modem_argc = 0;
						char **argv;
						modem_resp_parsing(":,\r\n", (char*)net.at_buff, &modem_argc, &argv, NULL, 0);	

						if(strstr(si.cimi,argv[0]))
						{
							// 유심이 변경 된 것을 확인, 망접속 재시도 
							reset_type = MODULE_HW_RST;
							new_state = MODEM_RESET_S;
							net.event = NETWORK_RESET_MODEM_E;							
							safe_strncpy(si.cimi,argv[0]);
						}
						else
						{
							// 여전히 같다면 그냥 다시 시나리오 종료 
							response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX, NETWORK_POWER_ON_F, NETWORK_PROCESS_OK);
							retry = 0;
							new_state = CIMI_S;
							net.event = NETWORK_POWER_OFF_F;							
						}
						retry = 0;
					}
						break;
					case NETWORK_CMD_PROCESS_NOTOK_E:
					case NETWORK_CMD_RSP_TIMEOUT_E:
					{
						if(retry < NETWORK_RETRY_COUNT_MAX)
						{
							retry++;
							new_state = CIMI_S;
							net.event = NETWORK_SET_CMD_E;
						}
						else
						{
							response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX, NETWORK_POWER_ON_F, NETWORK_PROCESS_FAIL);
							retry = 0;
							new_state = CIMI_S;
							net.event = NETWORK_POWER_OFF_F;
						}
					}
						break;
					default:
					break;
				}		
			}
			break;					
			//######################################################
			case CFUN_S:
			//######################################################
			{
				/* 안테나 OFF  */
				switch(net.event)
				{	
				//******************************************************************
					case NETWORK_POWER_OFF_F:	// All state must process this cmd!!
					case NETWORK_POWER_RESET_F:
				//******************************************************************						
					{
						ret_state = NW_OFF_S;
						state = EXIT_S;
						net.event = NETWORK_NONE_F;						
					}
						break;				
					case NETWORK_SET_CMD_E:
					{
						if (send_at_cmd(NETWORK_SET_CMD_E, MODEM_CMD_BC95_CFUN, AT_DIR_WRITE, "0", normal_rsp_msg_handler))
						{
							set_rsp_timer(RSP_TIMEOUT_10SEC);
						}
					}
						break;
					case NETWORK_CMD_PROCESS_OK_E:
					{
						/* 시나리오 종료 */
						network_process_result result = NETWORK_PROCESS_FAIL;

						/* 해지 */
						if(net.usim_Termination == true)
						{
							result = NETWORK_PROCESS_TERMINATION;
						}

						/* 일시정지 */
						if(net.usim_suspension == true)
						{
							result = NETWORK_PROCESS_SUSPENSION;
						}
						/* 전원 OFF */
						if(net.detach_evt == true)
						{
							net.detach_evt = false;
							result = NETWORK_PROCESS_DETACH;
						}
						response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX, NETWORK_POWER_ON_F, result);
						new_state = CFUN_S;
						net.event = NETWORK_POWER_OFF_F;
						retry = 0;

					}
					break;
					case NETWORK_CMD_PROCESS_NOTOK_E:
					{
						osDelay(1000);// 너무 빠르게하면 에러발생함..
					}
					case NETWORK_CMD_RSP_TIMEOUT_E:
					{
						if(retry < NETWORK_RETRY_COUNT_MAX)
						{
							retry++;
							new_state = CFUN_S;
							net.event = NETWORK_SET_CMD_E;
						}
						else
						{
							response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX, NETWORK_POWER_ON_F, NETWORK_PROCESS_FAIL);
							retry = 0;
							new_state = CFUN_S;
							net.event = NETWORK_POWER_OFF_F;
						}
					}
						break;
					default:
					break;
				}		
			}
			break;							
			//######################################################
			case NETWORK_SET_S:
			//######################################################
			{
				/* 모뎀 ON  */
				switch(net.event)
				{	
				//******************************************************************
					case NETWORK_POWER_OFF_F:	// All state must process this cmd!!
					{
						ret_state = NW_OFF_S;
						state = EXIT_S;
						net.event = NETWORK_NONE_F;						
					}
						break;						
					case NETWORK_POWER_RESET_F:
				//******************************************************************						
						new_state = EXIT_S;
						break;					
					case NETWORK_SET_CMD_E:
					{
						/* AT+CEREG=1 */
						if (send_at_cmd(NETWORK_SET_CMD_E, MODEM_CMD_BC95_CEREG_SET, AT_DIR_WRITE, "3", normal_rsp_msg_handler))
						{
							set_rsp_timer(RSP_TIMEOUT_3SEC);
						}
						else
						{
							new_state = MODEM_RESET_S;
							net.event = NETWORK_RESET_MODEM_E;
							reset_type = MODULE_HW_RST;
							set_rsp_timer(RSP_TIMEOUT_1SEC);
						}
					}
						break;
					case NETWORK_CMD_PROCESS_OK_E:
					{
						/* cgreg setting이 성공적으로 되면 네트워크 상태 확인 하는 곳으로 감. */
						retry = 0;
						new_state = BOOT_CHECK_S;
						net.event = NETWORK_WAIT_MSG_E; 
					}
					break;
					case NETWORK_CMD_PROCESS_NOTOK_E:
						/* 실패 */
						response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX, NETWORK_POWER_ON_F, NETWORK_PROCESS_FAIL);
						new_state = NETWORK_SET_S;
						net.event = NETWORK_POWER_OFF_F;
						break;
					case NETWORK_CMD_RSP_TIMEOUT_E:
					{
						new_state = BOOT_CHECK_S;
						net.event = NETWORK_WAIT_MSG_E; 
					}
						break;
					default:
					break;
				}		
			}
			break;				
			//######################################################
			case ECHO_OFF_S:
			//######################################################
			{
				switch (net.event)
				{
				//******************************************************************
					case NETWORK_POWER_OFF_F:	// All state must process this cmd!!
					{
						ret_state = NW_OFF_S;
						state = EXIT_S;
						net.event = NETWORK_NONE_F;						
					}
						break;						
					case NETWORK_POWER_RESET_F:
				//******************************************************************						
						new_state = EXIT_S;
						break;
					case NETWORK_SET_CMD_E:
						/*ATE0 커맨드 날림 */
						if( send_at_cmd(NETWORK_SET_CMD_E, MODEM_CMD_BC95_ATE0,AT_DIR_WRITE,NULL,normal_rsp_msg_handler) )
						{
							set_rsp_timer(RSP_TIMEOUT_3SEC);
						}
						else
						{
							new_state = MODEM_RESET_S;
							net.event = NETWORK_RESET_MODEM_E;
							reset_type = MODULE_HW_RST;
							set_rsp_timer(RSP_TIMEOUT_3SEC);
						}
						break;
					case NETWORK_CMD_PROCESS_OK_E:
						network_state_timer_stop();
						new_state = AUTH_NETWORK_S;
						net.event = NETWORK_SET_CMD_E;
						break;
					case NETWORK_CMD_PROCESS_NOTOK_E:
					case NETWORK_CMD_RSP_TIMEOUT_E:
						if (!modem_cmd_delay_retry(NETWORK_SET_CMD_E, NETWORK_DELAY_RETRY_SHORT, NETWORK_RETRY_COUNT_MAX))
						{
							response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX,NETWORK_POWER_ON_F, NETWORK_PROCESS_FAIL);
							net.event = NETWORK_POWER_OFF_F;
							new_state = ECHO_OFF_S;
						}
						break;
						default:
							break;
				}
				break;
			}
			//######################################################
			case AUTH_NETWORK_S:
			//######################################################
				switch (net.event)
				{
				//******************************************************************
					case NETWORK_POWER_OFF_F:	// All state must process this cmd!!
					{
						ret_state = NW_OFF_S;
						state = EXIT_S;
						net.event = NETWORK_NONE_F;						
					}
						break;					
					case NETWORK_POWER_RESET_F:
				//******************************************************************						
						new_state = EXIT_S;
						break;
					case NETWORK_SET_CMD_E:
						/*네트워크 상태 커맨드 날림 */

						if( send_at_cmd(NETWORK_SET_CMD_E, MODEM_CMD_BC95_CGATT,AT_DIR_READ,NULL,normal_rsp_msg_handler) )
						{
							set_rsp_timer(RSP_TIMEOUT_40SEC);
						}
						else
						{
							new_state = MODEM_RESET_S;
							net.event = NETWORK_RESET_MODEM_E;
							reset_type = MODULE_SW_RST;
							set_rsp_timer(RSP_TIMEOUT_1SEC);
						}
						/* 커맨드 상태에 따라서 OK 또는 NOK메시지를 날림  */
		
						break;
					case NETWORK_CMD_PROCESS_OK_E:
						/* +CGATT:1 */
						/* NW_IDLE_S 메이저 스테이트로 천이하고 현재 스테이트 빠져나감 */
						response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX,NETWORK_POWER_ON_F, NETWORK_PROCESS_OK);
						net.netw_acqu = true;	// network acquisition Done
						ret_state = NW_IDLE_S;
						state = EXIT_S;
						net.event = NETWORK_NONE_F;
						break;
					case NETWORK_CMD_PROCESS_NOTOK_E:
						/* *REGSTS:0 또는 응답 없을 경우 */
					case NETWORK_CMD_RSP_TIMEOUT_E:
						if (!modem_cmd_delay_retry(NETWORK_SET_CMD_E, NETWORK_DELAY_RETRY_VERYLONG, NETWORK_RETRY_COUNT_MAX))
						{
							response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX, NETWORK_POWER_ON_F, NETWORK_PROCESS_FAIL);
							net.event = NETWORK_POWER_OFF_F;
							new_state = AUTH_NETWORK_S;
						}
						break;
					default:
						break;
				}
				break;
			/* LWM2M 영역 */
			//######################################################
			case LWM2M_CHECK:
			//######################################################
			{
				// EVT_PRINT("LWM2M_CHECK:%d",(int)net.event);
				/* 안테나 OFF  */
				switch(net.event)
				{	
				//******************************************************************
					case NETWORK_POWER_OFF_F:	// All state must process this cmd!!
					case NETWORK_POWER_RESET_F:
				//******************************************************************						
					{
						ret_state = NW_OFF_S;
						state = EXIT_S;
						net.event = NETWORK_NONE_F;						
					}
						break;	
					case NETWORK_SET_CMD_E:
					{
						/* wait msg 이벤트 기다림.. */
						MainTask_led_status_ctrl_messageput(MLSC_NET_LWM2M_TRY_F);
						network_idle_timer_set(NETWORK_IDLE_VERYLONG_TIMER_TIMEOUT_MS);
						set_rsp_timer(RSP_TIMEOUT_40SEC);
					}
					break;			
					case NETWORK_RESET_MODEM_E:
					{
						static uint8_t lwm2m_reset_cnt;
						/* 여긴 SW리셋 2회 HW 리셋 1회 수행 해야하는 곳. */
						if(lwm2m_reset_cnt >= 2)
						{
							reset_type = MODULE_HW_RST;
						}
						else
						{
							reset_type = MODULE_SW_RST;
						}

						/* 리셋 이후 +QLWEVTIND:8 이 뜨는 지 확인 */
						if(reset_type == MODULE_HW_RST)
						{
							network_modem_rst();
							osDelay(1000);
							network_uart_init();	
							lwm2m_reset_cnt = 0 ;
							set_rsp_timer(RSP_TIMEOUT_40SEC);// 플랫폼 타이머 타임아웃 최소 40초 기다릴 수 있어야 함.
						}
						else
						{
							if (send_at_cmd(NETWORK_SET_CMD_E, MODEM_CMD_BC95_NRB, AT_DIR_NORMAL, NULL, normal_rsp_msg_handler))
							{
								set_rsp_timer(RSP_TIMEOUT_40SEC);
							}
						}					
						lwm2m_reset_cnt++;	
					}
						break;
					case NETWORK_WAIT_MSG_E:
					{
						/* 이벤트 메시지 확인 */
						uint8_t modem_argc = 0;
						char **argv;
						uint8_t n = 0;
						// EVT_PRINT("Module LWM2M rawdata:%s",net.RxEvt_buff);
						if ((strstr(net.RxEvt_buff, BC95_QLWEVTIND)) != NULL)
						{
							modem_resp_parsing(":\r\n", (char*)net.RxEvt_buff, &modem_argc, &argv, NULL, 0);
							if(modem_argc >=1)
							{
								for(uint8_t i=0; i < modem_argc; i++)
								{
									if(strstr(argv[i], BC95_QLWEVTIND))
									{
										n = (uint8_t)(argv[i+1][0] - '0');
										i++;// 다음스탭으로 넘기기
										EVT_PRINT("Module LWM2M status:%d",(int)n);

										if(n == 8)
										{
											break;
										}
									}
								}
								
							}
						}
						memset(net.RxEvt_buff,0, sizeof(net.RxEvt_buff));
						if(n == 8)
						{
							/* Registration 완료  */
							MainTask_led_status_ctrl_messageput(MLSC_NET_LWM2M_COMPLETE_F);
							/* 모듈 FOTA 가능한 상태 */

							/* 서버에서 "+QLWEVTIND:5"이 올때까지 대기 */

							/* +QLWEVTIND:5 */
							set_rsp_timer(RSP_TIMEOUT_40SEC); //
							EVT_PRINT("Module FOTA READY");
							retry = LWM2M_CNT_MAX; // 상태값 8을 확인 하고나서 타임아웃하게되면 재부팅 안하도록 함.-> 실패 하도록 끝냄
						}
						else if(n == 5)
						{
							EVT_PRINT("Module FOTA START");
							/* 모듈 FOTA 진행 중...  모듈FOTA 상태 확인하는 곳으로 이동 */
							new_state = LWM2M_DFOTA_CHECK;
							net.event = NETWORK_WAIT_MSG_E;			
							/* 초기화를 해줘야 다른 응답 메시지 처리 안함., 업데이트 완료되면 
							"OK"메시지를 출력하는 경우가 생기는데 이걸로인해서 의도치 않은 동작 수행 하기에 방지용으로 아래처럼 처리함. */
							net.modem_resp.check_func = NULL; 
						}
					}
					break;
					case NETWORK_CMD_PROCESS_OK_E:
					{
						/* 최초 SW 1회를 하게 되면 여기로 올 것이고 */
						if(reset_type == MODULE_HW_RST)
						{
							EVT_PRINT("HW reset OK");
						}
						else
						{
							EVT_PRINT("SW reset OK");
							new_state = LWM2M_CHECK;
							net.event = NETWORK_RESET_MODEM_E;							
						}
					}
						break;
					case NETWORK_CMD_PROCESS_NOTOK_E:
					case NETWORK_CMD_RSP_TIMEOUT_E:
					{
						if(retry < LWM2M_TIMEOUT_CNT_MAX)
						{
							// EVT_PRINT("lwm2m reset:%d",(int)retry);
							retry++;
							new_state = LWM2M_CHECK;
							net.event = NETWORK_RESET_MODEM_E;
						}
						else
						{
							/* LWM2M 연동 실패 */
							MainTask_led_status_ctrl_messageput(MLSC_NET_LWM2M_TRY_FAIL_F);
							response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX, NETWORK_POWER_ON_F, NETWORK_PROCESS_FAIL);
							retry = 0;
							new_state = LWM2M_CHECK;
							net.event = NETWORK_POWER_OFF_F;
						}
						EVT_PRINT("LWM2M Timeout, %s", (net.event == NETWORK_RESET_MODEM_E) ? "reset start" :"power off");
					}
						break;
					default:
					break;
				}		
			}
			break;
			//######################################################
			case LWM2M_DFOTA_CHECK:
			//######################################################
			{
				/* 안테나 OFF  */
				// EVT_PRINT("LWM2M_DFOTA_CHECK:%d",(int)net.event);
				switch(net.event)
				{	
				//******************************************************************
					case NETWORK_POWER_OFF_F:	// All state must process this cmd!!
					case NETWORK_POWER_RESET_F:
				//******************************************************************						
					{
						ret_state = NW_OFF_S;
						state = EXIT_S;
						net.event = NETWORK_NONE_F;						
					}
						break;				
					case NETWORK_SET_CMD_E:
					{
						/* FIRMWARE UPDATE OVER 메시지가 확인되면 버전 읽어오기 */
						if (send_at_cmd(NETWORK_SET_CMD_E, MODEM_CMD_BC95_QGMR, AT_DIR_NORMAL, NULL, normal_rsp_msg_handler))
						{
							set_rsp_timer(RSP_TIMEOUT_5SEC);
						}
					}
						break;
					case NETWORK_WAIT_MSG_E:
					{
						/* 이벤트 메시지 확인 */
						if((nextptr_strstr(net.RxEvt_buff, BC95_DFOTA_CHECK)) != NULL)
						{	
							EVT_PRINT("UPDATE OVER");
							/* 성공적으로 끝나게 되면 버전 확인 함. */
							new_state = LWM2M_DFOTA_CHECK;
							net.event = NETWORK_SET_CMD_E;							
						}											
						else 
						if((nextptr_strstr(net.RxEvt_buff, BC95_DFOTA_SUCCESS)) != NULL)
						{	
							/* FIRMWARE UPDATE OVER 메시지가 출력 될때까지 대기 */
							EVT_PRINT("SUCCESS");
						}
						else 
						if((nextptr_strstr(net.RxEvt_buff, BC95_DFOTA_FAIL)) != NULL)
						{	
							EVT_PRINT("FAIL");
							/* 모듈 FOTA 시나리오 종료 */
							response_for_SI_req((uint8_t*)net.RxEvt_buff, MODEM_AT_SENDBUFF_MAX, NETWORK_LWM2M_DFOTA_E, NETWORK_PROCESS_FAIL);
							new_state = LWM2M_DFOTA_CHECK;
							net.event = NETWORK_POWER_OFF_F;
							retry = 0;										
						}	
						else
						{
							// EVT_PRINT("SW reset OK");
							/* 메시지 들어올때 마다 시간 갱신 */
						}
						// EVT_PRINT("Module FOTA msg:%s",net.RxEvt_buff);
						set_rsp_timer(RSP_TIMEOUT_4MIN);// 망의 상태가 좋아도 1분 기다릴 때가 있음..
						memset(net.RxEvt_buff,0, sizeof(net.RxEvt_buff));
					}
					break;
					case NETWORK_CMD_PROCESS_OK_E:
					{
						EVT_PRINT("UPDATE Complete, power off");
						response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX, NETWORK_LWM2M_DFOTA_E, NETWORK_PROCESS_OK);
						retry = 0;
						net.netw_acqu = true;	// network acquisition Done
						new_state = LWM2M_DFOTA_CHECK;
						net.event = NETWORK_POWER_OFF_F;						
						// ret_state = NW_IDLE_S;
						// state = EXIT_S;
						// net.event = NETWORK_NONE_F;
					}
						break;
					case NETWORK_CMD_PROCESS_NOTOK_E:
					case NETWORK_CMD_RSP_TIMEOUT_E:
					{
						EVT_PRINT("Module FOTA timeout, power off");
						response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX, NETWORK_LWM2M_DFOTA_E, NETWORK_PROCESS_FAIL);
						retry = 0;
						new_state = LWM2M_DFOTA_CHECK;
						net.event = NETWORK_POWER_OFF_F;
					}
						break;
					default:
					break;
				}		
			}
			break;			
			//######################################################
			case EXIT_S:
			//######################################################
				network_state_timer_stop();
				state = ENTER_S;
				ret_state = NW_POP_S;
				break;

			//######################################################      				
			default:
			//######################################################      							
				new_state = EXIT_S;
				break;

		}
	}
#endif /* (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT) */
	return ret_state;
}
/*===========================================================================
FUNCTION nwstate_startup_lora

DESCRIPTION
	Minor State
DEPENDENCIES


SIDE EFFECTS

===========================================================================*/
nw_maj_type nwstate_startup_lora(void)
{
	ret_state = NW_NOSTATE_S;      //don't assume a return state
	new_state = state;
#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172)	
	uint8_t modem_argc = 0;
	char **argv;
	while (new_state != NONE_S)
	{
		state = new_state;
		new_state = NONE_S;
		// DBG_PRINT(TT_C_BLACK,"nwstate_startup_lora-> state:%d, evt:%d", state, net.event);
		switch (state)
		{
			//######################################################
			case ENTER_S:
			//######################################################
				if( network_modem_reset_flag_get() == true )
				{
					new_state = MODEM_RESET_S;
					net.event = NETWORK_RESET_MODEM_E;
					network_modem_reset_flag_set(false);
					net.modem_resp.check_func = NULL;
				}
				else
				{
					bool status = true;
					
					if(status)
					{
						new_state = POWER_ON_S;
						net.event = NETWORK_SET_CMD_E;
					}
					else
					{
						response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX,NETWORK_POWER_ON_F, NETWORK_PROCESS_FAIL);
						new_state = EXIT_S;
						net.event = NETWORK_POWER_OFF_F;
					}

				}
				network_state_timer_stop();	// set_rsp_timer & set_rsp_timer stop
				break;
				
			//######################################################
			case POWER_ON_S:
			//######################################################
			{
				/* 모뎀 ON  */
				switch(net.event)
				{	
				//******************************************************************
					case NETWORK_POWER_OFF_F:	// All state must process this cmd!!
					{
						ret_state = NW_OFF_S;
						state = EXIT_S;
						net.event = NETWORK_NONE_F;						
					}
					break;
					case NETWORK_POWER_RESET_F:
				//******************************************************************						
						new_state = EXIT_S;
						break;					
					case NETWORK_SET_CMD_E:
					{
						if( send_at_cmd(POWER_ON_S, MODEM_CMD_RAK3172_AT,AT_DIR_NORMAL,NULL,normal_rsp_msg_handler) )
						{
							set_rsp_timer(RSP_TIMEOUT_2SEC);
						}
					}
						break;
					case NETWORK_CMD_PROCESS_OK_E:
					{
						system_init_check_set(SYSINIT_NETWORK, true);
						// DBG_PRINT(TT_C_BLACK,"NETWORK_CMD_PROCESS_OK_E");	
						/* AT의 응답 값이 확인되어 network init 상태 확인 */
						network_state_timer_stop();
						if(net.module_init == true)
						{
							if(net.lora_join == true)
							{
								new_state = JOIN_CHECK_S;
								net.event = NETWORK_SET_CMD_E;	
							}
							else
							{
								new_state = JOIN_S;
								net.event = NETWORK_SET_CMD_E;								
							}
						}
						else
						{
							new_state = DEFAULT_SET;
							net.event = NETWORK_SET_CMD_E;
						}
						retry = 0;
					}
					break;
					case NETWORK_CMD_RSP_TIMEOUT_E:
					case NETWORK_CMD_PROCESS_NOTOK_E:
					{
						/* 실패 */
						if(retry < NETWORK_AT_RETRY_COUNT_MAX)
						{
							retry++;
							new_state = POWER_ON_S;
							net.event = NETWORK_SET_CMD_E;
							network_uart_init();
							osDelay(1000);
						}
						else
						{
							network_modem_reset_flag_set(true);
							retry = 0;
							response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX,NETWORK_POWER_ON_F, NETWORK_PROCESS_FAIL);
							new_state = POWER_ON_S;
							net.event = NETWORK_POWER_OFF_F;	
						}				
						// DBG_PRINT(TT_C_RED,"TIMEOUT & NOTOK retry:%d,evt:%d",retry,evt);		
					}
						break;
					default:
					break;
				}		
			}
			break;
			//######################################################
			case MODEM_RESET_S:
			//######################################################
				/* SW reset or HW reset 실행 */
				switch(net.event)
				{	
				//******************************************************************
					case NETWORK_POWER_OFF_F:	// All state must process this cmd!!
					{
						ret_state = NW_OFF_S;
						state = EXIT_S;
						net.event = NETWORK_NONE_F;						
					}
					break;
					case NETWORK_POWER_RESET_F:
				//******************************************************************						
						new_state = EXIT_S;
						break;					
					case NETWORK_RESET_MODEM_E:
					{
						EVT_PRINT("MODEM_RESET_S START");	
						network_modem_rst();
						network_uart_init();
						set_modem_response(MODEM_RESET_S, event_rsp_msg_handler, 0, AT_DIR_NONE, 0);
						set_rsp_timer(RSP_TIMEOUT_2SEC);
						new_state = POWER_ON_S;
						net.event = NETWORK_SET_CMD_E;		
						net.lora_join = false;				
						break;
					}
					case NETWORK_CMD_PROCESS_OK_E:
					{
						network_modem_reset_flag_set(false);
						new_state = JOIN_S;
						net.event = NETWORK_SET_CMD_E; 						
					}
						break;
					case NETWORK_CMD_PROCESS_NOTOK_E:
					case NETWORK_CMD_RSP_TIMEOUT_E:
					{
						/* 실패 */
						if(retry < NETWORK_RETRY_COUNT_MAX)
						{
							retry++;
							new_state = MODEM_RESET_S;
							net.event = NETWORK_RESET_MODEM_E;
						}
						else
						{
							network_modem_reset_flag_set(true);
							retry = 0;
							response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX,NETWORK_POWER_ON_F, NETWORK_PROCESS_FAIL);
							new_state = MODEM_RESET_S;
							net.event = NETWORK_POWER_OFF_F;	
						}
						break;
					}	
					default:
					break;
				}
				break;
			//######################################################
			case DEFAULT_SET:
			//######################################################
			{
				/* 모뎀 ON  */
				switch(net.event)
				{	
				//******************************************************************
					case NETWORK_POWER_OFF_F:	// All state must process this cmd!!
					{
						ret_state = NW_OFF_S;
						state = EXIT_S;
						net.event = NETWORK_NONE_F;						
					}
					break;
					case NETWORK_POWER_RESET_F:
				//******************************************************************						
						new_state = EXIT_S;
						break;					
					case NETWORK_SET_CMD_E:
					{
						/* AT+CEREG=1 */
						if (send_at_cmd(NETWORK_SET_CMD_E, default_set[setting_idx].at_cmd, AT_DIR_WRITE, (char*)default_set[setting_idx].attach_msg, normal_rsp_msg_handler))
						{
							set_rsp_timer(RSP_TIMEOUT_2SEC);
						}
					}
						break;
					case NETWORK_CMD_PROCESS_OK_E:
					{
						setting_idx++;
						if(setting_idx < DEFAULT_SET_SIZE_MAX)
						{
							retry = 0;
							new_state = DEFAULT_SET;
							net.event = NETWORK_SET_CMD_E; 
						}
						else
						{
							setting_idx = 0;
							new_state = DEVEUI_RD_S;
							net.event = NETWORK_SET_CMD_E; 
						}
						network_state_timer_stop();
					}
					break;
					case NETWORK_CMD_PROCESS_NOTOK_E:
					case NETWORK_CMD_RSP_TIMEOUT_E:
					{
						if(retry < NETWORK_RETRY_COUNT_MAX)
						{
							retry++;
							new_state = DEFAULT_SET;
							net.event = NETWORK_SET_CMD_E;
						}
						else
						{
							setting_idx = 0;
							retry = 0;
							new_state = DEFAULT_SET;
							net.event = NETWORK_POWER_OFF_F;	
						}							
					}
						break;
					default:
					break;
				}		
			}
			break;		
			//######################################################
			case DEVEUI_RD_S:
			//######################################################
			{
				/* 모뎀 ON  */
				switch(net.event)
				{	
				//******************************************************************
					case NETWORK_POWER_OFF_F:	// All state must process this cmd!!
					{
						ret_state = NW_OFF_S;
						state = EXIT_S;
						net.event = NETWORK_NONE_F;						
					}
					break;
					case NETWORK_POWER_RESET_F:
				//******************************************************************						
						new_state = EXIT_S;
						break;					
					case NETWORK_SET_CMD_E:
					{
						/* AT+DEVEUI=? */
						if (send_at_cmd(NETWORK_SET_CMD_E, MODEM_CMD_RAK3172_DEVEUI, AT_DIR_READ_SELF, NULL, normal_rsp_msg_handler))
						{
							set_rsp_timer(RSP_TIMEOUT_2SEC);
						}
					}
						break;
					case NETWORK_CMD_PROCESS_OK_E:
					{
						//net.at_buff// AT+DEVEUI=4EB1A920CDE0EADC
						modem_resp_parsing("=\n\r", (char*)net.at_buff, &modem_argc, &argv, NULL, 0);
						if(modem_argc >= 1)
						{
							if(strncasecmp(argv[1], si_info.lora.deveui, CS_LORA_DEVEUI_SIZE) == 0)
							{
								/* 등록되어있음. */
								new_state = APPEUI_RD_S;
								net.event = NETWORK_SET_CMD_E; 
							}
							else
							{
								/* 등록안되어있음. */
								new_state = DEVEUI_WR_S;
								net.event = NETWORK_SET_CMD_E; 
							}
							network_state_timer_stop();
						}
						else
						{
							new_state = DEVEUI_RD_S;
							net.event = NETWORK_CMD_PROCESS_NOTOK_E;
						}
					}
					break;
					case NETWORK_CMD_PROCESS_NOTOK_E:
					case NETWORK_CMD_RSP_TIMEOUT_E:
					{
						if(retry < NETWORK_RETRY_COUNT_MAX)
						{
							retry++;
							new_state = DEVEUI_RD_S;
							net.event = NETWORK_SET_CMD_E;
						}
						else
						{
							retry = 0;
							new_state = DEVEUI_RD_S;
							net.event = NETWORK_POWER_OFF_F;	
						}
					}
						break;
					default:
					break;
				}		
			}
			break;			
			//######################################################
			case DEVEUI_WR_S:
			//######################################################
			{
				/* 모뎀 ON  */
				switch(net.event)
				{	
				//******************************************************************
					case NETWORK_POWER_OFF_F:	// All state must process this cmd!!
					{
						ret_state = NW_OFF_S;
						state = EXIT_S;
						net.event = NETWORK_NONE_F;						
					}
					break;
					case NETWORK_POWER_RESET_F:
				//******************************************************************						
						new_state = EXIT_S;
						break;					
					case NETWORK_SET_CMD_E:
					{
						/* AT+DEVEUI=xxxxxxxxxxxxxxxx */
						if (send_at_cmd(NETWORK_SET_CMD_E, MODEM_CMD_RAK3172_DEVEUI, AT_DIR_WRITE, si_info.lora.deveui, normal_rsp_msg_handler))
						{
							set_rsp_timer(RSP_TIMEOUT_2SEC);
						}							
					}
						break;
					case NETWORK_CMD_PROCESS_OK_E:
					{
						/* cgreg setting이 성공적으로 되면 네트워크 상태 확인 하는 곳으로 감. */
						new_state = APPEUI_RD_S;
						net.event = NETWORK_SET_CMD_E; 
					}
					break;
					case NETWORK_CMD_PROCESS_NOTOK_E:
					case NETWORK_CMD_RSP_TIMEOUT_E:
					{
						if(retry < NETWORK_RETRY_COUNT_MAX)
						{
							retry++;
							new_state = DEVEUI_WR_S;
							net.event = NETWORK_SET_CMD_E;
						}
						else
						{
							response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX,NETWORK_POWER_ON_F, NETWORK_PROCESS_FAIL);
							retry = 0;
							new_state = DEVEUI_WR_S;
							net.event = NETWORK_POWER_OFF_F;	
						}
					}
						break;
					default:
					break;
				}		
			}
			break;		
			//######################################################
			case APPEUI_RD_S:
			//######################################################
			{
				/* 모뎀 ON  */
				switch(net.event)
				{	
				//******************************************************************
					case NETWORK_POWER_OFF_F:	// All state must process this cmd!!
					{
						ret_state = NW_OFF_S;
						state = EXIT_S;
						net.event = NETWORK_NONE_F;						
					}
					break;
					case NETWORK_POWER_RESET_F:
				//******************************************************************						
						new_state = EXIT_S;
						break;					
					case NETWORK_SET_CMD_E:
					{
						/* AT+DEVEUI=? */
						if (send_at_cmd(NETWORK_SET_CMD_E, MODEM_CMD_RAK3172_APPEUI, AT_DIR_READ_SELF, NULL, normal_rsp_msg_handler))
						{
							set_rsp_timer(RSP_TIMEOUT_2SEC);
						}	
					}
						break;
					case NETWORK_CMD_PROCESS_OK_E:
					{
						//AT+APPEUI=4EB1A920CDE0EADC
						modem_resp_parsing("=\r\n", (char*)net.at_buff, &modem_argc, &argv, NULL, 0);
						if(modem_argc >= 1)
						{
							if(strncasecmp(argv[1], si_info.lora.appeui, CS_LORA_APPEUI_SIZE) == 0)
							{
								/* 등록되어있음. */
								new_state = APPKEY_RD_S;
								net.event = NETWORK_SET_CMD_E; 
							}
							else
							{
								/* 등록안되어있음. */
								new_state = APPEUI_WR_S;
								net.event = NETWORK_SET_CMD_E; 
							}
							network_state_timer_stop();
						}
						else
						{
							new_state = APPEUI_RD_S;
							net.event = NETWORK_CMD_PROCESS_NOTOK_E;
						}
					}
					break;
					case NETWORK_CMD_PROCESS_NOTOK_E:
					case NETWORK_CMD_RSP_TIMEOUT_E:
					{
						if(retry < NETWORK_RETRY_COUNT_MAX)
						{
							retry++;
							new_state = APPEUI_RD_S;
							net.event = NETWORK_SET_CMD_E;
						}
						else
						{
							retry = 0;
							new_state = APPEUI_RD_S;
							net.event = NETWORK_POWER_OFF_F;	
						}
					}
						break;
					default:
					break;
				}		
			}
			break;			
			//######################################################
			case APPEUI_WR_S:
			//######################################################
			{
				/* 모뎀 ON  */
				switch(net.event)
				{	
				//******************************************************************
					case NETWORK_POWER_OFF_F:	// All state must process this cmd!!
					{
						ret_state = NW_OFF_S;
						state = EXIT_S;
						net.event = NETWORK_NONE_F;						
					}
					break;
					case NETWORK_POWER_RESET_F:
				//******************************************************************						
						new_state = EXIT_S;
						break;					
					case NETWORK_SET_CMD_E:
					{
						/* AT+APPEUI=xxxxxxxxxxxxxxxx */
						if (send_at_cmd(NETWORK_SET_CMD_E, MODEM_CMD_RAK3172_APPEUI, AT_DIR_WRITE, si_info.lora.appeui, normal_rsp_msg_handler))
						{
							set_rsp_timer(RSP_TIMEOUT_2SEC);
						}							
					}
						break;
					case NETWORK_CMD_PROCESS_OK_E:
					{
						new_state = APPKEY_RD_S;
						net.event = NETWORK_SET_CMD_E; 
					}
					break;
					case NETWORK_CMD_PROCESS_NOTOK_E:
					case NETWORK_CMD_RSP_TIMEOUT_E:
					{
						if(retry < NETWORK_RETRY_COUNT_MAX)
						{
							retry++;
							new_state = APPEUI_WR_S;
							net.event = NETWORK_SET_CMD_E;
						}
						else
						{
							response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX,NETWORK_POWER_ON_F, NETWORK_PROCESS_FAIL);
							retry = 0;
							new_state = APPEUI_WR_S;
							net.event = NETWORK_POWER_OFF_F;	
						}
					}
						break;
					default:
					break;
				}		
			}
			break;
			//######################################################
			case APPKEY_RD_S:
			//######################################################
			{
				/* 모뎀 ON  */
				switch(net.event)
				{	
				//******************************************************************
					case NETWORK_POWER_OFF_F:	// All state must process this cmd!!
					{
						ret_state = NW_OFF_S;
						state = EXIT_S;
						net.event = NETWORK_NONE_F;						
					}
					break;
					case NETWORK_POWER_RESET_F:
				//******************************************************************						
						new_state = EXIT_S;
						break;					
					case NETWORK_SET_CMD_E:
					{
						/* AT+DEVEUI=? */
						if (send_at_cmd(NETWORK_SET_CMD_E, MODEM_CMD_RAK3172_APPKEY, AT_DIR_READ_SELF, NULL, normal_rsp_msg_handler))
						{
							set_rsp_timer(RSP_TIMEOUT_2SEC);
						}	
					}
						break;
					case NETWORK_CMD_PROCESS_OK_E:
					{
						//net.at_buff// AT+APPKEY=4EB1A920CDE0EADC4EB1A920CDE0EADC
						modem_resp_parsing("=\r\n", (char*)net.at_buff, &modem_argc, &argv, NULL, 0);
						if(modem_argc >= 1)
						{
							if(strncasecmp(argv[1], si_info.lora.appkey, CS_LORA_APPKEY_SIZE) == 0)
							{
								/* 등록되어있음. */
								new_state = JOIN_S;
								net.event = NETWORK_SET_CMD_E; 
							}
							else
							{
								/* 등록안되어있음. */
								new_state = APPKEY_WR_S;
								net.event = NETWORK_SET_CMD_E; 
							}
						network_state_timer_stop();
						}
						else
						{
							new_state = APPKEY_RD_S;
							net.event = NETWORK_CMD_PROCESS_NOTOK_E;
						}
					}
					break;
					case NETWORK_CMD_PROCESS_NOTOK_E:
					case NETWORK_CMD_RSP_TIMEOUT_E:
					{
						if(retry < NETWORK_RETRY_COUNT_MAX)
						{
							retry++;
							new_state = APPKEY_RD_S;
							net.event = NETWORK_SET_CMD_E;
						}
						else
						{
							retry = 0;
							new_state = APPKEY_RD_S;
							net.event = NETWORK_POWER_OFF_F;	
						}
					}
						break;
					default:
					break;
				}		
			}
			break;			
			//######################################################
			case APPKEY_WR_S:
			//######################################################
			{
				/* 모뎀 ON  */
				switch(net.event)
				{	
				//******************************************************************
					case NETWORK_POWER_OFF_F:	// All state must process this cmd!!
					{
						ret_state = NW_OFF_S;
						state = EXIT_S;
						net.event = NETWORK_NONE_F;						
					}
					break;
					case NETWORK_POWER_RESET_F:
				//******************************************************************						
						new_state = EXIT_S;
						break;					
					case NETWORK_SET_CMD_E:
					{
						/* AT+APPKEY=xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx */
						if (send_at_cmd(NETWORK_SET_CMD_E, MODEM_CMD_RAK3172_APPKEY, AT_DIR_WRITE, si_info.lora.appkey, normal_rsp_msg_handler))
						{
							set_rsp_timer(RSP_TIMEOUT_2SEC);
						}							
					}
						break;
					case NETWORK_CMD_PROCESS_OK_E:
					{
						/* key setting 이 성공적으로 되면 join 상태 확인 하는 곳으로 감. */
						new_state = JOIN_S;
						net.event = NETWORK_SET_CMD_E; 
					}
					break;
					case NETWORK_CMD_PROCESS_NOTOK_E:
					case NETWORK_CMD_RSP_TIMEOUT_E:
					{
						if(retry < NETWORK_RETRY_COUNT_MAX)
						{
							retry++;
							new_state = APPKEY_WR_S;
							net.event = NETWORK_SET_CMD_E;
						}
						else
						{
							response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX,NETWORK_POWER_ON_F, NETWORK_PROCESS_FAIL);
							retry = 0;
							new_state = APPKEY_WR_S;
							net.event = NETWORK_POWER_OFF_F;	
						}
					}
						break;
					default:
					break;
				}		
			}
			break;										
			//######################################################
			case JOIN_CHECK_S:
			//######################################################
			{
				switch (net.event)
				{
				//******************************************************************
					case NETWORK_POWER_OFF_F:	// All state must process this cmd!!
					{
						ret_state = NW_OFF_S;
						state = EXIT_S;
						net.event = NETWORK_NONE_F;						
					}
					break;
					case NETWORK_POWER_RESET_F:
				//******************************************************************						
						new_state = EXIT_S;
						break;
					case NETWORK_SET_CMD_E:
						/*NJS 커맨드 날림 */
						if( send_at_cmd(NETWORK_SET_CMD_E, MODEM_CMD_RAK3172_NJS,AT_DIR_READ,NULL,normal_rsp_msg_handler) )
						{
							set_rsp_timer(RSP_TIMEOUT_3SEC);
						}
						break;
					case NETWORK_CMD_PROCESS_OK_E:
						network_state_timer_stop();
						// AT+NJS=0 or AT+NJS=1
						modem_resp_parsing("=\r\n", (char*)net.at_buff, &modem_argc, &argv, NULL, 0);
						if(modem_argc >= 1)
						{
							retry = 0;
							if(argv[1][0] == '1')
							{
								//send_at_cmd(NETWORK_SET_CMD_E, MODEM_CMD_RAK3172_DR,AT_DIR_WRITE,"?",NULL);
								/* NW_IDLE_S 메이저 스테이트로 천이하고 현재 스테이트 빠져나감 */
								/* 그리고 NJS가 1일때 딜레이 줘야 데이터를 보낼 때 BUSY 에러가 발생 안함.*/
								// osDelay(LORAWAN_NJS_DELAY_MS);
								response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX,NETWORK_POWER_ON_F, NETWORK_PROCESS_OK);
								net.netw_acqu = true;	// network acquisition Done
								ret_state = NW_IDLE_S;
								state = EXIT_S;
								net.event = NETWORK_NONE_F;
							}
							else
							{
								new_state = JOIN_S;
								net.event = NETWORK_SET_CMD_E; 
							}
						}
						else
						{
							new_state = JOIN_CHECK_S;
							net.event = NETWORK_CMD_PROCESS_NOTOK_E;
						}						
						break;
					case NETWORK_CMD_PROCESS_NOTOK_E:
					case NETWORK_CMD_RSP_TIMEOUT_E:
					{
						if(retry < NETWORK_RETRY_COUNT_MAX)
						{
							retry++;
							new_state = JOIN_CHECK_S;
							net.event = NETWORK_SET_CMD_E;
						}
						else
						{
							retry = 0;
							new_state = JOIN_CHECK_S;
							net.event = NETWORK_POWER_OFF_F;	
						}
					}
						break;
						default:
							break;
				}
				break;
			}
			//######################################################
			case JOIN_S:
			//######################################################
				//teraterm_debugPrintf(DBG_LV_NORMAL,__FILE__,__LINE__,NULL,"AUTH_NETWORK_S:%d", net_event);
				switch (net.event)
				{
				//******************************************************************
					case NETWORK_POWER_OFF_F:	// All state must process this cmd!!
					{
						ret_state = NW_OFF_S;
						state = EXIT_S;
						net.event = NETWORK_NONE_F;						
					}
					break;
					case NETWORK_POWER_RESET_F:
				//******************************************************************						
						new_state = EXIT_S;
						break;
					case NETWORK_SET_CMD_E:
					{
						/*네트워크 상태 커맨드 날림 */
						/*AT+JOIN=1:0:10:5 -> 1: JOIN 여부, 0:부팅했을 때 자동으로 조인 시도 할 것인지, 10: 재시도 간격, 5: 재시도 횟수  */
						if( send_at_cmd(NETWORK_SET_CMD_E, MODEM_CMD_RAK3172_JOIN,AT_DIR_WRITE,"1:0:20:1",normal_rsp_msg_handler) )
						{
							set_rsp_timer(RSP_TIMEOUT_40SEC);
						}
						/* 커맨드 상태에 따라서 OK 또는 NOK메시지를 날림  */
					}
						break;
					case NETWORK_CMD_PROCESS_OK_E:
						network_state_timer_stop();
						/* NW_IDLE_S 메이저 스테이트로 천이하고 현재 스테이트 빠져나감 */
						net.module_init = true;
						net.lora_join = true;
						retry = 0;
						response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX,NETWORK_POWER_ON_F, NETWORK_PROCESS_OK);
						net.netw_acqu = true;	// network acquisition Done
						ret_state = NW_IDLE_S;
						state = EXIT_S;
						net.event = NETWORK_NONE_F;
						// osDelay(LORAWAN_ERROR_DELAY_MS);	
						break;
					case NETWORK_CMD_PROCESS_NOTOK_E:
					case NETWORK_CMD_RSP_TIMEOUT_E:
					{
						/* 기본1회 + 재시도5회 */
						if(retry < LORA_NETWORK_JOIN_RETRY_COUNT_MAX)
						{
							response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX,NETWORK_POWER_ON_F, NETWORK_PROCESS_WAIT);
							retry++;
							new_state = JOIN_S;
							net.event = NETWORK_SET_CMD_E;			
							osDelay(LORAWAN_ERROR_DELAY_MS);				
						}
						else
						{
							network_state_timer_stop();
							response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX,NETWORK_POWER_ON_F, NETWORK_PROCESS_FAIL);
							net.module_init = false;
							net.lora_join = false;
							retry = 0;
							new_state = JOIN_S;
							net.event = NETWORK_POWER_OFF_F;							
						}
						DBG_PRINT(TT_C_RED,"retry:%d/%d", (int)retry,LORA_NETWORK_JOIN_RETRY_COUNT_MAX);
					}
						break;
					default:
						break;
				}
				break;

			//######################################################
			case EXIT_S:
			//######################################################
				//teraterm_debugPrintf(DBG_LV_NORMAL,__FILE__,__LINE__,NULL,"EXIT_S:%d", net_event);
				network_state_timer_stop();
				state = ENTER_S;
				ret_state = NW_POP_S;
				break;

			//######################################################      				
			default:
			//######################################################      							
				new_state = EXIT_S;
				break;

		}
	}

#endif /*(WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172)*/
	return ret_state;
}


