

/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*


					USER_FOTA    C O D E

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

  Copyright (c) 2023 by Kevinlab INCORPORATED.
  All Rights Reserved.
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/


/* <EJECT> */
/*===========================================================================
						EDIT HISTORY FOR MODULE

$Header:   thtimer.h

when           who     what, where, why
--------       ---     ----------------------------------------------------------

===========================================================================*/


/* <EJECT> */
/*===========================================================================

					 INCLUDE FILES FOR MODULE

===========================================================================*/
/* Every thread including : except main thread */
#include "user_common.h"
/*===========================================================================

                            M A C R O 

===========================================================================*/
#define FWUPDATE_PACKET_SIZE LPU1_RX_BUF_SIZE_MAX//512
#define FWUPDATE_START_HEADER 0x02
#define FWUPDATE_REQ_RES_HEADER 0x03
#define FWUPDATE_END_HEADER 0x04

#define APPLICATION_ADDRESS0     FLASH_APP_START_ADDR
#define APPLICATION_ADDRESS1     FLASH_FOTA_BINARY_START_ADDR
/*===========================================================================

                            T Y P E   D E F

===========================================================================*/
/*
scatter 파일 설정 
LR_IROM1 0x08000000 0x0007F000  {    ; load region size_region
  ER_IROM1 0x08000000 0x0007F000  {  ; load address = execution address
   *.o (RESET, +First)
   *(InRoot$$Sections)
   .ANY (+RO)
   .ANY (+XO)
  }
  RW_IRAM1 0x20000000 0x0000FFC0  {  ; RW data
   .ANY (+RW +ZI)
  }
  RW_IRAM2 0x2000FFC0 UNINIT 0x00000040  {
		*(NoInit)
  }
}

LR_IROM2 0x0807F000 0x00001000  {
  ER_IROM2 0x0807F000 0x00001000  {  ; load address = execution address
   .ANY (+RO)
  }
}
*/

#pragma pack(push, 1)
typedef struct 
{
  // uint8_t header;
  // uint16_t length;
  uint16_t fw_ver;
  uint32_t binary_total_size;
  uint16_t binary_total_crc16;
  // uint16_t crc16;
}fw_start_packet_type;
typedef struct 
{
  uint8_t header;
  uint16_t length;
  uint32_t req_idx;
  uint16_t req_data_len;
}fw_data_req_packet_type;

typedef struct 
{
  // uint8_t header;
  uint32_t req_idx;
  uint8_t* data_ptr;
  uint16_t data_length;
  // uint16_t crc16;
}fw_data_res_packet_type;

typedef struct 
{
  uint8_t header;
  uint16_t length;
  uint8_t success;
}fw_end_packet_type;
#pragma pack(pop)


/*===========================================================================

                            Variable

===========================================================================*/
/* new */
static uint8_t fw_update_header;
fw_update_type fwu;
static uint8_t fw_packet[FWUPDATE_PACKET_SIZE];
fw_start_packet_type start_pkt;
fw_data_res_packet_type data_res_pkt;
static firmware_update_def state;
static bool firmware_update_start_flag;
static uint8_t request_cnt;
double binary_comp_per = 0;
static uint8_t success = false;
static uint16_t bianry_req_data_len;
/*===========================================================================

                            Private function

===========================================================================*/


/*===========================================================================

                            Local Func.

===========================================================================*/

