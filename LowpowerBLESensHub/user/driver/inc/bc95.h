#ifndef BC95_H
#define BC95_H
/*===========================================================================
							Commands 
===========================================================================*/

/*+++++++++++++++++++++++++++++++++++++++++++++
			기본 Commands
++++++++++++++++++++++++++++++++++++++++++++++*/
#define BC95_CMD_ANSWER_OK "OK"
#define BC95_CMD_ANSWER_ERROR "ERROR"
#define BC95_STX "AT"
#define BC95_READ_ETX '?' // ex) AT*NETNAME?
#define BC95_WRITE_ETX '=' // ex) AT+WSOSS=1
/*+++++++++++++++++++++++++++++++++++++++++++++
			단말 기본 정보 Commands
++++++++++++++++++++++++++++++++++++++++++++++*/
#define BC95_AT "AT" // UART 확인
#define BC95_ATI "ATI" // 모뎀정보 확인 
#define BC95_NCCID "+NCCID" // 유심 정보 읽어오기 AT+NCCID?, +NCCID:44123456789012345678
#define BC05_CFUN "+CFUN"
#define BC95_ATE0 "ATE0"		// echo mode
#define BC95_NRB "+NRB"			// Reboot
#define BC95_CFUN "+CFUN"		// Set UE Functionality  
#define BC95_CEREG "+CEREG"
#define BC95_CGATT "+CGATT"
#define BC95_CSQ "+CSQ" //+CSQ:<rssi>,<ber>, ex) +CSQ:31,99   
#define BC95_CIMI "+CIMI"		
#define BC95_CCLK "+CCLK" //+CCLK:18/11/09,05:36:42+32
#define BC95_CGSN "+CGSN" //AT+CGSN=1, +CGSN:490154203237511
#define BC95_CSCON "+CSCON"
#define BC95_NCONFIG "+NCONFIG" // AT+NCONFIG=AUTOCONNECT,FALSE, AT+NCONFIG=AUTOCONNECT,TRUE
#define BC95_NBAND "+NBAND" // AT+NBAND=5
#define BC95_NUESTATS "+NUESTATS" // 네트워크 정보 읽어오기
#define BC95_CGDCONT "+CGDCONT" // APN확인 및 설정 
#define BC95_NPOWERCLASS "+NPOWERCLASS" // Class 및 파워 설정
#define BC95_NLOGLEVEL "+NLOGLEVEL" //DM 포트 활성화/비활성화 , ex) 활성화: "PROTOCOL,normal", "APPLICATION,normal"   비활성화 : "PROTOCOL,none", "APPLICATION,none"
#define BC95_CPSMS "+CPSMS" 
#define BC95_CGMR "+CGMR"// 펌웨어 버전정보 확인

#define BC95_QLWSERVERIP "+QLWSERVERIP"
#define BC95_QLWEPNS "+QLWEPNS"
#define BC95_QLWMBSPS "+QLWMBSPS"
#define BC95_QBOOTSTRAPHOLDOFF "+QBOOTSTRAPHOLDOFF"
#define BC95_QGMR "+QGMR"// 모듈 펌웨어 버전정보 확인
#define BC95_NPIN "+NPIN" // ex) AT+NPIN=0,0000
#define BC95_CPIN "+CPIN" // ex) AT+CPIN?
/*+++++++++++++++++++++++++++++++++++++++++++++
			TCP & UDP AT Commands 
++++++++++++++++++++++++++++++++++++++++++++++*/
#define BC95_QREGSWT "+QREGSWT" //AT+QREGSWT=2\r
#define BC95_CGPADDR "+CGPADDR" //+CGPADDR:0,10.3.42.109\r
#define BC95_NSOCR "+NSOCR" //AT+NSOCR=STREAM,6,0,1\r
#define BC95_TCPSO "STREAM"
#define BC95_UDPSO "DGRAM"
#define BC95_NSOCO "+NSOCO" //AT+NSOCO=1,180.231.2.208,2222\r
#define BC95_NSOSD "+NSOSD" // AT+NSOSD=1,2,ABCD\r
#define BC95_NSOST "+NSOST" // AT+NSOST=1,220.180.239.212,8012,5,1245783132,100\r
#define BC95_NSONMI "+NSONMI"//Received the event message, +NSONMI:1,4
#define BC95_NSORF "+NSORF" //Read the message, AT+NSORF=1,4
#define BC95_NSOCL "+NSOCL" //Close the socket, AT+NSOCL=1
#define BC95_NSOCLI "+NSOCLI" // Socket Close Indicator (Response Only)
#define BC95_NSOSTF "+NSOSTF" // ex) AT+NSOSTF=0,220.180.239.212,8052,0x400,2,AB30
/*+++++++++++++++++++++++++++++++++++++++++++++
					EVENT
++++++++++++++++++++++++++++++++++++++++++++++*/
#define BC95_SEND_RESP "NSOSTR:"
#define BC95_QCOTA "+QCOTA"
#define BC95_QLWEVTIND "+QLWEVTIND" // 4, 0, 3:데이터전송가능상태, 8:FOTA가능상태, 5:FOTA시작
#define BC95_DFOTA_MSG "FIRMWARE"
#define BC95_DFOTA_SUCCESS "SUCCESS"//"FIRMWARE UPDATE SUCCESS" // 
#define BC95_DFOTA_FAIL "UPDATE FAIL"//"FIRMWARE UPDATE FAIL" // 
#define BC95_DFOTA_CHECK "UPDATE OVER"//"FIRMWARE UPDATE OVER" // 
#define BC95_PIN_ENABLE "+NUSIM: PIN REQUIRED" // PIN이 활성화되어있음
#define BC95_PUK_REQUIRED "+NUSIM: PUK REQUIRED" // PIN이 블록되어 PUK를 요구
#define BC95_PUK_BLOCK "+NUSIM: PUK BLOCKED" // PUK가 블록되어 아예 사용못함
/*+++++++++++++++++++++++++++++++++++++++++++++
			Customer Server info
++++++++++++++++++++++++++++++++++++++++++++++*/
#define CS_SER_IP "180.231.2.208"
#define CS_SER_PORT "2222"
#define BC95_SONUM_ONE "1"


