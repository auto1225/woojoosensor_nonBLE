#ifndef RAK3172_H
#define RAK3172_H
/*===========================================================================
							Commands 
===========================================================================*/

/*+++++++++++++++++++++++++++++++++++++++++++++
			기본 Commands
++++++++++++++++++++++++++++++++++++++++++++++*/
#define RAK3172_CMD_ANSWER_OK "OK"
#define RAK3172_CMD_ANSWER_ERROR "ERROR" //AT_ERROR
#define RAK3172_STX "AT"
#define RAK3172_READ_ETX '?' // ex) AT*NETNAME?
#define RAK3172_WRITE_ETX '=' // ex) AT+WSOSS=1
#define RAK3172_BUSY_ERROR "AT_BUSY_ERROR"
/*+++++++++++++++++++++++++++++++++++++++++++++
			단말 기본 정보 Commands
++++++++++++++++++++++++++++++++++++++++++++++*/
#define RAK3172_AT "AT" // "AT"
#define RAK3172_NWM "+NWM" // AT+NWM=1
#define RAK3172_NJM "+NJM" // AT+NJM=1
#define RAK3172_CFM "+CFM"		// AT+CFM=1
#define RAK3172_CLASS "+CLASS"			// AT+CLASS=A
#define RAK3172_BAND "+BAND" // AT+BAND=7
#define RAK3172_DR "+DR" // AT+DR=5
#define RAK3172_LPM "+LPM"// AT+LPM=1
#define RAK3172_LPMLVL "+LPMLVL" //AT+LPMLVL=2
#define RAK3172_ADR "+ADR" //AT+ADR=0
#define RAK3172_TXP "+TXP" //AT+TXP=0
#define RAK3172_LBT "+LBT" //AT+TXP=1
/*+++++++++++++++++++++++++++++++++++++++++++++
			key 설정
++++++++++++++++++++++++++++++++++++++++++++++*/
#define RAK3172_DEVEUI "+DEVEUI" //AT+DEVEUI=? or AT+DEVEUI="xxxxxxxxxxxxxxxx"
#define RAK3172_APPEUI "+APPEUI" //AT+APPEUI=? or AT+APPEUI="xxxxxxxxxxxxxxxx"
#define RAK3172_APPKEY "+APPKEY" //AT+APPKEY=? or AT+APPKEY="xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"
/*+++++++++++++++++++++++++++++++++++++++++++++
					join 
++++++++++++++++++++++++++++++++++++++++++++++*/
#define RAK3172_NJS "+NJS" //AT+NJS=?
#define RAK3172_JOIN "+JOIN" //AT+JOIN=1:0:10:8
/*+++++++++++++++++++++++++++++++++++++++++++++
				감도
++++++++++++++++++++++++++++++++++++++++++++++*/
#define RAK3172_RSSI "+RSSI" //AT+RSSI=?, AT+RSSI=0
#define RAK3172_SNR "+SNR" //AT+SNR=?, AT+SNR=0
/*+++++++++++++++++++++++++++++++++++++++++++++
				send & receive
++++++++++++++++++++++++++++++++++++++++++++++*/
#define RAK3172_LINKCHECK "+LINKCHECK" //AT+LINKCHECK=1
#define RAK3172_SEND "+SEND" //AT+SEND=2:12345678
/*+++++++++++++++++++++++++++++++++++++++++++++
				Test
++++++++++++++++++++++++++++++++++++++++++++++*/
#define RAK3172_CW "+CW" //AT+CW=868000000:20:60
/*+++++++++++++++++++++++++++++++++++++++++++++
					EVENT
++++++++++++++++++++++++++++++++++++++++++++++*/
#define RAK3172_BOOT "RAKwireless" // RAKwireless RAK3172
#define RAK3172_EVT_RX "+EVT:RX" //+EVT:RX_1:-25:10:UNICAST:1:aabbccdd
#define RAK3172_EVT_JOIN_OK "+EVT:JOINED"
#define RAK3172_EVT_JOIN_FAIL "+EVT:JOIN_FAILED"//+EVT:JOIN_FAILED_RX_TIMEOUT
#define RAK3172_EVT_JOIN_TIMEOUT "+EVT:JOIN_FAILED_RX_TIMEOUT"
#define RAK3172_EVT_SEND_OK "+EVT:SEND_CONFIRMED_OK"
#define RAK3172_EVT_SEND_FAIL "+EVT:SEND_CONFIRMED_FAILED"
#define RAK3172_EVT_TX_DONE "+EVT:TX_DONE" // [FIX] 비확인형(CFM=0) 송신완료 이벤트
#define RAK3172_EVT_LINK_CHECK "+EVT:LINKCHECK"



/*===========================================================================

                        T Y P E   D E F

===========================================================================*/

#endif /* RAK3172 */
