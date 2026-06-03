/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*


					N E T W O R K  T H R E A D    C O D E

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

  Copyright (c) 2022 by CS INCORPORATED.
  All Rights Reserved.
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/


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
#include "user_common.h"

/*===========================================================================

                         M A C R O

===========================================================================*/
#define NWSTACK_SIZE 	10

/*===========================================================================

	                    global Variable

===========================================================================*/
const at_cmd_info_type AT_CMD[MAX_MODEM_CMD] =
{
//	*cmd_str			at_cmd_format		*resp_str 				*resp_2nd_str		*resp_fail_str			*resp_etc_fail_str
	/* BC95 general */
#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT)
	{BC95_AT		, AT_FMT_DEFAULT		,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_ERROR		,BC95_CMD_ANSWER_ERROR},// use
	{BC95_ATE0		, AT_FMT_DEFAULT		,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_ERROR		,BC95_CMD_ANSWER_ERROR},//use
	{BC05_CFUN		, AT_FMT_NORMAL			,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_ERROR		,BC95_CMD_ANSWER_ERROR},// use
	{BC95_NCCID		, AT_FMT_NORMAL			,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_ERROR		,BC95_CMD_ANSWER_ERROR},// use
	{BC95_NRB		, AT_FMT_NORMAL			,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_OK		,BC95_CMD_ANSWER_ERROR		,BC95_CMD_ANSWER_ERROR},//use
	{BC95_CEREG		, AT_FMT_NORMAL			,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_ERROR		,BC95_CMD_ANSWER_ERROR},//use 
	{BC95_CEREG		, AT_FMT_NORMAL			,BC95_CEREG			,BC95_CEREG			,BC95_CMD_ANSWER_ERROR		,BC95_CMD_ANSWER_ERROR},//use // +CEREG:0,1 or +CEREG:1,1
	{BC95_CGATT		, AT_FMT_NORMAL			,"+CGATT:1"			,"+CGATT:1"			,BC95_CMD_ANSWER_ERROR		,BC95_CMD_ANSWER_ERROR},//use, wait for 30sec
	{BC95_CSQ		, AT_FMT_NORMAL			,BC95_CSQ			,BC95_CSQ			,BC95_CMD_ANSWER_ERROR		,BC95_CMD_ANSWER_ERROR},// use
	{BC95_CIMI		, AT_FMT_NORMAL			,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_ERROR		,BC95_CMD_ANSWER_ERROR},//use
	{BC95_CCLK		, AT_FMT_NORMAL			,BC95_CCLK			,BC95_CCLK			,BC95_CMD_ANSWER_ERROR		,BC95_CMD_ANSWER_ERROR},// use
	{BC95_CGSN		, AT_FMT_NORMAL			,BC95_CGSN			,BC95_CGSN			,BC95_CMD_ANSWER_ERROR		,BC95_CMD_ANSWER_ERROR},// use
	{BC95_NCONFIG	, AT_FMT_NORMAL			,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_ERROR		,BC95_CMD_ANSWER_ERROR},// use
	{BC95_NBAND		, AT_FMT_NORMAL			,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_ERROR		,BC95_CMD_ANSWER_ERROR},// use
	{BC95_NUESTATS	, AT_FMT_NORMAL			,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_ERROR		,BC95_CMD_ANSWER_ERROR},// use
	{BC95_CGDCONT	, AT_FMT_NORMAL			,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_ERROR		,BC95_CMD_ANSWER_ERROR},// use
	/* BC95 socket */
	{BC95_QREGSWT	, AT_FMT_NORMAL			,BC95_QREGSWT		,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_ERROR		,BC95_CMD_ANSWER_ERROR},// use
	{BC95_CGPADDR	, AT_FMT_NORMAL			,"+CGPADDR:"		,"+CGPADDR:"		,BC95_CMD_ANSWER_ERROR		,BC95_CMD_ANSWER_ERROR},//use
	{BC95_NSOCR		, AT_FMT_NORMAL			,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_ERROR		,BC95_CMD_ANSWER_ERROR},//use
	{BC95_NSOCO		, AT_FMT_NORMAL			,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_ERROR		,BC95_CMD_ANSWER_ERROR},//use
	{BC95_NSOSD		, AT_FMT_NORMAL			,BC95_SEND_RESP		,BC95_SEND_RESP		,BC95_CMD_ANSWER_ERROR		,BC95_CMD_ANSWER_ERROR},//use //"+NSOSTR:1,101,1"
	{BC95_NSOST		, AT_FMT_NORMAL			,BC95_SEND_RESP		,BC95_SEND_RESP		,BC95_CMD_ANSWER_ERROR		,BC95_CMD_ANSWER_ERROR},//use //"+NSOSTR:1,101,1"
	{BC95_NSONMI	, AT_FMT_NORMAL			,BC95_NSONMI		,BC95_NSONMI		,BC95_CMD_ANSWER_ERROR		,BC95_CMD_ANSWER_ERROR},//use
	{BC95_NSORF		, AT_FMT_NORMAL			,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_ERROR		,BC95_CMD_ANSWER_ERROR},//use
	{BC95_NSOCL		, AT_FMT_NORMAL			,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_ERROR		,BC95_CMD_ANSWER_ERROR},//use
	{BC95_CSCON		, AT_FMT_NORMAL			,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_ERROR		,BC95_CMD_ANSWER_ERROR},//use
	{BC95_NSOSTF	, AT_FMT_NORMAL			,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_ERROR		,BC95_CMD_ANSWER_ERROR},//use
	/* BC95 ETC */
	{BC95_NLOGLEVEL	, AT_FMT_NORMAL			,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_ERROR		,BC95_CMD_ANSWER_ERROR},// use
	{BC95_CPSMS		, AT_FMT_NORMAL			,BC95_CPSMS			,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_ERROR		,BC95_CMD_ANSWER_ERROR},// use
	{BC95_CGMR		, AT_FMT_NORMAL			,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_ERROR		,BC95_CMD_ANSWER_ERROR},// use
	{BC95_NPIN		, AT_FMT_NORMAL			,BC95_NPIN			,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_ERROR		,BC95_CMD_ANSWER_ERROR},// use
	{BC95_CPIN		, AT_FMT_NORMAL			,BC95_CPIN			,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_ERROR		,BC95_CMD_ANSWER_ERROR},// use
	/* LWM2M */
	{BC95_QLWSERVERIP	, AT_FMT_NORMAL			,BC95_QLWSERVERIP	,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_ERROR		,BC95_CMD_ANSWER_ERROR},// use
	{BC95_QLWEPNS		, AT_FMT_NORMAL			,BC95_QLWEPNS			,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_ERROR		,BC95_CMD_ANSWER_ERROR},// use
	{BC95_QLWMBSPS		, AT_FMT_NORMAL			,BC95_QLWMBSPS	,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_ERROR		,BC95_CMD_ANSWER_ERROR},// use
	{BC95_QBOOTSTRAPHOLDOFF	, AT_FMT_NORMAL		,BC95_QBOOTSTRAPHOLDOFF	,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_ERROR		,BC95_CMD_ANSWER_ERROR},// use
	{BC95_QGMR		, AT_FMT_NORMAL			,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_OK	,BC95_CMD_ANSWER_ERROR		,BC95_CMD_ANSWER_ERROR},// use		
#elif (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172) 
	{RAK3172_AT		, AT_FMT_DEFAULT		,RAK3172_CMD_ANSWER_OK		,RAK3172_CMD_ANSWER_OK 	,RAK3172_CMD_ANSWER_ERROR		,RAK3172_CMD_ANSWER_ERROR},// use
	{RAK3172_NWM	, AT_FMT_NORMAL			,RAK3172_CMD_ANSWER_OK		,RAK3172_CMD_ANSWER_OK 	,RAK3172_CMD_ANSWER_ERROR		,RAK3172_CMD_ANSWER_ERROR},// use
	{RAK3172_NJM	, AT_FMT_NORMAL			,RAK3172_CMD_ANSWER_OK		,RAK3172_CMD_ANSWER_OK 	,RAK3172_CMD_ANSWER_ERROR		,RAK3172_CMD_ANSWER_ERROR},//use
	{RAK3172_CFM	, AT_FMT_NORMAL			,RAK3172_CMD_ANSWER_OK		,RAK3172_CMD_ANSWER_OK 	,RAK3172_CMD_ANSWER_ERROR		,RAK3172_CMD_ANSWER_ERROR},//use 
	{RAK3172_CLASS	, AT_FMT_NORMAL			,RAK3172_CMD_ANSWER_OK		,RAK3172_CMD_ANSWER_OK 	,RAK3172_CMD_ANSWER_ERROR		,RAK3172_CMD_ANSWER_ERROR},//use, wait for 30sec
	{RAK3172_BAND	, AT_FMT_NORMAL			,RAK3172_CMD_ANSWER_OK		,RAK3172_CMD_ANSWER_OK 	,RAK3172_CMD_ANSWER_ERROR		,RAK3172_CMD_ANSWER_ERROR},// use
	{RAK3172_DR		, AT_FMT_NORMAL			,RAK3172_CMD_ANSWER_OK		,RAK3172_CMD_ANSWER_OK 	,RAK3172_CMD_ANSWER_ERROR		,RAK3172_CMD_ANSWER_ERROR},//use
	{RAK3172_LPM	, AT_FMT_NORMAL			,RAK3172_CMD_ANSWER_OK		,RAK3172_CMD_ANSWER_OK 	,RAK3172_CMD_ANSWER_ERROR		,RAK3172_CMD_ANSWER_ERROR},// use
	{RAK3172_LPMLVL	, AT_FMT_NORMAL			,RAK3172_CMD_ANSWER_OK		,RAK3172_CMD_ANSWER_OK 	,RAK3172_CMD_ANSWER_ERROR		,RAK3172_CMD_ANSWER_ERROR},// use
	{RAK3172_ADR	, AT_FMT_NORMAL			,RAK3172_CMD_ANSWER_OK		,RAK3172_CMD_ANSWER_OK 	,RAK3172_CMD_ANSWER_ERROR		,RAK3172_CMD_ANSWER_ERROR},// use
	{RAK3172_TXP	, AT_FMT_NORMAL			,RAK3172_CMD_ANSWER_OK		,RAK3172_CMD_ANSWER_OK 	,RAK3172_CMD_ANSWER_ERROR		,RAK3172_CMD_ANSWER_ERROR},// use
	{RAK3172_LBT	, AT_FMT_NORMAL			,RAK3172_CMD_ANSWER_OK		,RAK3172_CMD_ANSWER_OK 	,RAK3172_CMD_ANSWER_ERROR		,RAK3172_CMD_ANSWER_ERROR},// use
	{RAK3172_DEVEUI	, AT_FMT_NORMAL			,RAK3172_CMD_ANSWER_OK		,RAK3172_CMD_ANSWER_OK 	,RAK3172_CMD_ANSWER_ERROR		,RAK3172_CMD_ANSWER_ERROR},// use
	{RAK3172_APPEUI	, AT_FMT_NORMAL			,RAK3172_CMD_ANSWER_OK		,RAK3172_CMD_ANSWER_OK 	,RAK3172_CMD_ANSWER_ERROR		,RAK3172_CMD_ANSWER_ERROR},//use
	{RAK3172_APPKEY	, AT_FMT_NORMAL			,RAK3172_CMD_ANSWER_OK		,RAK3172_CMD_ANSWER_OK 	,RAK3172_CMD_ANSWER_ERROR		,RAK3172_CMD_ANSWER_ERROR},//use
	{RAK3172_NJS	, AT_FMT_NORMAL			,RAK3172_NJS				,RAK3172_NJS 			,RAK3172_CMD_ANSWER_ERROR		,RAK3172_CMD_ANSWER_ERROR},//use
	{RAK3172_JOIN	, AT_FMT_NORMAL			,RAK3172_EVT_JOIN_OK		,RAK3172_EVT_JOIN_OK 	,RAK3172_CMD_ANSWER_ERROR		,RAK3172_EVT_JOIN_FAIL},//use //"+NSOSTR:1,101,1"
	{RAK3172_RSSI	, AT_FMT_NORMAL			,RAK3172_RSSI				,RAK3172_RSSI 			,RAK3172_CMD_ANSWER_ERROR		,RAK3172_CMD_ANSWER_ERROR},//use
	{RAK3172_SNR	, AT_FMT_NORMAL			,RAK3172_SNR				,RAK3172_SNR 			,RAK3172_CMD_ANSWER_ERROR		,RAK3172_CMD_ANSWER_ERROR},//use
	{RAK3172_SEND	, AT_FMT_NORMAL			,RAK3172_EVT_TX_DONE		,RAK3172_EVT_SEND_OK 	,RAK3172_CMD_ANSWER_ERROR		,RAK3172_EVT_SEND_FAIL},//use
	{RAK3172_SEND	, AT_FMT_NORMAL			,RAK3172_EVT_TX_DONE		,RAK3172_EVT_SEND_OK 		,RAK3172_CMD_ANSWER_ERROR		,RAK3172_EVT_SEND_FAIL},//use
	{RAK3172_CW		, AT_FMT_NORMAL			,RAK3172_CMD_ANSWER_OK		,RAK3172_CMD_ANSWER_OK 	,RAK3172_CMD_ANSWER_ERROR		,RAK3172_EVT_SEND_FAIL},//use
#endif
	/* BC95 socket */
}
;
/*===========================================================================

	                    Local Variable

===========================================================================*/
nw_maj_type nwstack[NWSTACK_SIZE];
static uint16_t  nwstack_pos = 0;
static  nw_maj_type state = NW_START_UP_S; 	