/*===========================================================================
FUNCTION firmware_update_getaddr

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
uint32_t firmware_update_getaddr(void)
{
	bool status;
  uint32_t jump_addr;
  nv_freespace2_group_type info = {0,};
  uint16_t len = sizeof(nv_freespace2_group_type);
  uint32_t addr = FLASH_FREE_SPACE2_START_ADDR;
  for(uint8_t i=0; i < 5; i++)
  {
    status = nv_flash_read(addr, (uint8_t*)&info, len);
    if(status)
    {
      break;
    }
  }
  // if(info.fw[1].magic_number == FLASH_CHECK_MAGICNUMBER)
  if(info.fw.magic_number != FLASH_CHECK_MAGICNUMBER)
  {
    jump_addr = APPLICATION_ADDRESS1;
  }
  else
  {
    jump_addr = APPLICATION_ADDRESS0;
  }
  return jump_addr;
}
/*===========================================================================

                            share Func.

===========================================================================*/
/*===========================================================================
FUNCTION fw_update_datalen_set

DESCRIPTION
req_data_len 값을 설정하는 곳
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void fw_update_datalen_set(uint16_t length)
{
  bianry_req_data_len = length;
}
/*===========================================================================
FUNCTION fw_update_datalen_set

DESCRIPTION
req_data_len 값을 설정하는 곳
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
uint16_t fw_update_datalen_get(void)
{
  if(!bianry_req_data_len)
  {
    bianry_req_data_len = 128;
  }

  return bianry_req_data_len;
}
/*===========================================================================
FUNCTION NewFirmware_check

DESCRIPTION
application 동작검증이 끝나면 설정하는 부분 
펌웨어 업데이트를하고나면 반드시 처리해야하는 곳.
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool NewFirmware_check(void)
{
	bool status = false;
	nv_freespace2_group_type info = {0,};
	uint16_t len = sizeof(nv_freespace2_group_type);
	uint32_t addr = FLASH_FREE_SPACE2_START_ADDR;
	for(uint8_t i=0; i < 5; i++)
	{
		status = nv_flash_read(addr, (uint8_t*)&info, len);
		if(status)
		{
			break;
		}
	}
  if(info.fw_check_flag == FW_CHECK_MAGICNUMBER)
  {
    info.new_fw_update_flag = MAGICNUMBER_CLR;
    info.fw_check_flag = MAGICNUMBER_CLR;
    info.error_cnt = 0;
    for(uint8_t i=0; i < 5; i++)
    {
      status = nv_flash_write(addr, (uint8_t*)&info, len);
      if(status)
      {
        break;
      }
    }
    UART_PRINT("New FW execute %s\r\n", status ? "Success" : "Fail"); 
  }
  else
  {
    // DBG_PRINT(TT_C_GREEN,"NewFirmware_check Pass %s", status ? "Success" : "Fail");
  }

  return status;
}
/*===========================================================================
FUNCTION firmware_ver_atoi

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
uint16_t firmware_ver_atoi(void)
{
	uint16_t ver;
    double ver_d = atof(CS_FIRMWARE_VERSION_LAST_PACKET); // "21.002" -> 21.0019999998
    ver = round(ver_d * 1000);// 21.0019999998 * 1000 = 21001.9999998 -> 21002

	return ver;
}
/*===========================================================================
FUNCTION firmware_ver_atoi

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool firmware_ver_check(uint16_t new_ver)
{
	bool ret = false;
	uint8_t device,new_device;
	uint16_t version,new_version;
  double ver_d = atof(CS_FIRMWARE_VERSION_LAST_PACKET); // "21.002" -> 21.0019999998
  version = round(ver_d * 1000);// 21.0019999998 * 1000 = 21001.9999998 -> 21002
	new_version = new_ver;

	device = version / 1000;
	new_device = new_version / 1000;

	if(device == new_device)
	{
		if(new_version > version)
		{
			/* 버전이 높음, 업데이트 시작 */
			// DBG_PRINT(TT_C_BLACK, "new firmware check ok,new:%d, old:%d",(int)new_version, (int)version);
			ret = true;
		}
		else
		{
			/* 버전이 낮음 */
			// DBG_PRINT(TT_C_BLACK, "new firmware check fail,new:%d, old:%d",(int)new_version, (int)version);
			ret= false;
      /* 만약 FOTA 테스트버전을 보냈을 경우에는 롤백이 가능하도록 예외처리를 함 */
      if(version == 2999) // 현재버전이 02.999일 경우에 한해서 롤백가능하도록 처리
      {
        ret = true;
      }
		}
	}
	else
	{
		/* 다른 디바이스, 지원하지 않는 펌웨어 */
		// DBG_PRINT(TT_C_BLACK, "do not use this new firmware");
		ret = false;
	}

	return ret;
}
bool fw_update_packet_check(uint8_t wait_header, uint8_t* ptr, uint16_t len)
{
  bool ret = false;
  if(len > FWUPDATE_PACKET_SIZE)
  {
    return ret;
  }
  memset(fw_packet,0,FWUPDATE_PACKET_SIZE);
  memcpy(fw_packet,ptr,len);
  uint8_t header;
  uint16_t length;
  uint16_t crc16, recv_crc16; 
  /* 분석 시작 */
  for(uint16_t i=0; i < len; i++)
  {
    header = fw_packet[i];
    if(header == wait_header)
    {
      length = (fw_packet[i+1] << 8) | (fw_packet[i+2]);//13
      length += (1 + 2); // total length= stx(1) + length(2) + data length
      crc16 = (fw_packet[length -1] << 8) | (fw_packet[length -2]);// little endian
      recv_crc16 = CRC16(0, &fw_packet[i], (length - 2) ); // crc16 length(2) 뻄
      if(crc16 == recv_crc16)
      {
        switch(header)
        {
          case FWUPDATE_START_HEADER:
          {
            memset(&start_pkt, 0, sizeof(fw_start_packet_type));
            start_pkt.fw_ver =  ((uint32_t)fw_packet[i+3] << 8) | ((uint32_t)fw_packet[i+4]);
            start_pkt.binary_total_size = ((uint32_t)fw_packet[i+5] << 24) |
                                          ((uint32_t)fw_packet[i+6] << 16) |
                                          ((uint32_t)fw_packet[i+7] << 8)  |
                                          ((uint32_t)fw_packet[i+8]);
            start_pkt.binary_total_crc16 = ((uint32_t)fw_packet[i+10] << 8) | ((uint32_t)fw_packet[i+9]);//little endian
            fw_update_init();
          }
          break;
          case FWUPDATE_REQ_RES_HEADER:
          {
            memset(&data_res_pkt, 0, sizeof(fw_data_res_packet_type));
            data_res_pkt.req_idx  = ((uint32_t)fw_packet[i+3] << 24) |
                                    ((uint32_t)fw_packet[i+4] << 16) |
                                    ((uint32_t)fw_packet[i+5] << 8)  |
                                    ((uint32_t)fw_packet[i+6]);
            data_res_pkt.data_ptr = &fw_packet[i+7];
            data_res_pkt.data_length = length - 1 - 2 - 4 - 2;// length - (HEADER - LENGTH - REQ_IDX - CRC16)
            if(fwu.req_idx != data_res_pkt.req_idx)
            {
              state = FUD_REQUEST; 
              // EVT_PRINT("index error, req:0x%X, recv:0x%X\r\n",(int)fwu.req_idx,(int)data_res_pkt.req_idx);
            }
            else
            {
              state = FUD_RESPONSE; 
            }
          }
          break;
          case FWUPDATE_END_HEADER:
          {
            state = FUD_END_RES; 
          }
          break;
          default:
          break;                  
        }
        ret = true;
        break;
      }
    }
  }

  return ret;
}

