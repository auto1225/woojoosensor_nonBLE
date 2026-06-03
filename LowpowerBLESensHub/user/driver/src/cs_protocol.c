

/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*


					CS_PROTOCOL  C O D E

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
--------       ---     ----------------------------------------------------------

===========================================================================*/


/* <EJECT> */
/*===========================================================================

                    INCLUDE FILES FOR MODULE

===========================================================================*/
/* Every thread including : except main thread */
#include "user_common.h"
/* [BLE-VEHICLE-ID] 점유 캡처 결과(g_vehicle_beacon_*)는 user_common.h→app_ble.h 에서 선언됨 */
/*===========================================================================

                        M A C R O

===========================================================================*/
#define CS_PT_DATA_SIZE_MAX 64

/*===========================================================================

                        T Y P E   D E F

===========================================================================*/

/*===========================================================================

                        Variable

===========================================================================*/

const uint8_t cs_pt_resp_buffer[CS_PT_R_MAX - 1]=
{
    CS_PT_RESP2SENSOR_HEADER
    ,CS_PT_OTA_RESP2SENSOR_HEADER
	,CS_PT_LORA_BLE_WAKEUP_DUMMY_HEADER
    ,CS_PT_LORA_OTA_SEND2SENSOR_HEADER
    ,CS_PT_LORA_SEND2SENSOR_HEADER
};

/*===========================================================================

                        Private function

===========================================================================*/


/*===========================================================================

                                Local Func.

===========================================================================*/
/*===========================================================================

                            share Func.

===========================================================================*/

