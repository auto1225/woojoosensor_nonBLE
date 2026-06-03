// Copyright (c) Acconeer AB, 2024
// All rights reserved
// This file is subject to the terms and conditions defined in the file
// 'LICENSES/license_acconeer.txt', (BSD 3-Clause License) which is part
// of this source code package.

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "acc_hal_definitions_a121.h"
#include "acc_hal_integration_a121.h"
#include "acc_integration.h"
#include "acc_rss_a121.h"
#include "acc_version.h"
#include "ref_app_parking.h"
#include "user_common.h"
#include "acc_sensor.h"

static bool backup_car_detected;
/* [01.031] obstruction 온도 재캘 (Acconeer 권고: 기준 대비 ±20°C 변동 시 재캘) */
static int8_t obs_cal_temp = 127;        /* 마지막 obstruction 캘리브레이션 기준온도 (127=미설정) */
static bool   obs_recal_pending = false; /* 다음 측정 사이클에 obstruction 재캘 수행 플래그 */
acc_cal_result_t cal_result;
acc_cal_info_t cal_info;
#define DISTANCE_DETECT_M 0.05
#define DISTANCE_OFFSET 0.08
#define SENSOR_ID (1U)
#define DETECT_CNT_MAX 3
#if 0
int acc_ref_app_parking_main(int argc, char *argv[])
{
	(void)argc;
	(void)argv;
	ref_app_parking_config_t parking_config = { 0 };
	ref_app_parking_handle_t *handle        = NULL;

	// DBG_PRINT(TT_C_BLACK, "Acconeer software version %s\n", acc_version_get());

	const acc_hal_a121_t *hal = acc_hal_rss_integration_get_implementation();

	if (!acc_rss_hal_register(hal))
	{
		return EXIT_FAILURE;
	}

	ref_app_parking_set_config(PARKING_PRESET_GROUND, &parking_config);

	handle = ref_app_parking_handle_create(&parking_config, SENSOR_ID);
	if (handle == NULL)
	{
		// DBG_PRINT(TT_C_BLACK, "ref_app_parking_handle_create() failed\n");
		ref_app_parking_handle_destroy(handle);
		return EXIT_FAILURE;
	}

	if (!ref_app_parking_sensor_calibration(handle))
	{
		// DBG_PRINT(TT_C_BLACK, "ref_app_parking_sensor_calibration() failed\n");
		ref_app_parking_handle_destroy(handle);
		return EXIT_FAILURE;
	}

	if (!ref_app_parking_noise_calibration(handle))
	{
		// DBG_PRINT(TT_C_BLACK, "ref_app_parking_noise_calibration() failed\n");
		ref_app_parking_handle_destroy(handle);
		return EXIT_FAILURE;
	}

	if (parking_config.obstruction_detection_enabled)
	{
		if (!ref_app_parking_obstruction_calibration(handle))
		{
			// DBG_PRINT(TT_C_BLACK, "ref_app_parking_obstruction_calibration() failed\n");
			ref_app_parking_handle_destroy(handle);
			return EXIT_FAILURE;
		}
	}

	if (!ref_app_parking_sensor_prepare(handle))
	{
		// DBG_PRINT(TT_C_BLACK, "ref_app_parking_sensor_prepare() failed\n");
		ref_app_parking_handle_destroy(handle);
		return EXIT_FAILURE;
	}

	bool obstruction_detected = false;
	bool car_detected         = false;
//	uint32_t sensor_read_t1,sensor_read_t2;
	while (true)
	{
//		sensor_read_t1 = HAL_GetTick();

		if (!ref_app_parking_measure(handle, parking_config.frame_rate_app_driven))
		{
			// DBG_PRINT(TT_C_BLACK, "ref_app_parking_measure() failed");
			ref_app_parking_handle_destroy(handle);
			return EXIT_FAILURE;
		}

		bool data_reliable;

		if (!ref_app_parking_handle_indications(handle, &data_reliable))
		{
			// DBG_PRINT(TT_C_BLACK, "ref_app_parking_handle_indications() failed");
			ref_app_parking_handle_destroy(handle);
			return EXIT_FAILURE;
		}

		if (data_reliable)
		{
			if (parking_config.obstruction_detection_enabled)
			{
				ref_app_parking_obstruction_process(handle, &obstruction_detected);

				// DBG_PRINT(TT_C_BLACK, "obstruction_detected: %s", obstruction_detected ? "true" : "false");
			}

			ref_app_parking_process(handle, &car_detected);

			// DBG_PRINT(TT_C_BLACK, "car_detected: %s", car_detected ? "true" : "false");
		}

//		static int read_cnt;
//		sensor_read_t2 = HAL_GetTick();
//		uint32_t delta = sensor_read_t2 - sensor_read_t1;
		// DBG_PRINT(TT_C_BLACK, "delta:%d[ms], read count:%d",(int)delta ,(int)read_cnt++);
		osDelay(10);
	}

	ref_app_parking_handle_destroy(handle);

	// DBG_PRINT(TT_C_BLACK, "Application finished OK\n");

	return EXIT_SUCCESS;
}
#endif