/*===========================================================================
 
                        T Y P E   D E F
 
===========================================================================*/
typedef enum
{
	BC95_FS_START,
	BC95_FS_FIRMWARE_DOWNLOADING,
	BC95_FS_FIRMWARE_DOWNLOADED,
	BC95_FS_FIRMWARE_UPDATING,
	BC95_FS_REBOOT_CAUSE_SECURITY_FOTA_UPGRADE,
	BC95_FS_FIRMWARE_UPDATE_SUCCESS,
	BC95_FS_FIRMWARE_UPDATE_FAIL
}bc95_fota_state_def;


#pragma pack(push, 1)
typedef struct
{
	uint8_t msg_ver; // 고정 0x04  //HEX 표기
	uint8_t ctn[6]; // 단말 전화번호 AT+CIMI 45006[1222991158]  // 출력된IMSI의 오른쪽 10 자리 사용 (5byte) 00 12 22 99 11 58   // BCD 표기
	uint8_t power_uint; // 00 // 00일경우 배터리 잔여량 표기 한다는 의미 //BCD 표기
	uint8_t power_level[2]; // 100% : 01 00// 99%: 00 99  // BCD 표기
/* 
AT+NUESTATS
Signal power:-852 ***  RSRP = -85
Total power:-710
TX power:110 ***
TX time:712
RX time:16150
Cell ID:6333962 ***
ECL:0
SNR:-4 ***  -4
EARFCN:2554
PCI:208
RSRQ:-134
OPERATOR MODE:3
CURRENT BAND:5
OK 
*/
	uint8_t cell_id[4]; // HEX 표기//AT+NUESTATS Cell ID:6333962 // 6333962(10진수) -> 60A60A(16진수) // cell id : 4294967295(0xFFFFFFFF) 일경우는 예외처리로 다시 읽어야함.
	uint8_t rf_rsrp[2]; // BCD // -85 == 00 85
	uint8_t rf_sinr[2]; // BCD // -4 == 00 04
	uint8_t model_size;  // 8 
	uint8_t model_name[8]; //PEN95-01
/* 
AT+CGMR

SEBoot,V100R001C00SPC052

PROTOCOL,V100R001C00SPC052

APPLICATION,V100R001C00SPC052 // 뒤에 6자리만 파싱

SEMain,V100R001C00SPC052

RADIO,RF_020219_202403131959

OK
 */	
	uint8_t fw_ver_size; // 13
	uint8_t fw_ver[13]; // 0 2 . 0 0 4 / S P C 0 5 2 
	uint8_t tx_power[2]; // 110 -> 00 11 
	uint8_t gps_used; //미탑재 : 00 
	// uint8_t gps_lat[5]; // 위도 //미탑재일 경우 데이터 안넣어도 됨.
	// uint8_t gps_long[5]; // 경도 //미탑재일 경우 데이터 안넣어도 됨.
	uint8_t neighboe_cell_id_size; // 04 값  고정
	uint8_t neighboe_cell_id_pci[4]; //HEX 표기 // PCI 값 읽으면 됨. 208 == 0x0D -> 00 00 00 D0
	uint8_t ue_info; // HEX//  첫 부팅시 : 01 00 00 11   24시간마다 전송 시 : 01 00 00 10 
/* 
*******************************************************************************************************************************************************************
																UE INFO 1byte 필드 정의 
*******************************************************************************************************************************************************************												
													BAND INFO													  |
*******************************************************************************************************************************************************************																			
BAND1(LTE)		|	BAND 5(LTE)BAND |		7(LTE)n		|		78(5G)	   |	n257(5G)	  |		예비(5G)	  |		운영타입		 |		Report전송구분
*******************************************************************************************************************************************************************
1(사용)/0(미사용)|	1(사용)/0(미사용)|	1(사용)/0(미사용) |	1(사용)/0(미사용) |	1(사용)/0(미사용) |	1(사용)/0(미사용) |	1(고정형 )/0(이동형) |	1(부팅후)/0(주기전송)
*******************************************************************************************************************************************************************
*/
	uint8_t port_info[3]; // HEX //외부기기 연동안하기에  00 00 00 값 고정
	uint8_t reserved[3];  // HEX // F1 F1 F1 값 고정
}lguplus_qualityreport_type;
#pragma pack(pop)

#endif /* BC95 */
