#ifndef TASK_INC_BLETASK_H_
#define TASK_INC_BLETASK_H_
/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*

							bletask.h

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

    Created on: 2024. 2. 3.
    Author: songkw
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/

/*===========================================================================

								M A C R O

===========================================================================*/

/*===========================================================================

								T Y P E   D E F

===========================================================================*/
typedef enum {
	BLE_NONE_F,
	BLE_PRIORITY_TEST_E,
	BLE_TIMER_TIMEOUT_E,
	BLE_CONNECTION_E,
	BLE_FAST_ADV_ENABLED_F,
	BLE_LP_ADV_ENABLED_F,
	BLE_ADV_DISABLED_F,
	BLE_RF_TEST_F,
	BLE_FORCE_DISCONNECTION_F,
	BLE_DATA_RECV_F,
	BLE_DATA_SEND_F,
	BLE_SCAN_ONCE_F,   // [BLE-VEHICLE-ID] 점유 발생시 차량 비콘 1회 스캔(캡처윈도우)

	BLE_MAX_F
} ble_name_type;
typedef struct {
	ble_name_type              cmd;
	osThreadId_t id;
} ble_hdr_type;

typedef struct {
	ble_hdr_type hdr;
	uint8_t* ptr;
} ble_common_type;
typedef struct {
	ble_hdr_type hdr;
	bool status;
} ble_connect_status_type;
typedef struct {
	ble_hdr_type hdr;
	uint8_t buffer[255];
	uint8_t len;
} ble_data_type;
typedef union ble_cmd_u {
	/* protect */
	ble_hdr_type hdr;
	/* add */
	ble_common_type	common;
	ble_connect_status_type conn;
	ble_data_type data;
} ble_cmd_type;
/*===========================================================================

								Local Variable

===========================================================================*/

/*===========================================================================

								Variable

===========================================================================*/
/*===========================================================================

								callback Func.

===========================================================================*/
/*===========================================================================

								Local Func.

===========================================================================*/
void BLETaskTimerCb(void *argument);
void BLETask(void *argument);
/*===========================================================================

								Shared Func.

===========================================================================*/
extern void BLETask_common_messageput(ble_name_type cmd, bool sync);
extern void BLETask_isr_common_messageput(ble_name_type cmd);
extern void BLETask_connect_status_set(bool connection);
extern bool BLETask_connect_status_get(void);
extern void BLETask_fwupdate_mode_set(bool mode);
extern bool BLETask_fwupdate_mode_get(void);
extern void BLETask_conn_messageput(bool conn);
extern void BLETask_recv_messageput(uint8_t* ptr, uint8_t len);
extern void BLETask_send_messageput(uint8_t* ptr, uint8_t len);
extern bool BLETask_adv_status_get(void);
#endif /* TASK_INC_BLETASK_H_ */