#define USED_HIBERNATE 0
ref_app_parking_handle_t *parking_handle        = NULL;
ref_app_parking_config_t parking_config = { 0 };
int parking_init(void)
{
	// DBG_PRINT(TT_C_BLACK, "Acconeer software version %s\n", acc_version_get());

	const acc_hal_a121_t *hal = acc_hal_rss_integration_get_implementation();

	if (!acc_rss_hal_register(hal))
	{
		return EXIT_FAILURE;
	}

	ref_app_parking_set_config(PARKING_PRESET_GROUND, &parking_config);
	uint16_t threshold;
	/* 임계점 설정 */
	a121_setval_read(&threshold, NULL);
	parking_config.car_config.amplitude_threshold = (float)threshold;
	/* 설정 시작 */
	parking_handle = ref_app_parking_handle_create(&parking_config, SENSOR_ID);
	if (parking_handle == NULL)
	{
		// DBG_PRINT(TT_C_BLACK, "ref_app_parking_handle_create() failed\n");
		ref_app_parking_handle_destroy(parking_handle);
		return EXIT_FAILURE;
	}

	if (!ref_app_parking_sensor_calibration(parking_handle))
	{
		// DBG_PRINT(TT_C_BLACK, "ref_app_parking_sensor_calibration() failed\n");
		ref_app_parking_handle_destroy(parking_handle);
		return EXIT_FAILURE;
	}

	if (!ref_app_parking_noise_calibration(parking_handle))
	{
		// DBG_PRINT(TT_C_BLACK, "ref_app_parking_noise_calibration() failed\n");
		ref_app_parking_handle_destroy(parking_handle);
		return EXIT_FAILURE;
	}

	if (parking_config.obstruction_detection_enabled)
	{
		if (!ref_app_parking_obstruction_calibration(parking_handle))
		{
			// DBG_PRINT(TT_C_BLACK, "ref_app_parking_obstruction_calibration() failed\n");
			ref_app_parking_handle_destroy(parking_handle);
			return EXIT_FAILURE;
		}
	}

	if (!ref_app_parking_sensor_prepare(parking_handle))
	{
		// DBG_PRINT(TT_C_BLACK, "ref_app_parking_sensor_prepare() failed\n");
		ref_app_parking_handle_destroy(parking_handle);
		return EXIT_FAILURE;
	}

	#if USED_HIBERNATE 
	acc_hal_integration_sensor_supply_on(SENSOR_ID);
	acc_hal_integration_sensor_disable(SENSOR_ID);
	acc_hal_integration_sensor_enable(SENSOR_ID);
	if (!acc_sensor_hibernate_on(SENSOR_ID))
	{
		DBG_PRINT(TT_C_BLACK,"acc_sensor_hibernate_on failed\n");
		ref_app_parking_handle_destroy(parking_handle);
		return EXIT_FAILURE;
	}	
	#endif
	acc_hal_integration_sensor_disable(SENSOR_ID);
	acc_hal_integration_sensor_supply_off(SENSOR_ID);
	return EXIT_SUCCESS;
}

void check_car_detection(bool *car_detected, bool *old_car_detected)
{
	static uint8_t detect_cnt;
	if(*car_detected != *old_car_detected)
	{
		detect_cnt++;
		/* 최종적으로 차가 있음을 감지하게 될 경우  */ 
		if(detect_cnt >= DETECT_CNT_MAX)
		{
			*old_car_detected = *car_detected;
			detect_cnt = 0;
			// DBG_PRINT(TT_C_MAGENTA,"Car:%s, check OK",*car_detected ? "true" : "false");
		}
		else
		{
			// DBG_PRINT(TT_C_MAGENTA,"Car:%s, checking..., retry:%d/%d",*car_detected ? "true" : "false",(int)detect_cnt,(int)DETECT_CNT_MAX);
			*car_detected = *old_car_detected;
		}
	}
	else
	{
		detect_cnt = 0;
	}
}

