/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    App/app_ble.h
  * @author  MCD Application Team
  * @brief   Header for ble application
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2024 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef APP_BLE_H
#define APP_BLE_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "hci_tl.h"
#include <stdbool.h>
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/

typedef enum
{
  APP_BLE_IDLE,
  APP_BLE_FAST_ADV,
  APP_BLE_LP_ADV,
  APP_BLE_SCAN,
  APP_BLE_LP_CONNECTING,
  APP_BLE_CONNECTED_SERVER,
  APP_BLE_CONNECTED_CLIENT
} APP_BLE_ConnStatus_t;

/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* External variables --------------------------------------------------------*/
/* USER CODE BEGIN EV */

/* USER CODE END EV */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions ---------------------------------------------*/
void APP_BLE_Init(void);
APP_BLE_ConnStatus_t APP_BLE_Get_Server_Connection_Status(void);
extern bool user_adv_cancel(void);
extern bool use_ble_disconnection_start(void);
extern void user_adv_Request(APP_BLE_ConnStatus_t NewStatus);
/* USER CODE BEGIN EF */
/* [BLE-VEHICLE-ID] 차량 BLE 스캔/캡처 (점유 onset 1회, 상위 K개 후보 → 백엔드 전역배정) */
#define VEH_TOPK 3
extern void user_ble_scan_start(void);
extern void user_ble_scan_stop(void);
extern void user_ble_capture_begin(void);   /* 점유시 1회 캡처 시작(스캔 ON) */
extern void user_ble_capture_end(void);      /* 캡처윈도우 종료(스캔 OFF, top-K 확정) */
/* 캡처 결과 — cs_protocol이 0x36에 [count][hash4 rssi1]*N 로 덧붙여 송신 */
extern volatile uint8_t  g_vehicle_beacon_valid;
extern volatile uint8_t  g_vehicle_beacon_count;
extern volatile uint32_t g_vehicle_beacon_hash[VEH_TOPK];
extern volatile int8_t   g_vehicle_beacon_rssi[VEH_TOPK];
/* USER CODE END EF */

#ifdef __cplusplus
}
#endif

#endif /*APP_BLE_H */
