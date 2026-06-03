// Copyright (c) Acconeer AB, 2024
// All rights reserved
// This file is subject to the terms and conditions defined in the file
// 'LICENSES/license_acconeer.txt', (BSD 3-Clause License) which is part
// of this source code package.

#ifndef REF_APP_PARKING_MAIN_H_
#define REF_APP_PARKING_MAIN_H_


typedef struct 
{
    bool car; // 자동차 감지여부 
    bool obstruction; // 장해물 감지여부
    int8_t temp; // 온도
    uint16_t min; // 가중치
    uint16_t max; // 가중치
}a121_parking_type;

/**
 * @brief Parking application
 *
 * @return Returns EXIT_SUCCESS if successful, otherwise EXIT_FAILURE
 */
int acc_ref_app_parking_main(int argc, char *argv[]);

int parking_init(void);
int parking_main(a121_parking_type* out);

#endif