int parking_main(a121_parking_type* out)
{
	bool obstruction_detected = false;
	bool car_detected         = false;
	float min,mid,max;
	float dis_min,dis_mid,dis_max;
	int8_t temp;
	float noise_lvl;

	acc_hal_integration_sensor_supply_on(SENSOR_ID);
	acc_hal_integration_sensor_enable(SENSOR_ID);
	if (!ref_app_parking_sensor_prepare(parking_handle))
	{
		// DBG_PRINT(TT_C_BLACK, "ref_app_parking_sensor_prepare() failed\n");
		ref_app_parking_handle_destroy(parking_handle);
		return EXIT_FAILURE;
	}

	#if USED_HIBERNATE
	if (!acc_sensor_hibernate_off(SENSOR_ID))
	{
		DBG_PRINT(TT_C_BLACK,"acc_sensor_hibernate_off failed\n");
		ref_app_parking_handle_destroy(parking_handle);
		return EXIT_FAILURE;
	}
	#endif
	/* [01.031] 온도 ±20°C 드리프트 시 obstruction 재캘 (센서 awake·측정 직전 = init과 동일 지점) */
	if (parking_config.obstruction_detection_enabled && obs_recal_pending)
	{
		ref_app_parking_obstruction_calibration(parking_handle);
		obs_recal_pending = false;
	}
	if (!ref_app_parking_measure(parking_handle, parking_config.frame_rate_app_driven))
	{
		// DBG_PRINT(TT_C_BLACK, "ref_app_parking_measure() failed\n");
		ref_app_parking_handle_destroy(parking_handle);
		return EXIT_FAILURE;
	}

	bool data_reliable;

	if (!ref_app_parking_handle_indications(parking_handle, &data_reliable))
	{
		// DBG_PRINT(TT_C_BLACK, "ref_app_parking_handle_indications() failed\n");
		ref_app_parking_handle_destroy(parking_handle);
		return EXIT_FAILURE;
	}
	#if USED_HIBERNATE 
	if (!acc_sensor_hibernate_on(SENSOR_ID))
	{
		DBG_PRINT(TT_C_BLACK,"acc_sensor_hibernate_on failed\n");
		ref_app_parking_handle_destroy(parking_handle);
		return EXIT_FAILURE;
	}	
	#endif
	acc_hal_integration_sensor_disable(SENSOR_ID);
	acc_hal_integration_sensor_supply_off(SENSOR_ID);

	if (data_reliable)
	{
		if (parking_config.obstruction_detection_enabled)
		{
			/* 차량감지 하는데 있어서 장해물이 있는지 확인 */
			ref_app_parking_obstruction_process(parking_handle, &obstruction_detected);
		}

		/* 차량감지 여부 확인 */
		ref_app_parking_process(parking_handle, &car_detected);
		parking_output_energy(&min,&mid,&max);
		parking_output_weighted_distance(&dis_min,&dis_mid,&dis_max);
		parking_output_temp(&temp, &noise_lvl);
		// DBG_PRINT(TT_C_MAGENTA,"car:%s,obs:%d,DT->min:%.2fm,mid:%.2fm,max:%.2fm, energy->min:%.2f,mid:%.2f,max:%.2f",car_detected ? "true" : "false",obstruction_detected, dis_min, dis_mid, dis_max,min,mid,max);
		// UART_PRINT("[Cal]car:%d, T:%d,NT:%.2f, DT->%.2fm, %.2fm, %.2fm, EN->%.2f, %.2f, %.2f",car_detected, temp, noise_lvl, dis_min, dis_mid, dis_max,min,mid,max);

		/* [출차 가속] 상대낙폭 기반 빠른 출차.
		 *  원인: 빈자리 baseline 에너지가 amplitude_threshold(절대임계)보다 높을 수 있어,
		 *        차가 빠져 에너지가 급락(예:1300->30)해도 objects_present(에너지>임계)는 한동안 True로 남아
		 *        노이즈가 임계 밑으로 천천히 가라앉는 ~100초 동안 점유로 오인됨(입차는 임계 훌쩍 넘어 빠름->비대칭).
		 *  해법: 점유 피크 대비 현재(최신)에너지(max=signature_history[2])가 15% 미만으로 2연속 급락하면
		 *        절대임계 무관 즉시 출차 확정(비율판정=스케일무관 + 2연속=글리치면역). 입차 로직은 불변. */
		{
			static float   s_occ_peak = 0.0f;
			static uint8_t s_drop_cnt = 0;
			if (car_detected && max > s_occ_peak) { s_occ_peak = max; }
			if (car_detected && s_occ_peak > 0.0f && max < s_occ_peak * 0.15f)
			{
				if (++s_drop_cnt >= 2) { car_detected = false; }
			}
			else
			{
				s_drop_cnt = 0;
			}
			if (!car_detected) { s_occ_peak = 0.0f; s_drop_cnt = 0; }
		}

		if(parking_a121_calibration_check())
		{
			car_detected = backup_car_detected;
		}
		else
		{
			backup_car_detected = car_detected;
		}
		out->car = car_detected;
		out->obstruction = obstruction_detected;
		out->temp = temp;
		/* [01.031] obstruction 기준온도 대비 ±20°C 드리프트 감시 → 다음 사이클 재캘 예약 */
		if (parking_config.obstruction_detection_enabled)
		{
			if (obs_cal_temp == 127)
			{
				obs_cal_temp = temp; /* 최초 기준온도 설정 */
			}
			else if ((temp - obs_cal_temp > 20) || (obs_cal_temp - temp > 20))
			{
				obs_recal_pending = true;
				obs_cal_temp = temp;
			}
		}
		out->min = (uint16_t)(min * 100);
		out->max = (uint16_t)(max * 100);
		EVT_PRINT("car:%d,T:%d,DT1:%.2f,DT2:%.2f,DT3:%.2f,EN1:%.2f,EN2:%.2f,EN3:%.2f",car_detected ,temp, dis_min, dis_mid, dis_max, min,mid,max);

		return EXIT_SUCCESS;
	}
	else
	{
		return EXIT_FAILURE;
	}
}