void fw_update_init_info_get(fw_update_type* inout)
{
    inout->fw_ver = fwu.fw_ver;
    inout->req_idx = fwu.req_idx;
    inout->req_data_len = fwu.req_data_len;
    inout->binary_total_size = fwu.binary_total_size;
    inout->binary_total_crc16 = fwu.binary_total_crc16;
}
void fw_update_init(void)
{
  if(nv_flash_erase(FLASH_FOTA_BINARY_START_ADDR, FLASH_FOTA_BINARY_SIZE_MAX))
  {
    success = false;
    fwu.fw_ver = start_pkt.fw_ver;
    fwu.req_idx = 0;
    fwu.req_data_len = fw_update_datalen_get();//128;//200;//128;
    fwu.binary_total_size = start_pkt.binary_total_size;
    fwu.binary_total_crc16 = start_pkt.binary_total_crc16;
    if(firmware_ver_check(fwu.fw_ver))
    {
      state = FUD_REQUEST;
    }
    else
    {
      state = FUD_END_REQ;
    }
  }
  else
  {
    state = FUD_END_REQ;
  }
}

bool fw_update_start_packet_wait(uint8_t* ptr, uint16_t len)
{
  bool ret = false;

  if(firmware_update_start_flag == false)
  {
    /* 데이터 체크 */
    state = FUD_NONE;
    binary_comp_per = 0;
    if(fw_update_packet_check(FWUPDATE_START_HEADER, ptr,len))
    {
      /* 정상 확인 */
      fw_update_header = FWUPDATE_REQ_RES_HEADER;
      firmware_update_start_flag = true;
      ret = true;
    }
  }
  else
  {
    /* SKIP */
    ret = true;
  }

  return ret;
}
bool fw_update_process(uint8_t* inout_ptr, uint32_t* inout_len, firmware_update_def* out_state, bool* out_success)
{
  bool ret = false;
  bool running = true;
  uint32_t len = 0;
  uint16_t crc16 = 0;
  uint8_t databuff[32] = {0,};

  len = *inout_len;
  if(len != 0)
  {
    ret = fw_update_packet_check(fw_update_header, inout_ptr, len);
  }

  while(running)
  {
    switch(state)
    {
      case FUD_REQUEST:
      {
        fw_data_req_packet_type req_pkt = {0,};

        req_pkt.header = FWUPDATE_REQ_RES_HEADER;
        req_pkt.length = BSWAP_U16(8);
        req_pkt.req_idx = BSWAP_U32(fwu.req_idx);
        req_pkt.req_data_len = BSWAP_U16(fwu.req_data_len);
        len = sizeof(fw_data_req_packet_type);
        memcpy(databuff, (uint8_t*)&req_pkt, len);
        /* CRC16 계산 */
        crc16 = CRC16(0, databuff, 9);
        /* crc16값 추가 */
        databuff[len] = (crc16 & 0xFF);
        databuff[len+1] = ((crc16 >> 8) & 0xFF);
        /* ascii 변환 */
        len = len + 2; // crc 길이 더함
        /* data request 프로토콜 전송 */
        memcpy(inout_ptr, databuff, len);
        *inout_len = len;

        /* 예외처리 변수 */
        if(request_cnt < 30)
        {
          request_cnt++;
          state = FUD_REQUEST;
          fw_update_header = FWUPDATE_REQ_RES_HEADER;
        }
        else
        {
          /* 재요청 실패 */
          fw_update_header = FWUPDATE_END_HEADER;
          request_cnt = 0;
          success = false;
          state = FUD_END_REQ;
        }
        running = false;
        EVT_PRINT("bianry request:%d,retry:%d",(int)fwu.req_idx, (int)request_cnt);
      }
      break;
      case FUD_RESPONSE:
      {
        request_cnt = 0;
        uint32_t remain_len = 0;
        bool status = false;
        uint32_t addr = 0;
        uint32_t resp_len = 0;

        addr = FLASH_FOTA_BINARY_START_ADDR + fwu.req_idx;
        resp_len = fwu.req_data_len;
        status = nv_flash_burst_write(addr, data_res_pkt.data_ptr, resp_len);
        if(status == true)
        {
          // osDelay(10);// CPU2 비활성화하고 다시 활성화 시킬 때 살아나는 대기시간인듯?
          // CLI1_PRINT("RESP SUCCESS, index:0x%X\r\n",(int)fwu.req_idx)
          // DBG_PRINT(TT_C_BLACK,"FUD_RESPONSE, resp_len:%d",resp_len);
          /* request idx 관리 */
          fwu.req_idx += resp_len;// 0 + 256
          if(fwu.req_idx >= fwu.binary_total_size)
          {
            /* 데이터 다받음  & crc16 계산 */
            uint8_t* ptr = fw_packet;
            crc16 = 0xFFFF;
            resp_len = 0;
            remain_len = fwu.binary_total_size;
            uint16_t idx = 0;
            while(remain_len)
            {
              addr = FLASH_FOTA_BINARY_START_ADDR + (idx * FLASH_PAGE_SIZE_MAX);  
              memset(ptr, 0xFF, FLASH_PAGE_SIZE_MAX);

              /* length calculation */
              if(remain_len >= FLASH_PAGE_SIZE_MAX)
              {
                resp_len = FLASH_PAGE_SIZE_MAX;
                remain_len = remain_len - FLASH_PAGE_SIZE_MAX;
              }
              else
              {
                resp_len = remain_len;
                remain_len = 0;
              }
              /* read binary data */
              status = nv_flash_read(addr, ptr, resp_len);
              /* get CRC */
              crc16 = CRC16(crc16, ptr, resp_len);
              idx++;
            }
            /* crc16 최종 확인 */ 
            // DBG_PRINT(TT_C_BLACK,"total_size:%d, last_len:%d, Calc_crc16:0x%x,crc16:0x%x",(int)fwu.binary_total_size, (int)fwu.req_idx,(int)crc16,(int)fwu.binary_total_crc16);//프로토콜 받고 종료 
            // CLI1_PRINT("total_size:%d, last_len:%d, Calc_crc16:0x%x,crc16:0x%x\r\n",(int)fwu.binary_total_size, (int)fwu.req_idx,(int)crc16,(int)fwu.binary_total_crc16);//프로토콜 받고 종료 
            if(crc16 == fwu.binary_total_crc16)
            {
              nv_freespace2_group_type fw_info = {0,};
              resp_len = sizeof(nv_freespace2_group_type);
              status = nv_flash_read(FLASH_FREE_SPACE2_START_ADDR, (uint8_t*)&fw_info, resp_len);
              if(status)
              {
                fw_info.error_cnt = 0;
                fw_info.new_fw_update_flag = NEW_FWUPDATE_FLAG_MAGICNUMBER;
                fw_info.fw_check_flag = MAGICNUMBER_CLR;
                fw_info.fw.fw_ver = fwu.fw_ver; 
                fw_info.fw.magic_number = FLASH_CHECK_MAGICNUMBER; 
                fw_info.fw.binary_total_size = fwu.binary_total_size;
                fw_info.fw.total_crc16 = fwu.binary_total_crc16;

                /* 펌웨어 정보 쓸 공간 초기화 */
                /* firmware info write  */
                for(uint8_t retry=0; retry < 5; retry++)
                {
                  status = nv_flash_write(FLASH_FREE_SPACE2_START_ADDR, (uint8_t *)&fw_info, resp_len);
                  if(status)
                  {
                    success = true;
                    break;
                  }
                  else
                  {
                    success = false;
                  }
                }
              }
              else
              {
                success = false;
              }
            }
            else
            {
              success = false;
            }
            state = FUD_END_REQ;
          }
          else
          {
            remain_len = fwu.binary_total_size - fwu.req_idx;// 총크기 - 현재 처리된 크기
            if(remain_len < fwu.req_data_len)
            {
              fwu.req_data_len = remain_len;
            }
            binary_comp_per = ((double)fwu.req_idx / fwu.binary_total_size) * 100;
            // DBG_PRINT(TT_C_BLACK,"write addr:0x%x, fwupdate:%.02f%%, %d(%d)/%d[Byte]",(int)addr, binary_comp_per,(int)fwu.req_idx,(int)fwu.req_data_len,(int)fwu.binary_total_size);//프로토콜 받고 종료
            // CLI1_PRINT("write addr:0x%x, fwupdate:%.02f%%, %d(%d)/%d[Byte]\r\n",(int)addr, binary_comp_per,(int)fwu.req_idx,(int)fwu.req_data_len,(int)fwu.binary_total_size);//프로토콜 받고 종료
            state = FUD_REQUEST;
          }
        }
        else
        {
          // CLI_PRINT("WRITE FAIL\r\n");//프로토콜 받고 종료
        }
        running = true;// loop start
        EVT_PRINT("bianry save->processing:%.3f%%[%d/%d]",binary_comp_per, (int)fwu.req_idx, (int)fwu.binary_total_size);
      }
      break;
      case FUD_END_REQ:
      {
        fw_end_packet_type pkt = {0,};

        pkt.header = FWUPDATE_END_HEADER;
        pkt.length = BSWAP_U16(3);
        pkt.success = success;
        len = sizeof(fw_end_packet_type);
        memcpy(databuff, (uint8_t*)&pkt, len);
        /* CRC16 계산 */
        crc16 = CRC16(0, databuff, len);
        /* crc16값 추가 */
        databuff[len] = (crc16 & 0xFF);
        databuff[len+1] = ((crc16 >> 8) & 0xFF);
        /* ascii 변환 */
        len = len + 2; // crc 길이 더함
        /* data request 프로토콜 전송 */
        memcpy(inout_ptr, databuff, len);
        *inout_len = len;

        /* 예외처리 변수 */
        if(request_cnt < 3)
        {
          request_cnt++;
          state = FUD_END_REQ;
          running = false;
        }
        else
        {
          /* 재요청 실패 */
          request_cnt = 0;
          success = false;
          // 강제로 끝내기..
          state = FUD_END_RES;
          running = true;
        }
        fw_update_header = FWUPDATE_END_HEADER;
        // DBG_PRINT(TT_C_RED," FUD_END_REQ, success:%d",success);
      }
      break;      
      case FUD_END_RES:
      {
        /* 업데이트 종료 */
        firmware_update_start_flag = false;
        running = false;
        // state = FUD_NONE;
        // DBG_PRINT(TT_C_RED," FUD_END_RES end!!");
      }
      break;
      default:
      {
        running = false;
      }
      break;
    }
  }
  *out_state = state;
  *out_success = success;



  return ret;
}
