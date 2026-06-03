/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*

							sensortask.h

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

    Created on: 2024. 2. 2.
    Author: songkw
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/

/*===========================================================================

								M A C R O

===========================================================================*/
#define SENSOR_BUFFER_SIZE	 64
#define SENSOR_DEBUG_SEND_BUFFER_SIZE_MAX 90

/* VL53l0x */
#define VL53L0X_READ_TIME_SET_MS 1000//10000
#define VL53L0X_THRESHHOLD_HIGH 600
#define VL53L0X_THRESHHOLD_LOW 500   //20
#define LONG_RANGE

#define VL53L0X_TIMER_TIMEOUT_MS (VL53L0X_READ_TIME_SET_MS + 5000)
#define VL53L0X_TIMER_TIMEOUT_COUNT_MAX 3

/* A121 */
#define A121_DEFAULT_THRESHOLD_MIN 1
#define A121_DEFAULT_THRESHOLD_MAX 400
#define A121_DEFAULT_THRESHOLD 15 // Acconeer GROUND preset 공식 기본값(15, ×노이즈). 낮으면 케이싱반사 오검출↑(플래핑). 현장 재검증 권장. (이전:10)
#define A121_DEFAULT_PERIOD 7 // 측정주기 7초(출차 응답속도↑). 10초=공식preset 안정성/전력. (사용자 요청: 7)
#define A121_DEFAULT_PERIOD_MAX 300
#define A121_FIRE_ALARM_TEMP 70  // 화재 경보 온도 한계
#define A121_HYSTERESIS 5    // 히스테리시스 폭 (5°C)
#define A121_CONFIRMATION_THRESHOLD 2 // 경보 발생 전 확인할 연속 샘플 수
/*===========================================================================

								T Y P E   D E F

===========================================================================*/
typedef struct {
    int8_t current_temp;       // 현재 온도
    bool fire_alarm;           // 화재 경보 상태
	uint8_t consecutive_high_reads; // 연속 초과 횟수
} A121_TemperatureSensor;

typedef enum {
	SPS_NONE,
	/* TOF */
	SPS_TOF,
	SPS_A121,
	/* max */
	SPS_MAX
} sensor_protocol_set_type;
typedef struct
{
	uint32_t unixtime;
	def_a121_info a121;
	uint16_t battery_life;
}def_sensor_info;

typedef struct
{
	nv_sensor_a121_group_type a121;
}sensor_info_var_type;

typedef enum {
	SENSOR_NONE_F,
	SENSOR_TIMER_TIMEOUT_E,
	SENSOR_PRIORITY_TEST_E,
	SENSOR_INIT_F,
	SENSOR_READ_START_F,
	SENSOR_READ_END_F,
	SENSOR_READ_ACQUIRE_F,
	SENSOR_READ_RELEASE_F,
	SENSOR_MAX_F
} sensor_name_type;
typedef struct {
	sensor_name_type              cmd;
	osThreadId_t id;
} sensor_hdr_type;
typedef struct {
	sensor_hdr_type              hdr;
	uint8_t						data[8];
	uint8_t* ptr;
	uint32_t cnt;
} sensor_common_type;
typedef union sensor_cmd_u {
	/* protect */
	sensor_hdr_type              hdr;
	/* add */
	sensor_common_type	common;
} sensor_cmd_type;


/*===========================================================================

								Local Variable

===========================================================================*/

/*===========================================================================

								Variable

===========================================================================*/

/*===========================================================================

								Local Func.

===========================================================================*/
void SensorTask(void *argument);
void SensorTaskTimerCb(void *argument);

/*===========================================================================

								Shared Func.

===========================================================================*/
extern void sensor_time_incTick(void);
extern void sensor_time_check_start(void);
extern bool a121_setval_read(uint16_t* threshold, uint16_t* period);
extern void SensorTask_common_messageput(sensor_name_type cmd, bool sync);
void sensor_data_get(sensor_protocol_set_type protocol_type, def_sensor_info* inout);
void sensor_data_set(sensor_protocol_set_type protocol_type, void* in);
extern void get_sens_info_var(sensor_info_var_type* inout);
extern void set_sens_info_var(sensor_info_var_type in);