/*===========================================================================

                                Local Func.

===========================================================================*/
/*===========================================================================
FUNCTION ends_with

DESCRIPTION
str (기본 문자열)와 suffix (검사할 접미사)를 인자로 받음
DEPENDENCIES


SIDE EFFECTS

===========================================================================*/
static char* find_suffix_and_terminate(char *str, const char *suffix) {
    if (str == NULL || suffix == NULL) {
        return NULL;
    }

    int str_len = strnlen_s(str);
    int suffix_len = strnlen_s((char*)suffix);

    if (suffix_len == 0 || str_len < suffix_len) {
        return NULL; // 접미사가 비어 있거나, 문자열 길이가 접미사보다 짧은 경우
    }

    // 접미사가 시작될 수 있는 최소 위치를 계산합니다.
    char *start_pos = str + str_len - suffix_len;

    // 문자열의 끝부터 시작하여 접미사가 일치하는 위치를 찾습니다.
    while (start_pos >= str) {
        if (strncmp(start_pos, suffix, suffix_len) == 0) {
            *start_pos = '\0'; // 접미사 시작 지점을 문자열의 끝으로 만듭니다.
            return start_pos;
        }
        start_pos--;
    }

    return NULL; // 접미사를 찾지 못한 경우
}
/*===========================================================================

                               Shared Func.

===========================================================================*/

