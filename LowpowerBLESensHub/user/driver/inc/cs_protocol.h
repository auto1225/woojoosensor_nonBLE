#ifndef CS_PROTOCOL_H
#define CS_PROTOCOL_H
/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*

                CS_PROTOCOL   H  E  A  D  E  R    F  I  L  E

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

    Copyright (c) 2022 by CS INCORPORATED.
    All Rights Reserved.
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/

/*===========================================================================

                        M A C R O

===========================================================================*/
#define CS_PT_HEADER_STX_SIZE 1
#define CS_PT_LENGTH_SIZE 1
#define CS_PT_CRC16_SIZE 2
/*#########################
            send 
#########################*/
/* NB-IoT */
#define CS_PT_SEND2SERVER_HEADER 0x33
#define CS_PT_SEND2SERVER_LEN 20//22

#define CS_PT_OTA_SEND2SERVER_HEADER 0x35
#define CS_PT_OTA_SEND2SERVER_LEN (2)// default length
/* LoRa */
#define CS_PT_LORA_SEND2SERVER_HEADER 0x36
#define CS_PT_LORA_SEND2SERVER_LEN 14

#define CS_PT_LORA_DUMMY_HEADER 0x37
#define CS_PT_LORA_BLE_WAKEUP_DUMMY_DATA 0xDDEE2544

#define CS_PT_LORA_OTA_SEND2SERVER_HEADER 0x39
#define CS_PT_LORA_OTA_SEND2SERVER_LEN 3

#define CS_PT_LORA_INFO_SEND2SERVER_HEADER 0x41
#define CS_PT_LORA_INFO_SEND2SERVER_LEN 17
/*#########################
            resp 
#########################*/

/* NB-IoT */
#define CS_PT_RESP2SENSOR_HEADER 0x34
#define CS_PT_OTA_RESP2SENSOR_HEADER 0x35

/*LoRA*/
#define CS_PT_LORA_BLE_WAKEUP_DUMMY_HEADER 0x37
#define CS_PT_LORA_OTA_SEND2SENSOR_HEADER 0x38
#define CS_PT_LORA_SEND2SENSOR_HEADER 0x40

/* FOTA */
#define CS_FOTA_PT_START_PACKET_HEADER 0x02
/*===========================================================================

                        T Y P E   D E F

===========================================================================*/
/*  #####################################
                    common
    #####################################*/
typedef enum
{
    CS_PT_S_NONE,

    /* NB-IoT */
    CS_PT_S_SEND2SERVER,
    CS_PT_S_OTA_SEND2SERVER, //OTA
    CS_PT_S_WAIT_OTA_RESP2SENSOR, //OTA
    CS_PT_S_PARSING_OTA_DATA_E, //OTA
    CS_PT_S_END,
    /* LoRa */
    CS_PT_S_LORA_SEND2SERVER,
    CS_PT_S_LORA_DUMMY,
    CS_PT_S_LORA_PARSING_OTA_DATA_E, //OTA
    CS_PT_S_LORA_OTA_SEND2SERVER, //OTA
    CS_PT_S_LORA_END, // 통신종료 용
    CS_PT_S_LORA_INFO_SEND2SERVER, // 설정값 전송
    /* ETC event */
    CS_PT_S_SKIP_E, // 프로토콜 사용 안하는 이벤트, 생성하는 기능 스킵하고 바로 true 리턴하도록 하는 이벤트 
    CS_PT_S_OTA_WAIT_E, // OTA 응답을 받아 끝내고 다른 일 기다리는 이벤트
    CS_PT_S_RECV_BLE_WAKEUP_E, // 블루투스를 켜주고 다시 수신 대기모드로 들어가는 이벤트
    /* MAX */
    CS_PT_S_MAX 
}cs_pt_send_def;

typedef enum
{
    CS_PT_R_NONE,
    /*NB-IoT */
    CS_PT_R_RESP2SENSOR,
    CS_PT_R_OTA_RESP2SENSOR,
    /* LoRa */
    CS_PT_R_LORA_DUMMY_BLE_WAKEUP,
    CS_PT_R_LORA_OTA_SEND2SENSOR,
    CS_PT_R_LORA_FINISH_SEND2SENSOR,

    CS_PT_R_MAX
}cs_pt_resp_def;

typedef struct {
    /* resp_to_sensor */
	uint8_t resp_stat;
	uint8_t resp_ota_f;
    /* finish send_to_server */
	uint8_t fin_send_stat;
	uint8_t fin_send_ota_stat;
} si_cs_pt_status_type;

/* #######################################
                    NB-IoT
   ####################################### */
#pragma pack(push, 1)
/* NB IoT */
typedef struct {
	uint8_t header;
	uint8_t len;
	uint16_t ver; //bit sw
	uint8_t imei[8];
	// uint8_t rssi;
	// uint8_t ber;
	uint32_t unixtime; //bit sw
	// def_a121_info data; //bit sw
    uint8_t detection; // 0b000000[x1][x2] : x1 : 장해물감지, x2 : 차량감지 
	int8_t temp;
	uint16_t battery_life; //bit sw
} si_cs_protocol_type;

typedef struct {
	uint8_t header;
	uint8_t len;
	uint8_t status;
    uint8_t ota_status;
} si_cs_pt_finish_send2server_type;

#pragma pack(pop)

/*  #####################################
                    LoRa
    #####################################*/
#pragma pack(push, 1)
typedef struct {
	uint8_t header;//
	uint8_t len;
	uint16_t ver; //bit sw
	uint32_t unixtime; //bit sw
	def_a121_info data; //bit sw
	uint16_t battery_life; //bit sw
} si_cs_protocol_lora_type;

typedef struct {
	uint8_t header;
	uint8_t len;
	uint8_t status;
} si_cs_pt_lora_ota_send2server_type;

typedef struct {
	uint8_t header;
	uint8_t len;
	uint8_t status;
    uint8_t ota_status;
} si_cs_pt_lora_finish_send2server_type;

typedef struct {
	uint8_t header; // 41
	uint8_t len;
	uint8_t boot;
    uint16_t threshold;
    uint16_t period;
    uint16_t resetcode;
    uint16_t reserved1;
    uint16_t reserved2;
    uint16_t reserved3;
    uint16_t reserved4;
} si_cs_pt_lora_info_send2server_type;
#pragma pack(pop)


/*===========================================================================

                        STATE MACHINE

===========================================================================*/


/*===========================================================================

                            Shared Func.

===========================================================================*/
extern bool make_cs_protocol(cs_pt_send_def def, uint8_t* out_ptr, uint16_t* out_len, si_cs_pt_status_type cs_status);
extern cs_pt_send_def parsing_cs_protocol(uint8_t* ptr, uint16_t len, uint8_t* out_ptr, uint16_t* out_len);
#endif /* CS_PROTOCOL_H */
