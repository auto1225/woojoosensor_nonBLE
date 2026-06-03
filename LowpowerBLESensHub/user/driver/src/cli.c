#if 1
/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*


					CLI    C O D E

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

    Copyright (c) 2023 by Kevinlab INCORPORATED.
    All Rights Reserved.
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/
#include "user_common.h"

/* <EJECT> */
/*===========================================================================
						EDIT HISTORY FOR MODULE

$Header:   thtimer.h

when           who     what, where, why
--------       ---     ----------------------------------------------------------

===========================================================================*/


/* <EJECT> */
/*===========================================================================

                        INCLUDE FILES FOR MODULE

===========================================================================*/
/* Every thread including : except main thread */
#include "user_common.h"
/*===========================================================================

								Shared Func.

===========================================================================*/
/*===========================================================================

                            M A C R O 

===========================================================================*/
#define CLI_CMD_DELIM_CHARS     "=,:\r\n"//"=\",:\r\n"
#define CLI_CMD_STR_SIZE 15
#define CLI_BUF_SIZE MAX_RECV_DEBUGMSG_LEN
#define CLI_ARGC_SIZE_MAX 20
/*===========================================================================

                        T Y P E   D E F

===========================================================================*/
typedef enum
{
  // CLI_CMD_HELP            ,
  CLI_CMD_ERASEALL        ,
  CLI_CMD_NET_RD    ,  
  CLI_CMD_NET_WR    ,
  CLI_CMD_FWVER_RD  ,
  CLI_CMD_REBOOT          ,
  CLI_CMD_IMEI_RD         , // cnum
  CLI_CMD_LORASET1_RD ,
  CLI_CMD_LORASET1_WR ,
  CLI_CMD_A121_RD ,
  CLI_CMD_A121_WR ,
  CLI_CMD_ACTIVATION_RD ,
  CLI_CMD_ACTIVATION_WR ,
  CLI_CMD_FWUPDATE,
  CLI_CMD_DATASEND,
  CLI_CMD_DEBUG_RD,
  CLI_CMD_DEBUG_WR,
  CLI_CMD_RSSI_RD,
  CLI_CMD_BAT_RD,
  CLI_CMD_LGUPLUS_QR_NET_RD    ,  
  CLI_CMD_LGUPLUS_QR_NET_WR    ,
  // CLI_CMD_WAKEUP_WR,
  CLI_CMD_DFWUPDATE,
  // CLI_CMD_LGUPLUS_M2M_NET_RD    ,  
  // CLI_CMD_LGUPLUS_M2M_NET_WR    ,  
  CLI_CMD_LGUPLUS_M2M_INFO_RD    ,  
  CLI_CMD_LGUPLUS_M2M_INFO_WR    ,   
  CLI_CMD_MODE_RD,
  CLI_CMD_MODE_WR,
  CLI_CMD_PIN_WR,
  CLI_CMD_BLESCAN, // [BLE-VEHICLE-ID]
  CLI_CMD_VEHSCAN, // [BLE-VEHICLE-ID] 점유트리거와 동일한 1회 캡처(테스트용)

  CLI_CMD_MAX
} cli_cmd_index_t;

typedef struct
{
  const char* cmd_str_ptr;
  bool (*cmd_func)(uint8_t argc, const char **argv);
} cli_cmd_t;
/*===========================================================================

                            Variable

===========================================================================*/

const char cmd_str[CLI_CMD_MAX][CLI_CMD_STR_SIZE]=
{
//  "HELP",
  "CS+ERASEALL",
  "CS+NET?",  
  "CS+NET",//CS+NET=
  "CS+FWVER?",
  "CS+REBOOT",
  "CS+IMEI?",
  "CS+LORASET1?",//CS+NET=
  "CS+LORASET1",//CS+NET=
  "CS+A121?",//CS+NET=
  "CS+A121",//CS+NET=
  "CS+ACTIVATION?",//CS+NET=
  "CS+ACTIVATION",
  "CS+FWUPDATE",
  "CS+DATASEND",
  "CS+DEBUG?",
  "CS+DEBUG",
  "CS+RSSI?",
  "CS+BAT?",
  "CS+LGUPQRNET?",
  "CS+LGUPQRNET",
//  "CS+WAKEUP",
  "CS+DFWUPDATE",
//  "CS+LGUPM2MNET?",
//  "CS+LGUPM2MNET",
  "CS+LGUPM2MI?",
  "CS+LGUPM2MI",
  "CS+MODE?",
  "CS+MODE",
  "CS+PIN",
  "CS+BLESCAN",
  "CS+VEHSCAN"
};

static cli_cmd_t cli_cmd_func[CLI_CMD_MAX];
static char    *cli_argv[CLI_ARGC_SIZE_MAX];
static char     cli_buf[CLI_BUF_SIZE];