/*===========================================================================
FUNCTION make_cs_protocol

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool make_cs_protocol(cs_pt_send_def def, uint8_t* inout_ptr, uint16_t* inout_len, si_cs_pt_status_type cs_status)
{
    if(inout_ptr == NULL)
    {
        return false;
    }

    if(def == CS_PT_S_SKIP_E)
    {
        return true;
    }
    bool aes128_used = false;
    bool ret = false;
    bool not_used_crc16 = false;
    uint16_t len = 0;
    uint16_t crc16;
    uint16_t ver= 0;
    uint8_t databuff[CS_PT_DATA_SIZE_MAX] = {0,};
    si_cs_protocol_type packet ={0,};
    def_sensor_info sen = {0,};
//    ver = CS_FIRMWARE_VERSION_LAST_PACKET * 1000;
    // double ver_d = atof(CS_FIRMWARE_VERSION_LAST_PACKET); // "21.002" -> 21.0019999998
    // ver = round(ver_d * 1000);// 21.0019999998 * 1000 = 21001.9999998 -> 21002
    ver = firmware_ver_atoi();
    switch(def)
    {
        case CS_PT_S_SEND2SERVER:
        {
            sensor_data_get(SPS_A121, &sen);
            //HEADER
            packet.header = CS_PT_SEND2SERVER_HEADER;
            // LENGTH
            packet.len = CS_PT_SEND2SERVER_LEN;
            // 펌웨어버전
            packet.ver = BSWAP_U16(ver);
            // imei 생성
            databuff[0] ='0';
            strncat((char*)databuff, si.imei, 15);
            ascii2bin((char*)databuff,packet.imei);
            // 모뎀신호감도
//            packet.rssi = si.rssi;
//            packet.ber = si.ber;
            packet.unixtime = BSWAP_U32(sen.unixtime);
            packet.detection = sen.a121.detection;
            packet.temp = sen.a121.temp;
            packet.battery_life	 = BSWAP_U16(sen.battery_life);
            len = sizeof(si_cs_protocol_type);
            memcpy(databuff, (uint8_t*)&packet, len);// data_ptr = (uint8_t*)&packet;
            ret = true;
            #if FEAUTRE_AES128_ENABLE
            aes128_used = true;
            #endif
        }
        break;
        case CS_PT_S_OTA_SEND2SERVER:
        {
            uint16_t in_len = *inout_len;
            //HEADER
            databuff[0] = CS_PT_OTA_SEND2SERVER_HEADER;
            // LENGTH
            databuff[1] = CS_PT_OTA_SEND2SERVER_LEN + in_len; // data(1~) + crc16(2)
            /* data */
            len = 1 + 1 + in_len; // header(1) + length(1) + data(1~)
            memcpy(&databuff[2], inout_ptr, in_len);// data_ptr = (uint8_t*)&packet;
            
            /* clear */
            memset(inout_ptr, 0, in_len);

            ret = true;
        }
        break;
        case CS_PT_S_LORA_SEND2SERVER:
        {
#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172)
            si_cs_protocol_lora_type lora_packet ={0,};

            if(timeout_data_get(SPS_A121, &sen) == false)
            {
                sensor_data_get(SPS_A121, &sen);
            }
            //HEADER
            lora_packet.header = CS_PT_LORA_SEND2SERVER_HEADER;
            // LENGTH
            lora_packet.len = CS_PT_LORA_SEND2SERVER_LEN;
            // 펌웨어버전
            lora_packet.ver = BSWAP_U16(ver);
            lora_packet.unixtime = BSWAP_U32(sen.unixtime);
            lora_packet.data.detection = sen.a121.detection;
            lora_packet.data.temp = sen.a121.temp;
            lora_packet.battery_life	 = BSWAP_U16(sen.battery_life);
            lora_packet.data.weight_max	 = BSWAP_U16(sen.a121.weight_max);
            len = sizeof(si_cs_protocol_lora_type);
            memcpy(databuff, (uint8_t*)&lora_packet, len);
#if PRODUCT_BLE_VEHICLE_ID
            /* [BLE-VEHICLE-ID] 점유 스캔결과가 있으면 0x36 끝에 [count][hash4(BE) rssi1]*N 덧붙임(top-K 후보).
             *  count=0=외부차(비콘없음). len필드 갱신. valid 소거는 maintask vacate에서. */
            if(g_vehicle_beacon_valid)
            {
                uint8_t n = g_vehicle_beacon_count; if(n > VEH_TOPK) n = VEH_TOPK;
                databuff[len++] = n;
                for(uint8_t bi = 0; bi < n; bi++)
                {
                    uint32_t h = g_vehicle_beacon_hash[bi];
                    databuff[len++] = (uint8_t)(h >> 24);
                    databuff[len++] = (uint8_t)(h >> 16);
                    databuff[len++] = (uint8_t)(h >> 8);
                    databuff[len++] = (uint8_t)(h);
                    databuff[len++] = (uint8_t)g_vehicle_beacon_rssi[bi];
                }
                databuff[1] = (uint8_t)len;   // 프레임 len 필드 갱신 (15 + 5N)
            }
#endif
            ret = true;
#endif   /*(WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172) */
        }
        break;
        case CS_PT_S_LORA_DUMMY:
        {
#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172)
            // HEADER
            databuff[0] = CS_PT_LORA_DUMMY_HEADER;
            len = 1;
            not_used_crc16 = true;
            ret = true;
#endif   /*(WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172) */
        }
        break;
        case CS_PT_S_LORA_OTA_SEND2SERVER:
        {
#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172)
            si_cs_pt_lora_ota_send2server_type lora_ota_packet = {0,};
            // HEADER
            lora_ota_packet.header = CS_PT_LORA_OTA_SEND2SERVER_HEADER;
            // LENGTH
            lora_ota_packet.len = CS_PT_LORA_OTA_SEND2SERVER_LEN;
            lora_ota_packet.status = cs_status.fin_send_ota_stat;
            len = sizeof(si_cs_pt_lora_ota_send2server_type);
            memcpy(databuff, (uint8_t*)&lora_ota_packet, len);
            ret = true;
#endif   /*(WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172) */
        }
        break;
        case CS_PT_S_LORA_INFO_SEND2SERVER:
        {
#if (WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172)
            si_cs_pt_lora_info_send2server_type lora_info_packet = {0,};
            uint16_t threshold = 0;
            uint16_t period = 0;
            // HEADER
            lora_info_packet.header = CS_PT_LORA_INFO_SEND2SERVER_HEADER;
            // LENGTH
            lora_info_packet.len = CS_PT_LORA_INFO_SEND2SERVER_LEN;

            lora_info_packet.boot = !first_boot_send_get(); // 첫 부팅 시에는 1, 그 뒤로는 계속 0
            a121_setval_read(&threshold, &period);            
            lora_info_packet.threshold = BSWAP_U16(threshold);
            lora_info_packet.period = BSWAP_U16(period);
            lora_info_packet.resetcode = BSWAP_U16(get_full_system_resetcode());
            lora_info_packet.reserved1 = 0;
            lora_info_packet.reserved2 = 0;
            lora_info_packet.reserved3 = 0;
            lora_info_packet.reserved4 = 0;
            len = sizeof(si_cs_pt_lora_info_send2server_type);
            memcpy(databuff, (uint8_t*)&lora_info_packet, len);
            ret = true;
#endif   /*(WIRELESS_MODEL == WIRELESS_MODEL_TYPE_RAK3172) */            
        }
        break;

        default:
        break;
    }

    if(inout_len != NULL)
    {
        #if 1
        if(not_used_crc16 == false)
        {
            crc16 = CRC16(0, databuff, len);
            /* crc16값 추가 */
            databuff[len] = (crc16 & 0xFF);
            databuff[len + 1] = ((crc16 >> 8) & 0xFF);
            len = len + 2; // crc 길이 더함
        }

        if(aes128_used)
        {   
            
            uint16_t encrypted_length = 0;
            uint8_t backup_buffer[CS_PT_DATA_SIZE_MAX] = {0,}; 
            memcpy(backup_buffer, databuff, len);
            EncryptData(backup_buffer, len, databuff, &encrypted_length);
            len = encrypted_length;

            /* Decrypt test */
//            memcpy(backup_buffer, databuff, len);
//            uint8_t decrypted_text[CS_PT_DATA_SIZE_MAX] = {0};
//            uint16_t decrypted_length = 0;
//            DecryptData(backup_buffer, encrypted_length, decrypted_text, &decrypted_length);
//            decrypted_length = 0 ;
        }
        len = bin2ascii(databuff,(char*)inout_ptr,len);
        *inout_len = len;
        #else
        if(not_used_crc16)
        {
            len = bin2ascii(databuff,(char*)inout_ptr,len);
            *inout_len = len;
        }
        else
        {
            crc16 = CRC16(0, databuff, len);
            /* crc16값 추가 */
            databuff[len] = (crc16 & 0xFF);
            databuff[len + 1] = ((crc16 >> 8) & 0xFF);
            len = len + 2; // crc 길이 더함
            len = bin2ascii(databuff,(char*)inout_ptr,len);
            *inout_len = len;
        }
        #endif
    }


    return ret;
}
/*===========================================================================
FUNCTION parsing_cs_protocol

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
cs_pt_send_def parsing_cs_protocol(uint8_t* ptr, uint16_t len, uint8_t* out_ptr, uint16_t* out_len)
{
    cs_pt_resp_def resp_def = CS_PT_R_NONE;
    cs_pt_send_def ret = CS_PT_S_NONE;
	uint16_t idx;
    uint16_t total_len;
    uint16_t crc16;
	uint16_t cacl_crc16;
    uint16_t data_length =0;
	uint8_t packet[MODEM_ATTACH_BUFF_MAX] = {0,};
    bool parsing_end = false;

    //teraterm_debugPrintf(DBG_LV_NORMAL,__FILE__,__LINE__,TT_C_BLUE,"parsing start");
    memcpy(packet, ptr, len);
	/* RESP 찾기 */
	for(idx = 0; idx < MODEM_ATTACH_BUFF_MAX; idx++ )
	{
        for(uint8_t i = 0; i < (CS_PT_R_MAX - 1); i++)
        {
            if(packet[idx] == cs_pt_resp_buffer[i])
            {
                /* get length value */
                total_len = packet[idx+1]; // header->length
                total_len += CS_PT_HEADER_STX_SIZE + CS_PT_LENGTH_SIZE; // total length= stx(1) + length(2) + data length
                /* crc16 checking */
                if(total_len < MODEM_ATTACH_BUFF_MAX)
                {
                    crc16 = (packet[total_len -1] << 8) | (packet[total_len -2]);// little endian
                    cacl_crc16 = CRC16(0, &packet[idx], (total_len - CS_PT_CRC16_SIZE) ); // 5 - 2 = 3
                    if(crc16 == cacl_crc16)
                    {
                        switch(packet[idx])
                        {
                            case CS_PT_RESP2SENSOR_HEADER:
                            {
                                resp_def = CS_PT_R_RESP2SENSOR;
                            }
                            break;
                            case CS_PT_OTA_RESP2SENSOR_HEADER:
                            {
                                resp_def = CS_PT_R_OTA_RESP2SENSOR;
                            }
                            break;
                            case CS_PT_LORA_BLE_WAKEUP_DUMMY_HEADER:
                            {
                                resp_def = CS_PT_R_LORA_DUMMY_BLE_WAKEUP;
                            }
                            break;                           
                            case CS_PT_LORA_OTA_SEND2SENSOR_HEADER:
                            {
                                resp_def = CS_PT_R_LORA_OTA_SEND2SENSOR;
                            }
                            break;
                            case CS_PT_LORA_SEND2SENSOR_HEADER:
                            {
                                resp_def = CS_PT_R_LORA_FINISH_SEND2SENSOR;
                            }
                            break;
                            default:
                            break;
                        }
                        // DBG_PRINT(TT_C_GREEN,"parsing success, header:%x, length:%d", packet[idx], packet[idx+1]);
                        data_length = total_len - (CS_PT_HEADER_STX_SIZE + CS_PT_LENGTH_SIZE + CS_PT_CRC16_SIZE); // 5 - 4 = 1
                        parsing_end = true;
                        break;
                    }
                }
                else
                {
                    /* exception overflow*/
                    break;
                }
            }
        }
        if(parsing_end)
        {
            break;
        }
	}

    /* result */
    switch(resp_def)
    {
        /* ################################
                    NB-IoT 기능
        ###################################*/
        case CS_PT_R_RESP2SENSOR: //header:34
        {
            // packet[idx]; -> header
            // packet[idx+1]; -> length
            uint8_t status =  packet[idx+2]; // status
            uint8_t ota_flag = packet[idx+3]; // ota flag

            if(status == 1)
            {
                if(ota_flag == 1)
                {
                    /* OTA 기다림 */
                    ret = CS_PT_S_WAIT_OTA_RESP2SENSOR;
                }
                else
                {
                    /* 마지막 데이터 보내고 소켓 통신 종료 시작 */
                    ret = CS_PT_S_END;
                }
            }
            else
            {
                /*  전송 된 데이터가 이상하다는 것이 발견되어 재전송 시도 */
                ret = CS_PT_S_SEND2SERVER;
            }
        }
        break;
        case CS_PT_R_OTA_RESP2SENSOR://header:35
        {
            /* OTA data 들어옴 */
            ret = CS_PT_S_PARSING_OTA_DATA_E;
        }
        break;
        /* ################################
                    LoRa 기능
        ###################################*/
        case CS_PT_R_LORA_DUMMY_BLE_WAKEUP:
        {
            /* LoRa BLE를 강제적으로 깨워주는 기능 */
            // packet[idx]; -> header
            // packet[idx+1]; -> length
            uint32_t magicnumber = (packet[idx+2] << 24) | (packet[idx+3] << 16) | (packet[idx+4] << 8) | packet[idx+5];

            if(magicnumber == CS_PT_LORA_BLE_WAKEUP_DUMMY_DATA)
            {
                ret = CS_PT_S_RECV_BLE_WAKEUP_E;
            }
            else
            {
                ret = CS_PT_S_LORA_SEND2SERVER;
            }
            
        }
        break;
        case CS_PT_R_LORA_OTA_SEND2SENSOR: //38
        {
            /* LoRa OTA data 들어옴 */
            ret = CS_PT_S_LORA_PARSING_OTA_DATA_E;// ret = CS_PT_S_LORA_OTA_SEND2SERVER;
        }
        break;
        case CS_PT_R_LORA_FINISH_SEND2SENSOR:
        {
            uint8_t status =  packet[idx+2]; // status
            if(status == 1)
            {
                /* 정상적으로 전송 완료, 통신 종료 */
                ret = CS_PT_S_LORA_END;
            }
            else
            {
                /*  전송 된 데이터가 이상하다는 것이 발견되어 재전송 시도 */
                ret = CS_PT_S_LORA_SEND2SERVER;
            }
//            DBG_PRINT(TT_C_GREEN,"status:%d", status);
        }
        break;
        default:
        break;
    }

    /* resp data copy */
    if(resp_def != CS_PT_R_NONE)
    {
        if(out_ptr != NULL)
        {
            memcpy(out_ptr, &packet[idx+2], data_length);
            out_ptr[data_length] = 0; // NULL
            if(out_len != NULL)
            {
                *out_len = data_length;
            }
        }
    }

    return ret;
}
