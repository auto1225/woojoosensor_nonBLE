/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*


					SI_GET_INFO    C O D E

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
#define SI_THREAD_WAIT_FOR_SETTING_MS 1000 // si 우선순위가 높아서 값을 받아와도 다른 타스크로 천이를 못하므로 할 수 있는 시간을 줌
#define SI_GETINFO_RETRY_CNT_MAX 3

/* 기능 활성화/비활성화 */
// #define SI_GETINFO_TIME_S
/*===========================================================================

                         T Y P E   D E F

===========================================================================*/

/* minor states */
typedef enum
{
  	NONE_S,
  	ENTER_S,

	CNUM_S,
  	RSSI_S,
  	TIME_S,
	CGMR_S,
	NUESTATS_S,
  	EXIT_S
} min_type;




/*===========================================================================

                         Global Variable

===========================================================================*/
/*===========================================================================

                         Local Variable

===========================================================================*/
static min_type state = ENTER_S;   	// entry state
static min_type new_state;          // new state if any
static si_maj_type ret_state;      	// return state
static uint8_t retry_cnt;
static bool read_rssi;
static bool first_boot_check;
uint8_t module_fw_ver[6];//network module firmware version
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
/*===========================================================================
FUNCTION convert_to_two_byte

DESCRIPTION
	Minor State
DEPENDENCIES


SIDE EFFECTS

===========================================================================*/
typedef struct {
    unsigned char high;
    unsigned char low;
} TwoByte;
/*===========================================================================
FUNCTION convert_to_two_byte_RSRF

DESCRIPTION
DEPENDENCIES


SIDE EFFECTS

===========================================================================*/
TwoByte convert_to_two_byte_RSRF(char *s) 
{
    // 문자열을 정수로 변환
    int num = abs(atoi(s));

    // 자릿수 줄이기
    if (num >= 1000) {
        num = num / 10;
    } else if (num >= 100) {
        num = num / 10;
    }

    // 2바이트 변수로 변환
    TwoByte result;
    result.high = (num / 100) & 0xFF; // 상위 바이트 (100의 자리 이상)
    result.low = num % 100;           // 하위 바이트 (100의 자리 미만)

    return result;
}
/*===========================================================================
FUNCTION convert_to_two_byte_SNR_TXpower

DESCRIPTION
DEPENDENCIES


SIDE EFFECTS

===========================================================================*/
TwoByte convert_to_two_byte_SNR_TXpower(char *s) 
{
    TwoByte result;
    // 문자열을 정수로 변환
    int num = atoi(s);

    // 자릿수 줄이기
	if(num >= 0)
	{
		result.high = 0x00;
	}
	else
	{
		result.high = 0x01;
	}

	int abs_num = abs(num);

    if (abs_num >= 1000) {
        abs_num = abs_num / 10;
    } else if (abs_num >= 100) {
        abs_num = abs_num / 10;
    }

    result.low = abs_num % 100;           // 하위 바이트 (100의 자리 미만)

    return result;
}
/*===========================================================================

                        Shared Func.

===========================================================================*/
/*===========================================================================
FUNCTION hexToBCD

DESCRIPTION
DEPENDENCIES


SIDE EFFECTS

===========================================================================*/
uint8_t hexToBCD(uint8_t hex) 
{
    return ((hex / 10) << 4) | (hex % 10);
}
/*===========================================================================
FUNCTION BCDToHex

DESCRIPTION
DEPENDENCIES


SIDE EFFECTS

===========================================================================*/
uint8_t BCDToHex(uint8_t bcd)
{
    return ((bcd >> 4) * 10) + (bcd & 0x0F);
}
/*===========================================================================
FUNCTION nwstate_off

DESCRIPTION
	Minor State
DEPENDENCIES


SIDE EFFECTS

===========================================================================*/