/*===========================================================================
FUNCTION invalid_si_req

DESCRIPTION

DEPENDENCIES


SIDE EFFECTS

===========================================================================*/
void invalid_si_req(int cmd)
{
	//net.at_buff[0] = 0x00;	// response data is none
	response_for_SI_req((uint8_t*)net.at_buff, MODEM_AT_SENDBUFF_MAX,(network_name_type)cmd, NETWORK_PROCESS_INVALID);
	//MSG_ERROR("Invalid CMD Response to SI(%dth cmd_f)", cmd, MSG_NONE, MSG_NONE);	
}

/*===========================================================================
FUNCTION network_response2state

DESCRIPTION
	SEND AT CMD
DEPENDENCIES

SIDE EFFECTS 

===========================================================================*/
void network_response2state(int cmd)
{
	messageput_network_common(cmd, false);
}
/*===========================================================================
FUNCTION set_modem_response

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void set_modem_response(network_name_type cmd, resp_func_type check_fun, int at_cmd, modem_at_cmd_direction direction, uint8_t notify)
{
	net.modem_resp.state_cmd = cmd;
	net.modem_resp.check_func = check_fun;

	net.modem_resp.at_cmd = at_cmd;
	net.modem_resp.dir = direction;
	
	net.modem_resp.notify = notify;
}
/*===========================================================================
FUNCTION search_strinstr_nextidx

DESCRIPTION
	return next index of cmp_str
DEPENDENCIES


SIDE EFFECTS

===========================================================================*/
char* nextptr_strstr(char* src_ptr, const char* cmp_str)
{
	uint32_t len = strnlen_s((char*)cmp_str);
	char* search_ptr;

	if ((search_ptr = strstr(src_ptr, cmp_str)) != NULL)
	{
		search_ptr += len;
		return search_ptr;
	}
	else
	{
		return NULL;
	}
}