static uint16_t cli_argc = 0;
static uint8_t   cli_cmd_count = 0;
static nv_setting_value_type setval;
static uint32_t addr;
static uint32_t setval_size;
/*===========================================================================

                        Private function

===========================================================================*/
static void string_rm_quote(char* inout);

/*===========================================================================

                                Local Func.

===========================================================================*/
/*===========================================================================
FUNCTION cliAdd

DESCRIPTION
DEPENDENCIES
SIDE EFFECTS

===========================================================================*/
bool cliAdd(cli_cmd_index_t index, bool (*cmd_func)(uint8_t argc, const char **argv))
{
  if (cli_cmd_count >= CLI_CMD_MAX)
    return false;

  cli_cmd_func[cli_cmd_count].cmd_str_ptr = cmd_str[index];

  if(cmd_func != NULL)
  {
    cli_cmd_func[cli_cmd_count].cmd_func = cmd_func;
  }
  cli_cmd_count++;

  return true;
}
/*===========================================================================
FUNCTION string_rm_quote

DESCRIPTION
콤마 제거 함수 
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
static void string_rm_quote(char* inout)
{	
	char backup[128] = {0,};
	int len = 0;
	int idx = 0, inout_idx = 0;

	len = strnlen_s(inout);
	strncpy(backup,inout,len);
	memset(inout,0,len);
	for(idx = 0; idx < len; idx++)
	{
		if(backup[idx] != '\"')
		{
			inout[inout_idx++] = backup[idx];
		}
	}
}
/*===========================================================================
FUNCTION safe_strncpy

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void safe_strncpy(char *dest, char *src)
{	
	int len = 0;
	len = strnlen_s(src);
	strncpy(dest,src,len);
  dest[len] = '\0';
}
/*===========================================================================
FUNCTION strnlen_s

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
uint32_t strnlen_s(char *str) 
{
    uint32_t len = 0;
    uint32_t max_len = MODEM_ATTACH_BUFF_MAX;
    while (len < max_len && str[len] != '\0') 
    {
        len++;
    }
    return len;
}
/*===========================================================================
FUNCTION copy_last_n_chars

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool copy_last_n_chars(char *dest, uint32_t dest_size, char *source, int n) 
{
    // 소스 문자열 길이 계산
    uint32_t len = strnlen_s(source);

    // 복사할 길이가 소스 문자열 길이보다 길다면 n을 소스 문자열 길이로 조정
    if (len < n) 
    {
        n = len;
    }

    // 복사할 데이터의 길이가 목적 버퍼의 크기보다 큰지 확인
    if (n + 1 > dest_size) 
    {
        return false;
    }

    // 문자열 복사
    strncpy(dest, source + len - n, n);
    dest[n] = '\0'; // null 문자 추가

    return true;
}
/*===========================================================================
FUNCTION cliHelp

DESCRIPTION
DEPENDENCIES
SIDE EFFECTS

===========================================================================*/
bool cliHelp(uint8_t argc, const char **argv)
{
  bool status = true;
  CLI_PRINT("-----------------------\r\n");
  for (int i=0; i<cli_cmd_count; i++)
  {
    CLI_PRINT("%d.%s\r\n",(i+1), cli_cmd_func[i].cmd_str_ptr);
    osDelay(30);
    // HAL_Delay(1);
  }
  CLI_PRINT("-----------------------\r\n");

  return status;
}
/*===========================================================================
FUNCTION cli_eraseall

DESCRIPTION
DEPENDENCIES
SIDE EFFECTS

===========================================================================*/
bool cli_eraseall(uint8_t argc, const char **argv)
{
  bool status = false;
  status = nv_flash_erase(addr, setval_size);
  if(status)
  {
    status = nv_flash_init();
  }
  return status;
}
/*===========================================================================
FUNCTION cli_net_rd

DESCRIPTION
DEPENDENCIES
SIDE EFFECTS

===========================================================================*/
bool cli_net_rd(uint8_t argc, const char **argv)
{
  bool status = false;

  status = nv_flash_read(addr, (uint8_t *)&setval, setval_size);
  if(status == true)
  {
    CLI_PRINT("+NET:\"%s\",\"%s\"\r\n",(char*)setval.net.host, (char*)setval.net.port);
  }  

  return status;
}
/*===========================================================================
FUNCTION cli_net_wr

DESCRIPTION
DEPENDENCIES
SIDE EFFECTS

===========================================================================*/
bool cli_net_wr(uint8_t argc, const char **argv)
{
  bool status = false;  
  si_info_var_type get_si={0,};
  if(argc < 2)
  {
    return status;
  }

  if(nv_flash_read(addr, (uint8_t *)&setval, setval_size))
  {
    get_si_info_var(&get_si);

    strncpy((char*)setval.net.host, argv[0], FLASH_NETWORK_GROUP_HOST_SIZE - 1);
    setval.net.host[FLASH_NETWORK_GROUP_HOST_SIZE - 1] = '\0'; // null-terminate
    strncpy((char*)setval.net.port, argv[1], FLASH_NETWORK_GROUP_PORT_SIZE - 1);
    setval.net.port[FLASH_NETWORK_GROUP_PORT_SIZE - 1] = '\0'; // null-terminate 
    string_rm_quote((char*)setval.net.host);
    string_rm_quote((char*)setval.net.port);  
    status = nv_flash_write(addr, (uint8_t *)&setval, setval_size);
    if(status == true)
    {
      /* si 정보 업데이트 */
      memcpy(&get_si.net,&setval.net,sizeof(nv_network_group_type));
      set_si_info_var(get_si);
      CLI_PRINT("+NET:\"%s\",\"%s\"\r\n",(char*)get_si.net.host, (char*)get_si.net.port);
    }  
  }
  return status;
}
/*===========================================================================
FUNCTION cli_fwver_rd

DESCRIPTION
DEPENDENCIES
SIDE EFFECTS

===========================================================================*/
bool cli_fwver_rd(uint8_t argc, const char **argv)
{
  CLI_PRINT("CS+FWVER=%s%s,%s\r\n",CS_FIRMWARE_VERSION_FIRST,CS_FIRMWARE_VERSION_LAST_PACKET,CS_PRODUCT_NAME);
  return true;
}
/*===========================================================================
FUNCTION cli_fwver_rd

DESCRIPTION
DEPENDENCIES
SIDE EFFECTS

===========================================================================*/
bool cli_reboot(uint8_t argc, const char **argv)
{
  CLI_PRINT("%sSw reset%s\r\n",TT_C_RED,TT_C_BLACK);
  // system_reset_count_print(SYSTEM_RESET_COUNT_MS);
  system_reset_with_resetcode(SYSRST_CLI_RST);
  return true;
}
/*===========================================================================
FUNCTION cli_IMEI_rd

DESCRIPTION
DEPENDENCIES
SIDE EFFECTS

===========================================================================*/
bool cli_IMEI_rd(uint8_t argc, const char **argv)
{
  CLI_PRINT("+IMEI=%s,%s,%s\r\n",si.imei,si.cimi,si.nccid);
  return true;
}
/*===========================================================================
FUNCTION cli_loraset1_rd

DESCRIPTION
DEPENDENCIES
SIDE EFFECTS

===========================================================================*/
bool cli_loraset1_rd(uint8_t argc, const char **argv)
{
  bool status = false;

  status = nv_flash_read(addr, (uint8_t *)&setval, setval_size);
  if(status == true)
  {
    CLI_PRINT("+LORASET1:\"%s\",\"%s\",\"%s\"\r\n",(char*)setval.lora.deveui, (char*)setval.lora.appeui, (char*)setval.lora.appkey);
  }  

  return status;
}
/*===========================================================================
FUNCTION cli_loraset1_wr

DESCRIPTION
DEPENDENCIES
SIDE EFFECTS

===========================================================================*/
bool cli_loraset1_wr(uint8_t argc, const char **argv)
{
  bool status = false;  
  uint8_t error_cnt = 0;
  si_info_var_type get_si={0,};
  if(argc < 3)
  {
    return status;
  }
  if(nv_flash_read(addr, (uint8_t *)&setval, setval_size))
  {
    get_si_info_var(&get_si);

    safe_strncpy((char*)setval.lora.deveui,(char*)argv[0]);
    safe_strncpy((char*)setval.lora.appeui,(char*)argv[1]);
    safe_strncpy((char*)setval.lora.appkey,(char*)argv[2]);
    string_rm_quote((char*)setval.lora.deveui);
    string_rm_quote((char*)setval.lora.appeui);  
    string_rm_quote((char*)setval.lora.appkey);
    if(strnlen_s(setval.lora.deveui) != CS_LORA_DEVEUI_SIZE)
    {
      error_cnt++;
    }
    
    if(strnlen_s(setval.lora.appeui) != CS_LORA_APPEUI_SIZE)
    {
      error_cnt++;
    } 
    if(strnlen_s(setval.lora.appkey) != CS_LORA_APPKEY_SIZE)
    {
      error_cnt++;
    }

    if(error_cnt == 0)
    {
      status = nv_flash_write(addr, (uint8_t *)&setval, setval_size);
    }

    if(status == true)
    {
      /* si 정보 업데이트 */
      memcpy(&get_si.lora,&setval.lora,sizeof(nv_lora_group_type));
      set_si_info_var(get_si);
      CLI_PRINT("+LORASET1:\"%s\",\"%s\",\"%s\"\r\n",(char*)get_si.lora.deveui, (char*)get_si.lora.appeui, (char*)get_si.lora.appkey);
      net.module_init = false;
      MainTask_common_messageput(MAIN_NETWORK_SEND_F);
    }  

  }
  return status;
}
/*===========================================================================
FUNCTION cli_a121_rd

DESCRIPTION
DEPENDENCIES
SIDE EFFECTS

===========================================================================*/
bool cli_a121_rd(uint8_t argc, const char **argv)
{
  bool status = false;

  status = nv_flash_read(addr, (uint8_t *)&setval, setval_size);
  if(status == true)
  {
    CLI_PRINT("+A121:%d,%d\r\n",(int)setval.sens.a121.thresh_hold, (int)setval.sens.a121.period);
  }  

  return status;
}
/*===========================================================================
FUNCTION cli_a121_wr

DESCRIPTION
DEPENDENCIES
SIDE EFFECTS

===========================================================================*/
bool cli_a121_wr(uint8_t argc, const char **argv)
{
  bool status = false;  
  sensor_info_var_type get_sens={0,};
  if(argc < 2)
  {
    return status;
  }
  if(nv_flash_read(addr, (uint8_t *)&setval, setval_size))
  {
    get_sens_info_var(&get_sens);

    setval.sens.a121.thresh_hold = atoi(argv[0]);
    setval.sens.a121.period = atoi(argv[1]);

    if((setval.sens.a121.thresh_hold >= A121_DEFAULT_THRESHOLD_MIN) && (setval.sens.a121.thresh_hold <= A121_DEFAULT_THRESHOLD_MAX))
    {
      status = true;
    }
    else
    {
      setval.sens.a121.period = A121_DEFAULT_THRESHOLD;
      status = false;
    }

    if((setval.sens.a121.period >= 1) && (setval.sens.a121.period <= A121_DEFAULT_PERIOD_MAX))
    {
      status = true;
    }
    else
    {
      setval.sens.a121.period = A121_DEFAULT_PERIOD;
      status = false;
    }

    if(status)
    {
      status = nv_flash_write(addr, (uint8_t *)&setval, setval_size);
    }
    
    if(status == true)
    {
      /* si 정보 업데이트 */
      memcpy(&get_sens.a121, &setval.sens.a121,sizeof(nv_sensor_a121_group_type));
      set_sens_info_var(get_sens); 
      a121_setval_read(&get_sens.a121.thresh_hold, &get_sens.a121.period);
//      rtc_set_periodic_wakeup((uint32_t)(get_sens.a121.period * 1000));
      SensorTask_common_messageput(SENSOR_INIT_F, false);
      CLI_PRINT("+A121:%d,%d\r\n",(int)setval.sens.a121.thresh_hold, (int)setval.sens.a121.period);
    }  
  }
  return status;
}
/*===========================================================================
FUNCTION cli_activation_rd

DESCRIPTION
DEPENDENCIES
SIDE EFFECTS

===========================================================================*/
bool cli_activation_rd(uint8_t argc, const char **argv)
{
  bool status = false;

  status = nv_flash_read(addr, (uint8_t *)&setval, setval_size);
  if(status == true)
  {
    CLI_PRINT("+ACTIVATION:%X\r\n",(int)setval.gen.act_magic_num);
  }  

  return status;
}
/*===========================================================================
FUNCTION cli_activation_wr

DESCRIPTION
DEPENDENCIES
SIDE EFFECTS

===========================================================================*/
bool cli_activation_wr(uint8_t argc, const char **argv)
{
  bool status = false;
  if(argc < 1)
  {
    return status;
  }
  if(nv_flash_read(addr, (uint8_t *)&setval, setval_size))
  {
    /* hexString자리수 검사 */
    if( (strnlen_s((char*)argv[0]) % 2) != 0 )
    {
      return status;
    }
    setval.gen.act_magic_num = strtoul(argv[0], NULL, 16);
    status = nv_flash_write(addr, (uint8_t *)&setval, setval_size);
    if(status == true)
    {
      common.act_magic_num = setval.gen.act_magic_num;//CS_ACTIVATION_MAGICNUMBER;
      MainTask_common_messageput(MAIN_ACTIVATION_F);
      CLI_PRINT("+ACTIVATION:%X\r\n",(int)setval.gen.act_magic_num);
    }  
  }
  return status;
}
/*===========================================================================
FUNCTION cli_fwupdate

DESCRIPTION
DEPENDENCIES
SIDE EFFECTS

===========================================================================*/
bool cli_fwupdate(uint8_t argc, const char **argv)
{
  bool status = true;
  // CLI_PRINT("+ACTIVATION:%X\r\n",(int)setval.gen.act_magic_num);
  MainTask_common_messageput(MAIN_FWUPDATE_INIT_F);
  return status;
}
/*===========================================================================
FUNCTION cli_datasend

DESCRIPTION
DEPENDENCIES
SIDE EFFECTS

===========================================================================*/
bool cli_datasend(uint8_t argc, const char **argv)
{
  bool status = true;
  MainTask_common_messageput(MAIN_NETWORK_SEND_F);
  return status;
}
/*===========================================================================
FUNCTION cli_debug_rd

DESCRIPTION
DEPENDENCIES
SIDE EFFECTS

===========================================================================*/
bool cli_debug_rd(uint8_t argc, const char **argv)
{
  bool status = true;
  CLI_PRINT("+DEBUG:%d\r\n",debug_level_set);
  return status;
}
/*===========================================================================
FUNCTION cli_debug_rd

DESCRIPTION
DEPENDENCIES
SIDE EFFECTS

===========================================================================*/
bool cli_debug_wr(uint8_t argc, const char **argv)
{
  bool status = false;  
  if(argc < 1)
  {
    return status;
  }

  if(argv[0][0] >= '0')
  {
    debug_level debug;
    debug = (debug_level)(argv[0][0] - '0');
    if(debug <= DBG_LV_DISABLE)
    {
      debug_level_set = debug;
      status = true;
    }
  }
  if(status == true)
  {
    CLI_PRINT("+DEBUG:%d\r\n",debug_level_set);
  }  
  return status;
}
/*===========================================================================
FUNCTION cli_rssi_rd

DESCRIPTION
DEPENDENCIES
SIDE EFFECTS

===========================================================================*/
bool cli_rssi_rd(uint8_t argc, const char **argv)
{
  bool status = true;
  MainTask_common_messageput(MAIN_NETWORK_RSSI_F);
  return status;
}
/*===========================================================================
FUNCTION cli_bat_rd

DESCRIPTION
DEPENDENCIES
SIDE EFFECTS

===========================================================================*/
bool cli_bat_rd(uint8_t argc, const char **argv)
{
  bool status = true;
  messageput_io_common(IO_BATTERY_READ_F, false);
  return status;
}
/*===========================================================================
FUNCTION cli_lguplus_qr_net_rd

DESCRIPTION
DEPENDENCIES
SIDE EFFECTS

===========================================================================*/
bool cli_lguplus_qr_net_rd(uint8_t argc, const char **argv)
{
  bool status = false;

  status = nv_flash_read(addr, (uint8_t *)&setval, setval_size);
  if(status == true)
  {
    CLI_PRINT("+LGUPQRNET:\"%s\",\"%s\"\r\n",(char*)setval.lg.qr.host, (char*)setval.lg.qr.port);
  }  

  return status;
}
/*===========================================================================
FUNCTION cli_lguplus_qr_net_wr

DESCRIPTION
DEPENDENCIES
SIDE EFFECTS

===========================================================================*/
bool cli_lguplus_qr_net_wr(uint8_t argc, const char **argv)
{
  bool status = false;  
  si_info_var_type get_si={0,};
  if(argc < 2)
  {
    return status;
  }

  if(nv_flash_read(addr, (uint8_t *)&setval, setval_size))
  {
    get_si_info_var(&get_si);

    strncpy((char*)setval.lg.qr.host, argv[0], FLASH_NETWORK_GROUP_HOST_SIZE - 1);
    setval.lg.qr.host[FLASH_NETWORK_GROUP_HOST_SIZE - 1] = '\0'; // null-terminate
    strncpy((char*)setval.lg.qr.port, argv[1], FLASH_NETWORK_GROUP_PORT_SIZE - 1);
    setval.lg.qr.port[FLASH_NETWORK_GROUP_PORT_SIZE - 1] = '\0'; // null-terminate 
    string_rm_quote((char*)setval.lg.qr.host);
    string_rm_quote((char*)setval.lg.qr.port);  
    status = nv_flash_write(addr, (uint8_t *)&setval, setval_size);
    if(status == true)
    {
      /* si 정보 업데이트 */
      memcpy(&get_si.lg.qr,&setval.lg.qr,sizeof(nv_network_group_type));
      set_si_info_var(get_si);
      CLI_PRINT("+LGUPQRNET:\"%s\",\"%s\"\r\n",(char*)get_si.lg.qr.host, (char*)get_si.lg.qr.port);
    }  
  }
  return status;
}
/*===========================================================================
FUNCTION cli_wakeup_wr

DESCRIPTION
DEPENDENCIES
SIDE EFFECTS

===========================================================================*/
bool cli_wakeup_wr(uint8_t argc, const char **argv)
{
  uint32_t sec = 0;
  bool status = false;  
  if(argc < 1)
  {
    return status;
  }

  sec = atoi(argv[0]);
  status = true;
  MainTask_sch_evt_messageput(SEI_ONCE_WAKEUP, status, sec);

  if(status == true)
  {
    CLI_PRINT("+WAKEUP:%d\r\n",(int)sec);
  }  
  return status;
}
/*===========================================================================
FUNCTION cli_dfwupdate

DESCRIPTION
DEPENDENCIES
SIDE EFFECTS

===========================================================================*/
bool cli_dfwupdate(uint8_t argc, const char **argv)
{
  bool status = true;
  MainTask_common_messageput(MAIN_DFWUPDATE_INIT_F);
  return status;
}
/*===========================================================================
FUNCTION cli_lguplus_m2m_net_rd

DESCRIPTION
DEPENDENCIES
SIDE EFFECTS

===========================================================================*/
bool cli_lguplus_m2m_net_rd(uint8_t argc, const char **argv)
{
  bool status = false;

  status = nv_flash_read(addr, (uint8_t *)&setval, setval_size);
  if(status == true)
  {
    CLI_PRINT("+LGUPM2MNET:\"%s\",\"%s\"\r\n",(char*)setval.lg.lwm2m.host, (char*)setval.lg.lwm2m.port);
  }  

  return status;
}
/*===========================================================================
FUNCTION cli_lguplus_m2m_net_wr

DESCRIPTION
DEPENDENCIES
SIDE EFFECTS

===========================================================================*/
bool cli_lguplus_m2m_net_wr(uint8_t argc, const char **argv)
{
  bool status = false;  
  si_info_var_type get_si={0,};
  if(argc < 2)
  {
    return status;
  }

  if(nv_flash_read(addr, (uint8_t *)&setval, setval_size))
  {
    get_si_info_var(&get_si);

    strncpy((char*)setval.lg.lwm2m.host, argv[0], FLASH_NETWORK_GROUP_HOST_SIZE - 1);
    setval.lg.lwm2m.host[FLASH_NETWORK_GROUP_HOST_SIZE - 1] = '\0'; // null-terminate
    strncpy((char*)setval.lg.lwm2m.port, argv[1], FLASH_NETWORK_GROUP_PORT_SIZE - 1);
    setval.lg.lwm2m.port[FLASH_NETWORK_GROUP_PORT_SIZE - 1] = '\0'; // null-terminate 
    string_rm_quote((char*)setval.lg.lwm2m.host);
    string_rm_quote((char*)setval.lg.lwm2m.port);  
    status = nv_flash_write(addr, (uint8_t *)&setval, setval_size);
    if(status == true)
    {
      /* si 정보 업데이트 */
      memcpy(&get_si.lg.lwm2m,&setval.lg.lwm2m,sizeof(nv_network_group_type));
      set_si_info_var(get_si);
      CLI_PRINT("+LGUPM2MNET:\"%s\",\"%s\"\r\n",(char*)get_si.lg.lwm2m.host, (char*)get_si.lg.lwm2m.port);
    }  
  }
  return status;
}
/*===========================================================================
FUNCTION cli_lguplus_m2m_info_rd

DESCRIPTION
DEPENDENCIES
SIDE EFFECTS

===========================================================================*/
bool cli_lguplus_m2m_info_rd(uint8_t argc, const char **argv)
{
  bool status = false;

  status = nv_flash_read(addr, (uint8_t *)&setval, setval_size);
  if(status == true)
  {
    CLI_PRINT("+LGUPM2MI:\"%s\",\"%s\"\r\n",(char*)setval.lg.service_code, (char*)setval.lg.device_name);
  }  

  return status;
}
/*===========================================================================
FUNCTION cli_lguplus_m2m_info_wr

DESCRIPTION
DEPENDENCIES
SIDE EFFECTS

===========================================================================*/
bool cli_lguplus_m2m_info_wr(uint8_t argc, const char **argv)
{
  bool status = false;  
  si_info_var_type get_si={0,};
  if(argc < 2)
  {
    return status;
  }

  if(nv_flash_read(addr, (uint8_t *)&setval, setval_size))
  {
    get_si_info_var(&get_si);

    strncpy((char*)setval.lg.service_code, argv[0], FLASH_TELECOM_GROUP_SERVICE_CODE_SIZE - 1);
    setval.lg.service_code[FLASH_TELECOM_GROUP_SERVICE_CODE_SIZE - 1] = '\0'; // null-terminate
    strncpy((char*)setval.lg.device_name, argv[1], FLASH_TELECOM_GROUP_DEVICE_NAME_SIZE - 1);
    setval.lg.device_name[FLASH_TELECOM_GROUP_DEVICE_NAME_SIZE - 1] = '\0'; // null-terminate 
    string_rm_quote((char*)setval.lg.service_code);
    string_rm_quote((char*)setval.lg.device_name);  
    status = nv_flash_write(addr, (uint8_t *)&setval, setval_size);
    if(status == true)
    {
      /* si 정보 업데이트 */
      memcpy(&get_si.lg,&setval.lg,sizeof(nv_lguplus_group_type));
      set_si_info_var(get_si);
      CLI_PRINT("+LGUPM2MI:\"%s\",\"%s\"\r\n",(char*)get_si.lg.service_code, (char*)get_si.lg.device_name);
    }  
  }
  return status;
}
/*===========================================================================
FUNCTION cli_mode_rd

DESCRIPTION
DEPENDENCIES
SIDE EFFECTS

===========================================================================*/
bool cli_mode_rd(uint8_t argc, const char **argv)
{
  bool status = true;
  if(nv_flash_read(addr, (uint8_t *)&setval, setval_size))
  {
    CLI_PRINT("+MODE:%d\r\n",setval.lg.mode);
  }
  return status;
}
/*===========================================================================
FUNCTION cli_mode_wr

DESCRIPTION
DEPENDENCIES
SIDE EFFECTS

===========================================================================*/
bool cli_mode_wr(uint8_t argc, const char **argv)
{
  si_info_var_type get_si={0,};
  bool status = false;  
  if(argc < 1)
  {
    return status;
  }

  if((argv[0][0] >= '0') && (argv[0][0] <= '9'))
  {
    if(nv_flash_read(addr, (uint8_t *)&setval, setval_size))
    {
      setval.lg.mode = (uint8_t)(argv[0][0] - '0');
      status = nv_flash_write(addr, (uint8_t *)&setval, setval_size);
      if(status == true)
      {
        get_si_info_var(&get_si);
        get_si.lg.mode = setval.lg.mode;
        set_si_info_var(get_si);
        MainTask_common_data_messageput(MAIN_MODE_F, false, get_si.lg.mode);
        CLI_PRINT("+MODE:%d\r\n",get_si.lg.mode);
        osDelay(1000);
        system_reset_with_resetcode(SYSRST_CLI_MODESET);// 모드변경을 하기 위함.
      }  
    }  
  }
  return status;
}
/*===========================================================================
FUNCTION cli_pin_wr

DESCRIPTION
DEPENDENCIES
SIDE EFFECTS

===========================================================================*/
bool cli_pin_wr(uint8_t argc, const char **argv)
{
  bool status = true;
  MainTask_pin_check_messageput(NULL, PIN_CP_RES_PIN_SET_START, 0);
  return status;
}
/* [BLE-VEHICLE-ID] CS+BLESCAN[=1|0] — 차량 BLE 스캔 시작(1, 기본)/중지(0). 감지결과는 BLE_ADV ... 로그 */
bool cli_blescan(uint8_t argc, const char **argv)
{
  extern void user_ble_scan_start(void);
  extern void user_ble_scan_stop(void);
  int on = (argc >= 1) ? atoi(argv[0]) : 1;
  if (on) user_ble_scan_start(); else user_ble_scan_stop();
  CLI_PRINT("+BLESCAN:%d\r\n", on ? 1 : 0);
  return true;
}
/* [BLE-VEHICLE-ID] CS+VEHSCAN — 점유트리거와 동일하게 BLE 1회 캡처(2.5s)→비콘 LoRa 보고. 벤치 테스트용 */
bool cli_vehscan(uint8_t argc, const char **argv)
{
  (void)argc; (void)argv;
  BLETask_common_messageput(BLE_SCAN_ONCE_F, false);
  CLI_PRINT("+VEHSCAN:1\r\n");
  return true;
}
/*===========================================================================

                                share Func.

===========================================================================*/
/*===========================================================================
FUNCTION cliInit

DESCRIPTION
DEPENDENCIES
SIDE EFFECTS

===========================================================================*/
bool cliInit(void)
{
  for (int i=0; i<CLI_CMD_MAX; i++)
  {
    cli_cmd_func[i].cmd_func = NULL;
  }
  addr = FLASH_SETTING_VALUE_START_ADDR;
  setval_size = sizeof(nv_setting_value_type);

  // cliAdd(CLI_CMD_HELP, cliHelp);
  cliAdd(CLI_CMD_ERASEALL, cli_eraseall);
  cliAdd(CLI_CMD_NET_RD, cli_net_rd);
  cliAdd(CLI_CMD_NET_WR, cli_net_wr);
  cliAdd(CLI_CMD_FWVER_RD, cli_fwver_rd);
  cliAdd(CLI_CMD_REBOOT, cli_reboot);
  cliAdd(CLI_CMD_IMEI_RD, cli_IMEI_rd);
  /*lora*/
  cliAdd(CLI_CMD_LORASET1_RD, cli_loraset1_rd);
  cliAdd(CLI_CMD_LORASET1_WR, cli_loraset1_wr);
  /*sensor*/
  cliAdd(CLI_CMD_A121_RD, cli_a121_rd);
  cliAdd(CLI_CMD_A121_WR, cli_a121_wr);
  /*etc*/
  cliAdd(CLI_CMD_ACTIVATION_RD, cli_activation_rd);
  cliAdd(CLI_CMD_ACTIVATION_WR, cli_activation_wr);
  cliAdd(CLI_CMD_FWUPDATE, cli_fwupdate);
  cliAdd(CLI_CMD_DATASEND, cli_datasend);
  cliAdd(CLI_CMD_DEBUG_RD, cli_debug_rd);
  cliAdd(CLI_CMD_DEBUG_WR, cli_debug_wr);
  cliAdd(CLI_CMD_RSSI_RD, cli_rssi_rd);
  cliAdd(CLI_CMD_BAT_RD, cli_bat_rd);
  cliAdd(CLI_CMD_LGUPLUS_QR_NET_RD, cli_lguplus_qr_net_rd);
  cliAdd(CLI_CMD_LGUPLUS_QR_NET_WR, cli_lguplus_qr_net_wr);  
  // cliAdd(CLI_CMD_WAKEUP_WR, cli_wakeup_wr); 
  cliAdd(CLI_CMD_DFWUPDATE, cli_dfwupdate);
  // cliAdd(CLI_CMD_LGUPLUS_M2M_NET_RD, cli_lguplus_m2m_net_rd);
  // cliAdd(CLI_CMD_LGUPLUS_M2M_NET_WR, cli_lguplus_m2m_net_wr);  
  cliAdd(CLI_CMD_LGUPLUS_M2M_INFO_RD, cli_lguplus_m2m_info_rd);
  cliAdd(CLI_CMD_LGUPLUS_M2M_INFO_WR, cli_lguplus_m2m_info_wr);  
  cliAdd(CLI_CMD_MODE_RD, cli_mode_rd);  
  cliAdd(CLI_CMD_MODE_WR, cli_mode_wr); 
  cliAdd(CLI_CMD_PIN_WR, cli_pin_wr);
  cliAdd(CLI_CMD_BLESCAN, cli_blescan); // [BLE-VEHICLE-ID]
  cliAdd(CLI_CMD_VEHSCAN, cli_vehscan); // [BLE-VEHICLE-ID]

  return true;
}
/*===========================================================================
FUNCTION cliMain

DESCRIPTION
argc(argument count) = 입력 한 실행 파일 옵션의 개수
argv(argument value) = 입력 한 옵션의 가변적인 개수의 문자열 
DEPENDENCIES
SIDE EFFECTS

===========================================================================*/
bool cliMain(char* rawdata)
{
    // RUN CMD
    bool status = false;
    char *tok;
    char *str_ptr;
    int i;
    memset(cli_buf,0,CLI_BUF_SIZE);
    safe_strncpy(cli_buf, rawdata);  
    str_ptr = cli_buf;
    cli_argc = 0;
    while((tok = strtok_r(str_ptr, CLI_CMD_DELIM_CHARS, &str_ptr)) != NULL)
    {
      /* ptr 저장 */
      cli_argv[cli_argc] = tok;
      cli_argc++;
      if(cli_argc >= CLI_ARGC_SIZE_MAX)
      {
        /* overflow */
        break;
      }
    }
    // CLI_PRINT("\r\n%s %s,%s %s\r\n",TT_C_GREEN,cli_buf,cli_argv[0],TT_C_BLACK);
    CLI_PRINT("\r\n");
    /* text color set */
    // CLI_PRINT("\r\n");// CLI_PRINT("\r\n%s",TT_C_MAGENTA);

    /* search command */
    for (i=0; i<cli_cmd_count; i++)
    {
      if (strcasecmp(cli_argv[0], (char*)cli_cmd_func[i].cmd_str_ptr) == 0)
      {
          status = cli_cmd_func[i].cmd_func(cli_argc - 1, (const char **)&cli_argv[1]);
          break;
      }
    }

    if(status == true)
    {
      CLI_PRINT("OK\r\n");// CLI_PRINT("OK%s\r\n",TT_C_BLACK);
    }
    else
    {
      // CLI_PRINT("ERROR");
      CLI_PRINT("ERROR\r\n");// CLI_PRINT("ERROR%s\r\n",TT_C_BLACK);
    }

    // /* text color clear */
    // CLI_PRINT(TT_C_BLACK);
    // CLI_PRINT("\r\n");
    return status;
}
#endif