si_maj_type si_getinfo(void)
{
	uint8_t modem_argc = 0;
	char **argv;
	//int si_event;
	ret_state = SI_NOSTATE_S;      //don't assume a return state
	new_state = state;
	while (new_state != NONE_S)
	{
		//si_event = si.event;
		state = new_state;
		new_state = NONE_S;
//		DBG_PRINT(TT_C_BLACK,"state:%d, Evt:%d,recv:%s",(int)state, (int)si.event,si.resp_buffer);
		switch (state)
		{
			//######################################################
			case ENTER_S:
			//######################################################
				//teraterm_debugPrintf(DBG_LV_NORMAL,__FILE__,__LINE__,NULL,"ENTER_S:%d", si_event);
				//SI_MSG_DEBUG("ENTER_S:%d", si_event, MSG_NONE, MSG_NONE);
				si.event = SI_SET_CMD_E;
				switch (si.req_cmd)
				{
					case SI_CNUM_F:
						new_state = CNUM_S;
						break;
					case SI_RSSI_F:
						new_state = RSSI_S;
						break;
					case SI_TIME_F:
						new_state = TIME_S;
						break;
					case SI_NUESTATS_F:
						new_state = NUESTATS_S;
						break;
					case SI_CGMR_F:
						new_state = CGMR_S;
						break;
					default:
						new_state = EXIT_S;
						si.event = SI_NONE_F;
						break;
				}
				break;

			//######################################################
			case CNUM_S:
			//######################################################
			{
				//teraterm_debugPrintf(DBG_LV_NORMAL,__FILE__,__LINE__,NULL,"CNUM_S:%d", si_event);
				switch (si.event)
				{
					case SI_SET_CMD_E:
						// messageput_network_common(NETWORK_CNUM_F, false);
						messageput_network_cmd_reqeust(NETWORK_CNUM_F,"1",NULL);
						break;
					case SI_RESPONSE_FROM_NETWORK_F:
						switch(si.nw_result)
						{
							case NETWORK_PROCESS_BUSY:
							case NETWORK_PROCESS_WAIT:
								break;
							case NETWORK_PROCESS_INVALID:
							case NETWORK_PROCESS_FAIL:
								/* ui 또는 alarm으로 실패 메시지 전송 */
								if(si.ui_req_check)
								{
									//ui_data_request_done(UI_CNUM_F,false,NULL);
								}
								ret_state = SI_POWER_OFF_S;
								state = EXIT_S;
								si.event = SI_NONE_F;
								break;

							case NETWORK_PROCESS_OK:
							{	
								/* +CGSN:490154203237511 */
								modem_resp_parsing(":\r\n", (char*)si.resp_buffer, &modem_argc, &argv, NULL, 0);
								/* ui 또는 alarm으로 성공 메시지 전송 */
								if(modem_argc >=1)
								{
									safe_strncpy(si.imei,argv[1]);
									retry_cnt = 0;
								}
								ret_state = SI_POWER_OFF_S;
								state = EXIT_S;
								si.event = SI_NONE_F;
							}
								break;
							default:
								break;
						}
						break;
					case SI_CMD_RSP_TIMEOUT_E:
						if(retry_cnt <= SI_GETINFO_RETRY_CNT_MAX)
						{
							/* 재 요청 */
							new_state = CNUM_S;							
							si.event = SI_SET_CMD_E;
							retry_cnt++;
							//teraterm_debugPrintf(DBG_LV_NORMAL,__FILE__,__LINE__,TT_C_RED,"retry cnt %d, timeout",retry_cnt);
						}
						else
						{
							retry_cnt = 0;
							ret_state = SI_POWER_OFF_S;
							state = EXIT_S;
							si.event = SI_NONE_F;
							//teraterm_debugPrintf(DBG_LV_NORMAL,__FILE__,__LINE__,TT_C_RED,"retry cnt max, timeout");
						}
						break;
					default:
						break;
				}
			}
				break;
			//######################################################
			case RSSI_S:
			//######################################################
			{
				switch (si.event)
				{
					case SI_SET_CMD_E:
						messageput_network_common(NETWORK_RSSI_F, false);
						break;
					case SI_RESPONSE_FROM_NETWORK_F:
						switch(si.nw_result)
						{
							case NETWORK_PROCESS_WAIT:
							case NETWORK_PROCESS_BUSY:
								break;
							case NETWORK_PROCESS_INVALID:
							case NETWORK_PROCESS_FAIL:
								/* ui 또는 alarm으로 실패 메시지 전송 */ 
								if(si.ui_req_check)
								{
									//ui_data_request_done(UI_RSSI_F,false,NULL);
								}
								ret_state = SI_POWER_OFF_S;
								state = EXIT_S;
								si.event = SI_NONE_F;
								break;

							case NETWORK_PROCESS_OK:
							{
								/*\r\n+CSQ:26,99\r\n*/
								modem_resp_parsing(":\",\r\n", (char*)si.resp_buffer, &modem_argc, &argv, NULL, 0);
								if(modem_argc >=2)
								{
									/* 감도가 0일 경우 다시 재 요청 */
									if(argv[1][0] == '0')
									{
										if(retry_cnt < SI_GETINFO_RETRY_CNT_MAX)
										{
											/* 재 요청 */
											new_state = RSSI_S;							
											si.event = SI_SET_CMD_E;
											retry_cnt++;
										}
										else
										{
											retry_cnt = 0;
											ret_state = SI_POWER_OFF_S;
											state = EXIT_S;
											si.event = SI_NONE_F;
										}
									}
									else
									{
										si.rssi = strtol(argv[1], NULL, 10);
										si.ber = strtol(argv[2], NULL, 10);
										retry_cnt = 0;
										ret_state = SI_POWER_OFF_S;
										state = EXIT_S;
										si.event = SI_NONE_F;
										read_rssi = true;
									}
								}								
							}
								break;
							default:
								break;
						}
						break;
					case SI_CMD_RSP_TIMEOUT_E:
						if(retry_cnt < SI_GETINFO_RETRY_CNT_MAX)
						{
							/* 재 요청 */
							new_state = RSSI_S;							
							si.event = SI_SET_CMD_E;
							retry_cnt++;
						}
						else
						{
							retry_cnt = 0;
							ret_state = SI_POWER_OFF_S;
							state = EXIT_S;
							si.event = SI_NONE_F;
						}
						break;				
					default:
						break;
				}
				/* 감도 읽기 종료 */
				if(ret_state == SI_POWER_OFF_S)
				{
					MainTask_evt_messageput(MAIN_NETWORK_RSSI_RESULT_F, 0, read_rssi, false, NULL);
					read_rssi = false;
				}
			}
				break;
			#if defined(SI_GETINFO_TIME_S)
			//######################################################
			case TIME_S:
			//######################################################
			//SI_MSG_DEBUG("TIME_S:%d", si_event, MSG_NONE, MSG_NONE);
			{
				switch (si.event)
				{
					case SI_SET_CMD_E:
						messageput_network_common(NETWORK_TIME_F, false);
						break;
					case SI_RESPONSE_FROM_NETWORK_F:
					{
						if(si.net_cmd == NETWORK_TIME_F)
						{
							switch(si.nw_result)
							{
								case NETWORK_PROCESS_BUSY:
								case NETWORK_PROCESS_WAIT:
									break;
								case NETWORK_PROCESS_INVALID:
								case NETWORK_PROCESS_FAIL:
									/* ui 또는 alarm으로 실패 메시지 전송 */ 
									if(retry_cnt < SI_GETINFO_RETRY_CNT_MAX)
									{
										/* 재 요청 */
										new_state = TIME_S;							
										si.event = SI_SET_CMD_E;
										retry_cnt++;
										//teraterm_debugPrintf(DBG_LV_NORMAL,__FILE__,__LINE__,TT_C_RED,"retry cnt %d, timeout",retry_cnt);
									}
									else
									{
										si.time_update = false;
										retry_cnt = 0;
										ret_state = SI_POWER_OFF_S;
										state = EXIT_S;
										si.event = SI_NONE_F;
										//teraterm_debugPrintf(DBG_LV_NORMAL,__FILE__,__LINE__,TT_C_RED,"retry cnt max, timeout");
									}									
									break;
								case NETWORK_PROCESS_OK:
								{
									/* +CCLK:18/11/09,05:36:42+32 */
									modem_resp_parsing("+/:\",\r\n", (char*)si.resp_buffer, &modem_argc, &argv, NULL, 0);
									/* ui 또는 alarm으로 성공 메시지 전송 */
									if(modem_argc >=7)
									{
										si.date.Year = atoi(argv[1]);
										si.date.Month = atoi(argv[2]);
										si.date.Date = atoi(argv[3]);
										si.time.Hours = atoi(argv[4]);
										si.time.Minutes = atoi(argv[5]);
										si.time.Seconds = atoi(argv[6]);
										si.date.WeekDay = RTC_WEEKDAY_MONDAY;
										si.time_update = true;
										set_time_update(si.date, si.time);
										// get_time_update((char*)origin,NULL,NULL);

									}
									ret_state = SI_POWER_OFF_S;
									state = EXIT_S;
									si.event = SI_NONE_F;
								}
									break;
								default:
									break;
							}
							break;
						}
						else
						{
//							net_cmd = si.net_cmd;
							//SI_MSG_DEBUG("TIME_S - UNKNOWN net_cmd:%d", net_cmd, MSG_NONE, MSG_NONE);
						}
					}
					case SI_CMD_RSP_TIMEOUT_E:
					{
						if(retry_cnt < SI_GETINFO_RETRY_CNT_MAX)
						{
							/* 재 요청 */
							new_state = TIME_S;							
							si.event = SI_SET_CMD_E;
							retry_cnt++;
							//teraterm_debugPrintf(DBG_LV_NORMAL,__FILE__,__LINE__,TT_C_RED,"retry cnt %d, timeout",retry_cnt);
						}
						else
						{
							retry_cnt = 0;
							ret_state = SI_POWER_OFF_S;
							state = EXIT_S;
							si.event = SI_NONE_F;
							//teraterm_debugPrintf(DBG_LV_NORMAL,__FILE__,__LINE__,TT_C_RED,"retry cnt max, timeout");
						}
					}
						break;				
					default:
						break;
				}				
			}
				break;	
#endif /* SI_GETINFO_TIME_S */
			//######################################################
			case CGMR_S:
			//######################################################
			{
				switch (si.event)
				{
					case SI_SET_CMD_E:
						messageput_network_common(NETWORK_CGMR_F, false);
						break;
					case SI_RESPONSE_FROM_NETWORK_F:
						switch(si.nw_result)
						{
							case NETWORK_PROCESS_WAIT:
							case NETWORK_PROCESS_BUSY:
								break;
							case NETWORK_PROCESS_INVALID:
							case NETWORK_PROCESS_FAIL:
								ret_state = SI_POWER_OFF_S;
								state = EXIT_S;
								si.event = SI_NONE_F;
								break;

							case NETWORK_PROCESS_OK:
							{
								/* 
								AT+CGMR

								SEBoot,V100R001C00SPC052

								PROTOCOL,V100R001C00SPC052

								APPLICATION,V100R001C00SPC052 // 뒤에 6자리만 파싱

								SEMain,V100R001C00SPC052

								RADIO,RF_020219_202403131959

								OK
								*/	
								modem_resp_parsing("\r\n", (char*)si.resp_buffer, &modem_argc, &argv, NULL, 0);
								if(modem_argc >=6)
								{
									uint8_t length = strnlen_s(argv[0]);
									if(length > 6)
									{
										module_fw_ver[0] = argv[0][length-6];
										module_fw_ver[1] = argv[0][length-5];
										module_fw_ver[2] = argv[0][length-4];
										module_fw_ver[3] = argv[0][length-3];
										module_fw_ver[4] = argv[0][length-2];
										module_fw_ver[5] = argv[0][length-1];
										ret_state = SI_POWER_OFF_S;
										state = EXIT_S;
										si.event = SI_NONE_F;										
									}
									else
									{
										new_state = CGMR_S;	
										si.event = SI_CMD_RSP_TIMEOUT_E;										
									}
								}	
								else
								{
									new_state = CGMR_S;	
									si.event = SI_CMD_RSP_TIMEOUT_E;
								}							
							}
								break;
							default:
								break;
						}
						break;
					case SI_CMD_RSP_TIMEOUT_E:
						if(retry_cnt < SI_GETINFO_RETRY_CNT_MAX)
						{
							/* 재 요청 */
							new_state = CGMR_S;							
							si.event = SI_SET_CMD_E;
							retry_cnt++;
						}
						else
						{
							retry_cnt = 0;
							ret_state = SI_POWER_OFF_S;
							state = EXIT_S;
							si.event = SI_NONE_F;
						}
						break;				
					default:
						break;
				}
			}
				break;
			//######################################################
			case NUESTATS_S:
			//######################################################
			{
				lguplus_qualityreport_type lguplus_qr={0,};
				switch (si.event)
				{
					case SI_SET_CMD_E:
						messageput_network_common(NETWORK_NUESTATS_F, false);
						break;
					case SI_RESPONSE_FROM_NETWORK_F:
						switch(si.nw_result)
						{
							case NETWORK_PROCESS_WAIT:
							case NETWORK_PROCESS_BUSY:
								break;
							case NETWORK_PROCESS_INVALID:
							case NETWORK_PROCESS_FAIL:
								ret_state = SI_POWER_OFF_S;
								state = EXIT_S;
								si.event = SI_NONE_F;
								break;

							case NETWORK_PROCESS_OK:
							{
								bool req_fail = true;
								char *modem_argv[30]={0,};
								modem_resp_parsing(":\r\n", (char*)si.resp_buffer, &modem_argc, NULL, modem_argv, 30);
								if(modem_argc >=27)
								{
									/* 첫 인덱스 찾기 */
									uint8_t idx = 0;
									for(uint8_t i=0; i < modem_argc; i++)
									{
										if(strstr(modem_argv[i],"Signal power"))
										{
											idx = i;
											break;
										}
									}
									/* 데이터 검증 */
									if(strstr(modem_argv[idx+26],"OK"))
									{
										/* 정상 확인 완료 */
										req_fail = false;
									}

									/* 데이터 저장 */
									if(req_fail == false)
									{
										lguplus_qr.msg_ver = 0x04;
										ascii2bin((char*)&si.cimi[5],&lguplus_qr.ctn[1]);
										lguplus_qr.power_uint = 0x00; // 00 //
										lguplus_qr.power_level[0] = hexToBCD((battery_percent_get() / 100));
										lguplus_qr.power_level[1] = hexToBCD((battery_percent_get() % 100));
										uint32_t cell_id = strtoul(modem_argv[idx+11], NULL, 10);
										lguplus_qr.cell_id[0] = ( (cell_id >> 24) & 0xFF); // 0x00
										lguplus_qr.cell_id[1] = ( (cell_id >> 16) & 0xFF); // 0x60
										lguplus_qr.cell_id[2] = ( (cell_id >> 8) & 0xFF); // 0xA6
										lguplus_qr.cell_id[3] = ( (cell_id >> 0) & 0xFF); // 0x0A
										TwoByte data;

										data = convert_to_two_byte_RSRF(modem_argv[idx+1]);
										lguplus_qr.rf_rsrp[0] = hexToBCD(data.high);
										lguplus_qr.rf_rsrp[1] = hexToBCD(data.low);
										data = convert_to_two_byte_SNR_TXpower(modem_argv[idx+15]);
										lguplus_qr.rf_sinr[0] = hexToBCD(data.high);
										lguplus_qr.rf_sinr[1] = hexToBCD(data.low);
										lguplus_qr.model_size = 8;  // 8
										char model_name[9] = "PEN95-01";
										memcpy(lguplus_qr.model_name,model_name,8);
										lguplus_qr.fw_ver_size = 13; // 13
										lguplus_qr.fw_ver[0] = CS_FIRMWARE_VERSION_LAST_PACKET[0];
										lguplus_qr.fw_ver[1] = CS_FIRMWARE_VERSION_LAST_PACKET[1];
										lguplus_qr.fw_ver[2] = CS_FIRMWARE_VERSION_LAST_PACKET[2];
										lguplus_qr.fw_ver[3] = CS_FIRMWARE_VERSION_LAST_PACKET[3];
										lguplus_qr.fw_ver[4] = CS_FIRMWARE_VERSION_LAST_PACKET[4];
										lguplus_qr.fw_ver[5] = CS_FIRMWARE_VERSION_LAST_PACKET[5];
										lguplus_qr.fw_ver[6] = '/';//구분자
										lguplus_qr.fw_ver[7] = module_fw_ver[0];
										lguplus_qr.fw_ver[8] = module_fw_ver[1];
										lguplus_qr.fw_ver[9] = module_fw_ver[2];
										lguplus_qr.fw_ver[10] = module_fw_ver[3];
										lguplus_qr.fw_ver[11] = module_fw_ver[4];
										lguplus_qr.fw_ver[12] = module_fw_ver[5];
										data = convert_to_two_byte_SNR_TXpower(modem_argv[idx+5]);
										lguplus_qr.tx_power[0] = hexToBCD(data.high);
										lguplus_qr.tx_power[1] = hexToBCD(data.low);
										lguplus_qr.gps_used = 0x00; //미탑재 : 00
										lguplus_qr.neighboe_cell_id_size = 0x04; // 04 값  고정
										uint32_t cell_id_pci = strtoul(modem_argv[idx+19], NULL, 10);
										lguplus_qr.neighboe_cell_id_pci[0] = ( (cell_id_pci >> 24) & 0xFF); // 0x00
										lguplus_qr.neighboe_cell_id_pci[1] = ( (cell_id_pci >> 16) & 0xFF); // 0x60
										lguplus_qr.neighboe_cell_id_pci[2] = ( (cell_id_pci >> 8) & 0xFF); // 0xA6
										lguplus_qr.neighboe_cell_id_pci[3] = ( (cell_id_pci >> 0) & 0xFF); // 0x0A
										
										/* // HEX//  첫 부팅시 : 01 00 01 01   24시간마다 전송 시 : 01 00 01 00  */
										if(first_boot_check == false)
										{
											first_boot_check = true;
											/* 첫 부팅 */
											lguplus_qr.ue_info = 0b01000011;
										}
										else
										{
											/* 주기 전송 */
											lguplus_qr.ue_info = 0b01000010;
										}
										lguplus_qr.port_info[0]= 0;
										lguplus_qr.port_info[1]= 0;
										lguplus_qr.port_info[2]= 0;
										lguplus_qr.reserved[0]= 0xF1;
										lguplus_qr.reserved[1]= 0xF1;
										lguplus_qr.reserved[2]= 0xF1;
										set_lguplus_qualityreport(lguplus_qr);

										/* 예외처리 공간 */
										if(cell_id == 0xFFFFFFFF)
										{
											req_fail = true;
										}
										else
										{
											req_fail = false;
											uint32_t rsrp = (BCDToHex(lguplus_qr.rf_rsrp[0])*100) + BCDToHex(lguplus_qr.rf_rsrp[1]);
											MainTask_common_data_messageput(MAIN_NETWORK_NUESTATS_RESULT_F, true, rsrp);
										}
										
//										char test_databuf[256]={0,};
//										uint16_t tes_length = 0;
//										uint16_t test_len = sizeof(lguplus_qualityreport_type);
//										tes_length = bin2ascii((uint8_t*)&lguplus_qr, (char*)test_databuf,test_len);
//										DBG_PRINT(TT_C_MAGENTA,"%s",test_databuf);
									}
								}
								else
								{
									req_fail = true;
								}				

								if(req_fail)
								{
									if(retry_cnt < SI_GETINFO_RETRY_CNT_MAX)
									{
										/* 재 요청 */
										new_state = NUESTATS_S;							
										si.event = SI_SET_CMD_E;
										retry_cnt++;
									}
									else
									{
										retry_cnt = 0;
										ret_state = SI_POWER_OFF_S;
										state = EXIT_S;
										si.event = SI_NONE_F;
									}
								}
								else
								{
									retry_cnt = 0;
									ret_state = SI_POWER_OFF_S;
									state = EXIT_S;
									si.event = SI_NONE_F;
								}
							}
								break;
							default:
								break;
						}
						break;
					case SI_CMD_RSP_TIMEOUT_E:
						if(retry_cnt < SI_GETINFO_RETRY_CNT_MAX)
						{
							/* 재 요청 */
							new_state = RSSI_S;							
							si.event = SI_SET_CMD_E;
							retry_cnt++;
							//teraterm_debugPrintf(DBG_LV_NORMAL,__FILE__,__LINE__,TT_C_RED,"retry cnt %d, timeout",retry_cnt);
						}
						else
						{
							retry_cnt = 0;
							ret_state = SI_POWER_OFF_S;
							state = EXIT_S;
							si.event = SI_NONE_F;
							//teraterm_debugPrintf(DBG_LV_NORMAL,__FILE__,__LINE__,TT_C_RED,"retry cnt max, timeout");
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
				//SI_MSG_DEBUG("EXIT_S:%d", si_event, MSG_NONE, MSG_NONE);

				/* power off */
				state = ENTER_S;
				ret_state = SI_POP_S;
				break;

			//######################################################      				
			default:
			//######################################################      							
				new_state = EXIT_S;
				break;

		}
	}
	return ret_state;
}