/*===========================================================================
FUNCTION nw_state_push

DESCRIPTION

DEPENDENCIES


SIDE EFFECTS

===========================================================================*/
static void nw_state_push(nw_maj_type state)
{
	if (nwstack_pos >= NWSTACK_SIZE - 1)
	{
//		//NETWORK_MSG_DEBUG("NWstate stack full", MSG_NONE, MSG_NONE, MSG_NONE);

	}
	else
	{
		nwstack[nwstack_pos++] = state;
	}
}


/*===========================================================================
FUNCTION nw_state_pop

DESCRIPTION

DEPENDENCIES


SIDE EFFECTS

===========================================================================*/
static nw_maj_type nw_state_pop(void)
{
	if (nwstack_pos == 0)
	{
		/* nothing to get */
		return(NW_NOSTATE_S);
	}
	else
	{
		return(nwstack[--nwstack_pos]);
	}
}
void add_rw_at_cmd(char* inout, modem_at_cmd_direction dir, char read, char write)
{
	switch(dir)
	{
		case AT_DIR_READ:
			strncat(inout, &read,1);
			break;
		case AT_DIR_WRITE:
			strncat(inout, &write,1);
			break;
		case AT_DIR_NORMAL:
			/* not add character */
			break;
		default:
		break;
	}
}
void make_at_cmd_req_message(char* inout,int at_cmd, modem_at_cmd_direction dir, modem_used_type type, char* attach_msg )
{
	switch(type)
	{
		case NODEM_TYPE_BC95:
			if(AT_CMD[at_cmd].fmt == AT_FMT_DEFAULT)
			{
				strncat(inout, AT_CMD[at_cmd].cmd_str,strnlen_s((char*)AT_CMD[at_cmd].cmd_str));//+WSOCR
			}
			else
			{
				strncat(inout, BC95_STX, 3); //AT
				strncat(inout, AT_CMD[at_cmd].cmd_str,strnlen_s((char*)AT_CMD[at_cmd].cmd_str));//+WSOCR
				add_rw_at_cmd(inout, dir, BC95_READ_ETX, BC95_WRITE_ETX);//AT+WSOCR? or AT+WSOCR= or AT+WSOCR
			}
			break;
		case NODEM_TYPE_RAK3172:
#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172)
			/* 커맨드 생성 시에는 AT_DIR_READ와 같음.*/
			if(dir == AT_DIR_READ_SELF)
			{
				dir = AT_DIR_READ;
			}

			if(AT_CMD[at_cmd].fmt == AT_FMT_DEFAULT)
			{
				strncat(inout, AT_CMD[at_cmd].cmd_str, strnlen_s((char*)AT_CMD[at_cmd].cmd_str));//+NJS
			}
			else
			{
				strncat(inout, RAK3172_STX,3); //AT
				strncat(inout, AT_CMD[at_cmd].cmd_str, strnlen_s((char*)AT_CMD[at_cmd].cmd_str));//+NJS
				if(dir == AT_DIR_READ)
				{
					char add = '=';
					strncat(inout, &add, 1); // +NJS=
				}
				add_rw_at_cmd(inout, dir, RAK3172_READ_ETX, RAK3172_WRITE_ETX);//AT+NJS=? or AT+NJS= or AT+NJS
			}
#endif /*WIRELESS_MODEL_TYPE_RAK3172*/
			break;			
		default:
		break;
	}

	if( (attach_msg != NULL) && (dir == AT_DIR_WRITE) )
	{
		strncat(inout, (char*)attach_msg, strnlen_s((char*)attach_msg));// AT+NJS=0,test.woori-net.com,40001,1,1
	}

	strncat(inout, "\r", 2);// AT+NJS=0,test.woori-net.com,40001,1,1\r\n

}
/*===========================================================================
FUNCTION send_at_cmd

DESCRIPTION
	SEND AT CMD
DEPENDENCIES


SIDE EFFECTS

===========================================================================*/
bool send_at_cmd(network_name_type requested_cmd, int at_cmd, modem_at_cmd_direction dir, char* attach_msg, resp_func_type response_fun)
{

	/* UART init check */
	osDelay(1); // 타이머 콜백 방지용
	if(network_uart_init_status() != true)
	{	
		network_wakeup();
	}

	char cmd_buf[MODEM_ATTACH_BUFF_MAX] = {0,};
	bool status = false;
	modem_used_type type = get_modem_type();
	uint16_t len = 0;
	/* 모뎀 콜백 펑션 설정  */
	set_modem_response(requested_cmd, response_fun, at_cmd, dir, 0);

	/* 모뎀쪽으로 보낼 커맨드 생성 */
	make_at_cmd_req_message(cmd_buf, at_cmd, dir, type, attach_msg);

	len = strnlen_s(cmd_buf);

	NET_PRINT(TT_C_BLUE,"modemTx->%s",cmd_buf);
	/* 모뎀 종류에 맞춰서 데이터 전송 */
	if(uart_tx(DEF_USART1, DEF_CP_TTL, (uint8_t*)cmd_buf, len) == true)
	{
		status = true;
	}
	HAL_Delay(50);
	return status;
}
/*===========================================================================
FUNCTION check_normal_fmt_response

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
response_type check_normal_fmt_response(char* raw_data, char* inout, int at_cmd, modem_at_cmd_direction dir)
{
	modem_used_type type = get_modem_type();
	response_type status = RESP_NONE;
	char* ptr;
	switch (type)
	{
		case NODEM_TYPE_BC95:
		{
			switch (dir)
			{
				case AT_DIR_READ:
					{
						if ((ptr = strstr(raw_data, AT_CMD[at_cmd].resp_str)) != NULL)
						{
							safe_strncpy(inout, ptr);
							status = RESP_OK;
						}
						else
						if ((ptr = strstr(raw_data, AT_CMD[at_cmd].resp_2nd_str)) != NULL)
						{
							safe_strncpy(inout, ptr);
							status = RESP_OK;
						}
						else
						if ((strstr(raw_data, BC95_CMD_ANSWER_ERROR)) != NULL)
						{
							status = RESP_ERROR;
						}						
						else
						{
							status = RESP_NONE;
						}
					}
					break;

				case AT_DIR_WRITE:
					{
						if ((strstr(raw_data, AT_CMD[at_cmd].resp_str)) != NULL)
						{
							safe_strncpy(inout, raw_data);
							status = RESP_OK;
						}
						else
						if ((strstr(raw_data, AT_CMD[at_cmd].resp_2nd_str)) != NULL)
						{
							safe_strncpy(inout, raw_data);
							status = RESP_OK;
						}					
						else
						if ((strstr(raw_data, RAK3172_CMD_ANSWER_ERROR)) != NULL)
						{
							status = RESP_ERROR;
						}
						else
						{
							status = RESP_NONE;
						}
						
					}
					break;
				case AT_DIR_NORMAL:
					{
						if ((ptr = strstr(raw_data, AT_CMD[at_cmd].resp_str)) != NULL)
						{
							safe_strncpy(inout, raw_data);
							status = RESP_OK;
						}
						else
						if ((strstr(raw_data, AT_CMD[at_cmd].resp_2nd_str)) != NULL)
						{
							safe_strncpy(inout, raw_data);
							status = RESP_OK;
						}
						else						
						if ((strstr(raw_data, RAK3172_CMD_ANSWER_ERROR)) != NULL)
						{
							status = RESP_ERROR;
						}
						else
						{
							status = RESP_NONE;
						}
					}
					break;
				default:
					status = RESP_NONE;	// ignore check
				break;
			}
		}
		case NODEM_TYPE_RAK3172:
#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172)
		{
			switch (dir)
			{
				case AT_DIR_READ:
					{
						if ((ptr = strstr(raw_data, AT_CMD[at_cmd].resp_str)) != NULL)
						{
							safe_strncpy(inout, ptr);
							status = RESP_OK;
						}
						else
						if ((ptr = strstr(raw_data, AT_CMD[at_cmd].resp_2nd_str)) != NULL)
						{
							safe_strncpy(inout, ptr);
							status = RESP_OK;
						}						
						else if ((strstr(raw_data, RAK3172_BUSY_ERROR)) != NULL)
						{
							status = RESP_BUSY;
						}									
						else if ((strstr(raw_data, AT_CMD[at_cmd].resp_fail_str)) != NULL)
						{
							status = RESP_ERROR;
						}			
						else
						{
							status = RESP_NONE;
						}
					}
					break;
				case AT_DIR_WRITE:
					{
						if ((strstr(raw_data, AT_CMD[at_cmd].resp_str)) != NULL)
						{
							safe_strncpy(inout, raw_data);
							status = RESP_OK;
						}
						else
						if ((strstr(raw_data, AT_CMD[at_cmd].resp_2nd_str)) != NULL)
						{
							safe_strncpy(inout, raw_data);
							status = RESP_OK;
						}						
						else if ((strstr(raw_data, RAK3172_BUSY_ERROR)) != NULL)
						{
							status = RESP_BUSY;
						}			
						else if ((strstr(raw_data, AT_CMD[at_cmd].resp_fail_str)) != NULL)
						{
							status = RESP_ERROR;
						}
						else if ((strstr(raw_data, AT_CMD[at_cmd].resp_etc_fail_str)) != NULL)
						{
							status = RESP_ERROR;
						}						
						else
						{
							status = RESP_NONE;
						}
						
					}
					break;
				case AT_DIR_NORMAL:
					{
						if ((ptr = strstr(raw_data, AT_CMD[at_cmd].resp_str)) != NULL)
						{
							safe_strncpy(inout, raw_data);
							status = RESP_OK;
						}
						else
						if ((strstr(raw_data, AT_CMD[at_cmd].resp_2nd_str)) != NULL)
						{
							safe_strncpy(inout, raw_data);
							status = RESP_OK;
						}						
						else if ((strstr(raw_data, RAK3172_BUSY_ERROR)) != NULL)
						{
							status = RESP_BUSY;
						}							
						else if ((strstr(raw_data, AT_CMD[at_cmd].resp_fail_str)) != NULL)
						{
							status = RESP_ERROR;
						}				
						else
						{
							status = RESP_NONE;
						}
					}
					break;
				case AT_DIR_READ_SELF:
					{
						if ((ptr = strstr(raw_data, AT_CMD[at_cmd].cmd_str)) != NULL)
						{
							safe_strncpy(inout, ptr);
							status = RESP_OK;
						}
						else if ((strstr(raw_data, RAK3172_BUSY_ERROR)) != NULL)
						{
							status = RESP_BUSY;
						}									
						else if ((strstr(raw_data, AT_CMD[at_cmd].resp_fail_str)) != NULL)
						{
							status = RESP_ERROR;
						}		
						else
						{
							status = RESP_NONE;
						}
					}
					break;
				default:
					status = RESP_NONE;	// ignore check
				break;
			}
		}			
#endif /* #if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172) */
			default:
				break;
	}
	
	return status;
}
/*===========================================================================
FUNCTION normal_rsp_msg_handler

DESCRIPTION

DEPENDENCIES


SIDE EFFECTS

===========================================================================*/
bool normal_rsp_msg_handler(char* recvdata, char* inout)
{
	response_type resp = RESP_NONE;
	bool ret_val = false;
	if (AT_CMD[net.modem_resp.at_cmd].fmt < AT_FMT_RX_EXCEPT)
	{
		/* Normal Format!! */
		#if 1
		if(find_suffix_and_terminate(recvdata, "\r\n") != NULL)
		{
			// DBG_PRINT(TT_C_BLACK,"parsing enter:%s",recvdata);
			resp = check_normal_fmt_response(recvdata, inout, net.modem_resp.at_cmd, net.modem_resp.dir);
			// DBG_PRINT(TT_C_BLACK,"resp:%d, get data:%s",resp, inout);
		}
		else
		{
			resp = RESP_NONE;
		}
		#elif 0
		char *str_ptr;
		char *tok;
		str_ptr = recvdata;
		while((tok = strtok_r(str_ptr, "\r\n", &str_ptr)) != NULL)
		{
			if(tok != NULL)
			{
				resp = check_normal_fmt_response(tok, inout, net.modem_resp.at_cmd, net.modem_resp.dir);
				if(resp != RESP_NONE)
				{
					break;
				}
			}
		}
		#else
		resp = check_normal_fmt_response(recvdata, inout, net.modem_resp.at_cmd, net.modem_resp.dir);
		#endif
		switch (resp)
		{
			case RESP_NONE:			// This string is dummy string (Don't care msg)
				ret_val = false;
				break;

			case RESP_OK:
				{
					/* response processing in Network state machine */
					network_response2state(NETWORK_CMD_PROCESS_OK_E);
					// DBG_PRINT(TT_C_YELLOW,"RESP_OK");
				}
				ret_val = true;
				break;

			case RESP_ERROR:
			{
				network_response2state(NETWORK_CMD_PROCESS_NOTOK_E);
				ret_val = true;
				break;
			}
			case RESP_BUSY:
			{
				network_response2state(NETWORK_CMD_PROCESS_BUSY_E);
				ret_val = true;
			}
				break;

			default:
				break;
		}
	}
	return ret_val;
}
/*===========================================================================
FUNCTION whttp_rsp_msg_cb

DESCRIPTION
WHTTP=3 START를 하였을 때 발생하는 메시지를 관리하는 곳
DEPENDENCIES


SIDE EFFECTS

===========================================================================*/
bool whttp_rsp_msg_cb(char* recvdata, char* inout)
{
	bool ret_val = false;
	char* ptr = NULL;

	/* 비교할 대상 올때까지 대기, 안오면 타임아웃으로 에러 발생 시킬꺼임*/
	if(strnlen_s(net.compare_msg))
	{
		if ((ptr = strstr(recvdata, net.compare_msg)) != NULL)
		{
			safe_strncpy(inout, ptr); 
			network_response2state(NETWORK_CMD_PROCESS_OK_E);
			ret_val =  true;
		}
	}
	else
	{
		network_response2state(NETWORK_CMD_PROCESS_NOTOK_E);
		ret_val =  true;
	}	

	if ((ptr = strstr(recvdata, AT_CMD[net.modem_resp.at_cmd].resp_str)) != NULL)
	{
		/* 성공 메시지 */
	}
	else
	if ((ptr = strstr(recvdata, AT_CMD[net.modem_resp.at_cmd].resp_fail_str)) != NULL)
	{
		network_response2state(NETWORK_CMD_PROCESS_NOTOK_E);
		ret_val =  true;
	}
	else 
	if ((ptr = strstr(recvdata, AT_CMD[net.modem_resp.at_cmd].resp_etc_fail_str)) != NULL)
	{
		network_response2state(NETWORK_CMD_PROCESS_NOTOK_E);
		ret_val =  true;
	}
	else
	{
		/* exception */
	}

	return ret_val;
}
/*===========================================================================
FUNCTION normal_rsp_msg_handler

DESCRIPTION

DEPENDENCIES


SIDE EFFECTS

===========================================================================*/
bool socket_recv_msg_handler(char* recvdata, char* inout)
{
	char ptr[US1_RX_BUF_SIZE_MAX] = {0,};
	uint8_t modem_argc = 0;
	char **argv;
	bool ret_val = false;
	memcpy(ptr, recvdata, US1_RX_BUF_SIZE_MAX);
	modem_used_type type = get_modem_type();
	switch (type)
	{
		case NODEM_TYPE_BC95: // NSORF
		{
			/* 1,61.80.155.243,18899,5,3404010EF3,0 */ // index 6
			modem_resp_parsing(",\r\n", (char*)ptr, &modem_argc, &argv, NULL, 0);

			if(inout != NULL)
			{
				if(modem_argc >=6)
				{
					safe_strncpy(inout, argv[4]);//
					network_response2state(NETWORK_DATA_RECEIVE_E);
					ret_val = true;
					// DBG_PRINT(TT_C_MAGENTA,"socket_recv:%s",argv[4]);
				}
				else if(modem_argc >= 1)
				{
					for(uint8_t i=0; i < modem_argc; i++)
					{
						if(strstr("OK",argv[i]))
						{
							safe_strncpy(inout, argv[i]);
							network_response2state(NETWORK_WAIT_MSG_E);
							ret_val = true;
							break;
						}
					}
				}
			}				  				
		}
			break;
		default:
			break;
	}

	return ret_val;
}
/*===========================================================================
FUNCTION event_rsp_msg_handler

DESCRIPTION

DEPENDENCIES


SIDE EFFECTS

===========================================================================*/
bool event_rsp_msg_handler(char* recvdata, char* inout)
{
	response_type resp;
	bool ret_val = false;

	if ((strstr(recvdata, RAK3172_BOOT)) != NULL)
	{
		resp = RESP_OK;
	}
	else
	{
		resp = RESP_NONE;
	}
	switch (resp)
	{
		case RESP_NONE:			// This string is dummy string (Don't care msg)
			ret_val = false;
			break;

		case RESP_OK:
			{
				/* response processing in Network state machine */
				network_response2state(NETWORK_CMD_PROCESS_OK_E);
			}
			ret_val = true;
			break;
		default:
			break;
	}
	return ret_val;
}
/*===========================================================================
FUNCTION nw_do_event

DESCRIPTION
	Major State
DEPENDENCIES


SIDE EFFECTS

===========================================================================*/
void nw_do_event(int in_event)
{
	nw_maj_type new_state = NW_POP_S; 	// new state
	net.event = (network_name_type)in_event;
	do
	{
		switch (state)
		{
			//---------------------------------------------------
			case NW_START_UP_S:          // Main startup state
			//---------------------------------------------------
				//NETWORK_MSG_DEBUG("NW_START_UP_S", MSG_NONE, MSG_NONE, MSG_NONE);
				#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT)
				new_state = nwstate_startup();
				#elif (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172)
				// teraterm_debugPrintf(DBG_LV_INFO,__FILE__,__LINE__,TT_C_YELLOW,"NW_START_UP_S");
				new_state = nwstate_startup_lora();
				#endif
				break;

			//---------------------------------------------------
			case NW_IDLE_S:             // Main idle state
			//---------------------------------------------------
				#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT)
				new_state = nwstate_idle();
				#elif (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172)
				// teraterm_debugPrintf(DBG_LV_INFO,__FILE__,__LINE__,TT_C_YELLOW,"NW_IDLE_S");
				new_state = nwstate_idle_lora();
				#endif
				break;
				
			//---------------------------------------------------
			case NW_SOCKET_S:            // TCP & UDP Connect
			//---------------------------------------------------
//				//NETWORK_MSG_DEBUG("NW_SOCKET_S", MSG_NONE, MSG_NONE, MSG_NONE);
				#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT)
				new_state = nwstate_socket();
				#endif
				break;
			//---------------------------------------------------
			case NW_HTTP_S:            // HTTP/HTTPS Connect
			//---------------------------------------------------
//				//NETWORK_MSG_DEBUG("NW_HTTP_S", MSG_NONE, MSG_NONE, MSG_NONE);
				//new_state = nwstate_http();
				break;
			//---------------------------------------------------
			case NW_MQTT_S:            // MQTT/MQTTS(TLS) Connect
			//---------------------------------------------------
//				//NETWORK_MSG_DEBUG("NW_MQTT_S", MSG_NONE, MSG_NONE, MSG_NONE);
				//new_state = nwstate_off();
				break;				
			//---------------------------------------------------
			case NW_SMS_S:             // Send SMS
			//---------------------------------------------------
//				//NETWORK_MSG_DEBUG("NW_SMS_S", MSG_NONE, MSG_NONE, MSG_NONE);
				// new_state = nwstate_off();
				break;
			//---------------------------------------------------
			case NW_LORAWAN_S:             // Send LoRaWAN
			//---------------------------------------------------
				#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172)
				// teraterm_debugPrintf(DBG_LV_INFO,__FILE__,__LINE__,TT_C_YELLOW,"NW_LORAWAN_S");
				new_state = nwstate_lorawan();
				#endif
				break;				
			//---------------------------------------------------
			case NW_OFF_S:              // Power Off State
			//---------------------------------------------------
//				//NETWORK_MSG_DEBUG("NW_OFF_S", MSG_NONE, MSG_NONE, MSG_NONE);
				#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_NBIoT)
				new_state = nwstate_off();
				#elif (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172)
				new_state = nwstate_off();
				#endif
				break;

			//---------------------------------------------------
			default:
			//---------------------------------------------------
				new_state = NW_OFF_S;
//				//NETWORK_MSG_DEBUG("Bad state: 0x%x", state, MSG_NONE, MSG_NONE);
				break;
		}
		//  DBG_PRINT(TT_C_BLACK,"network_state:%d,new:%d",state, new_state);
		if (new_state == NW_POP_S)
		{
			state = nw_state_pop(); // pop prev state
			if (state == NW_NOSTATE_S)
			{
				/* when All pop, init state var */
				state = NW_START_UP_S;
				new_state = NW_NOSTATE_S;
				net.stmachine_run = false;
				net.modem_resp.check_func = NULL;
				if(net.netw_acqu)
				{
					net.netw_acqu = false;
				}
			}
		}
		else
		{
			if (new_state != NW_NOSTATE_S)
			{
				nw_state_push(state);				// save current state
				state = new_state;			// go to new state
			}
		}
	} while (new_state != NW_NOSTATE_S);
}


