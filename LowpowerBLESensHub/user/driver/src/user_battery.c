/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*

							user_battery.c

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

    Created on: 2024. 5. 9.
    Author: songkw
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/
#include "user_common.h"
/*===========================================================================

								M A C R O

===========================================================================*/
#define DIGITAL_SCALE_12BITS             ((uint32_t) 0xFFF)
#define VREF        3.3
#define ADC_RES     DIGITAL_SCALE_12BITS // 4095
#define NUM_SAMPLES 10  // 샘플의 수

#define ADC_CHECK_VOLTAGE_LVL 3.0//3.3
#define ADC_CHECK_VOLTAGE_LVL_OFFSET 0.165//0.05
// 전압과 오프셋 범위 설정
#define VOLTAGE_MIN 2.17
#define VOLTAGE_MAX 3.25
#define OFFSET_MIN 0.06
#define OFFSET_MAX 0.1

#define SLOPE ((OFFSET_MAX - OFFSET_MIN) / (VOLTAGE_MAX - VOLTAGE_MIN))
#define INTERCEPT (OFFSET_MIN - (SLOPE * VOLTAGE_MIN))

/*===========================================================================

								T Y P E   D E F

===========================================================================*/
typedef struct {
    uint16_t voltage;    // 전압 (V)
    uint8_t percentage;   // 잔량 (%)
} BatteryLevel;


/*===========================================================================

								Local Variable

===========================================================================*/
const BatteryLevel batteryTable[] = 
{
	{325, 100},
	{324, 100},
	{323, 100},
	{322, 100},
	{321, 100},
	{320, 100},
	{319, 100},
	{318, 100},
	{317, 100},
	{316, 100},
	{315, 100},
	{314, 100},
	{313, 100},
	{312, 100},
	{311, 100},
	{310, 95},
	{309, 95},
	{308, 95},
	{307, 95},
	{306, 95},
	{305, 95},
	{304, 95},
	{303, 95},
	{302, 95},
	{301, 95},
	{300, 90},
	{299, 90},
	{298, 90},
	{297, 90},
	{296, 90},
	{295, 90},
	{294, 90},
	{293, 90},
	{292, 90},
	{291, 90},
	{290, 90},
	{289, 90},
	{288, 85},
	{287, 85},
	{286, 85},
	{285, 85},
	{284, 85},
	{283, 80},
	{282, 80},
	{281, 70},
	{280, 70},
	{279, 60},
	{278, 60},
	{277, 50},
	{276, 50},
	{275, 50},
	{274, 40},
	{273, 40},
	{272, 40},
	{271, 40},
	{270, 30},
	{269, 30},
	{268, 30},
	{267, 30},
	{266, 20},
	{265, 20},
	{264, 20},
	{263, 20},
	{262, 20},
	{261, 20},
	{260, 20},
	{259, 20},
	{258, 20},
	{257, 20},
	{256, 20},
	{255, 20},
	{254, 20},
	{253, 20},
	{252, 20},
	{251, 20},
	{250, 20},
	{249, 10},
	{248, 10},
	{247, 10},
	{246, 10},
	{245, 10},
	{244, 10},
	{243, 10},
	{242, 10},
	{241, 10},
	{240, 10},
	{239, 10},
	{238, 10},
	{237, 10},
	{236, 10},
	{235, 10},
	{234, 10},
	{233, 10},
	{232, 10},
	{231, 10},
	{230, 10},
	{229, 10},
	{228, 10},
	{227, 10},
	{226, 10},
	{225, 10},
	{224, 10},
	{223, 10},
	{222, 10},
	{221, 10},
	{220, 10},
	{219, 10},
	{218, 10},
	{217, 10}
};
static uint16_t battery_percent;
/*===========================================================================

								Variable

===========================================================================*/
/*===========================================================================

								callback Func.

===========================================================================*/
/*===========================================================================

								Local Func.

===========================================================================*/

/*===========================================================================
FUNCTION calculate_offset

DESCRIPTION
전압에 따른 오프셋 계산 함수
𝑦 = 𝑚𝑥+𝑏
y = 오프셋 값
x = 전압 값
m = 기울기 (전압에 따른 오프셋 변화율)
b = 절편 (전압이 0일 때의 오프셋 값)
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
double calculate_offset(double voltage) 
{
    return ((SLOPE * voltage) + INTERCEPT);
}
/*===========================================================================
FUNCTION swap

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void swap(uint32_t *a, uint32_t *b) {
    uint32_t temp = *a;
    *a = *b;
    *b = temp;
}
/*===========================================================================
FUNCTION bubbleSort

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void bubbleSort(uint32_t* arr, uint32_t n) {
    for (uint32_t i = 0; i < n - 1; i++) {
        for (uint32_t j = 0; j < n - i - 1; j++) {
            if (arr[j] < arr[j + 1]) {
                swap(&arr[j], &arr[j + 1]);
            }
        }
    }
}
/*===========================================================================
FUNCTION Rounding

DESCRIPTION
	Rounding( 9.3453456, 3 ) -> 9.345
	Rounding( 9.3453456, 5 ) -> 9.34535
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
double Rounding( double x, int digit )
{
  #if 1
  uint32_t pow = 1;
  uint32_t floor = 0;
  double d_floor = 0;
  double round_val = 5;

  // x = 3.1556
  // digit 2
  for(uint8_t i = 0; i < digit; i++)
  {
    pow = pow * 10;
  }
  //pow = 100
  round_val = round_val / (pow * 10);// 5 / (100*10) = 0.005
  d_floor = x + round_val; // 3.1556 + 0.005 = 3.1606
  floor = d_floor * pow; // 3.1606 * 100 = 316
  d_floor = (double)(floor / (pow * 1.0f)); // 316 / 100 = 3.16
  d_floor = d_floor + 0.0000005; // offset
	return d_floor;
  #else
  return ( floor( (x) * pow(10.0, digit) + 0.5f ) / pow(10.0, digit) );
  #endif
}
/*===========================================================================
FUNCTION User_Battery_init

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
static void User_Battery_init(void)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	__HAL_RCC_GPIOA_CLK_ENABLE();
//	__HAL_RCC_GPIOE_CLK_ENABLE();

	GPIO_InitStruct.Pin = BAT_ADC_EN_Pin;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	HAL_GPIO_Init(BAT_ADC_EN_GPIO_Port, &GPIO_InitStruct);
//	GPIO_InitStruct.Pin = BAT_LOAD_EN_Pin;
//	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
//	GPIO_InitStruct.Pull = GPIO_NOPULL;
//	HAL_GPIO_Init(BAT_LOAD_EN_GPIO_Port, &GPIO_InitStruct);

    // ADC 설정을 여기에 구현
	MX_ADC1_Init();
	/* Run the ADC calibration in single-ended mode */
	if (HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED) != HAL_OK)
	{
		/* Calibration Error */
		Error_Handler();
	}
	HAL_GPIO_WritePin(BAT_ADC_EN_GPIO_Port, BAT_ADC_EN_Pin, GPIO_PIN_SET);
}
/*===========================================================================
FUNCTION User_Battery_Deinit

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
static void User_Battery_Deinit(void)
{
	HAL_GPIO_WritePin(BAT_ADC_EN_GPIO_Port, BAT_ADC_EN_Pin, GPIO_PIN_RESET);
//	HAL_GPIO_WritePin(BAT_LOAD_EN_GPIO_Port, BAT_LOAD_EN_Pin, GPIO_PIN_RESET);
	GPIO_InitTypeDef GPIO_InitStruct = {0};
    // ADC 설정을 여기에 구현

	#if HW_PERI_VER 
	#else
	GPIO_InitStruct.Pin = BAT_LOAD_EN_Pin;
	GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
	GPIO_InitStruct.Pull = GPIO_PULLDOWN;
	HAL_GPIO_Init(BAT_LOAD_EN_GPIO_Port, &GPIO_InitStruct);
	#endif
	GPIO_InitStruct.Pin = BAT_ADC_EN_Pin;
	GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
	GPIO_InitStruct.Pull = GPIO_PULLDOWN;
	HAL_GPIO_Init(BAT_ADC_EN_GPIO_Port, &GPIO_InitStruct);


	HAL_ADC_DeInit(&hadc1);
}
/*===========================================================================
FUNCTION ADC_Read

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
static uint32_t ADC_Read(void)
{
	uint32_t adc = 0;

	if(HAL_ADC_PollForConversion(&hadc1, 10) != HAL_OK)
    {
        /* ADC conversion start error */
        Error_Handler();
    }
	else
	{
		adc = HAL_ADC_GetValue(&hadc1);
	}
    return adc; // 임시 반환값
}
/*===========================================================================
FUNCTION calculateVoltage

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
static double calculateVoltage(uint32_t adcValue)
{
    return (adcValue * VREF) / ADC_RES;
}

/*===========================================================================
FUNCTION estimateBatteryPercentage

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
static int estimateBatteryPercentage(double voltage) 
{
	int i = 0;
	uint16_t u16_voltage = voltage * 100;
    for (i = 0; i < sizeof(batteryTable) / sizeof(BatteryLevel); i++)
    {
    	if (u16_voltage >= batteryTable[i].voltage)//        if (voltage >= batteryTable[i].voltage)
        {
            return (int)batteryTable[i].percentage;
        }
    }
    return 0;
}
/*===========================================================================
FUNCTION compare

DESCRIPTION
(fa > fb)는 fa가 fb보다 크면 true이고, true는 정수로 표현될 때 1입니다.
(fa < fb)는 fa가 fb보다 작으면 true이고, 여기서도 true는 1입니다.
따라서 fa가 fb보다 크면 (1 - 0)을 반환하고, fa가 fb보다 작으면 (0 - 1)을 반환하며, 두 값이 같으면 (0 - 0)을 반환합니다
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
static int compare(const void *a, const void *b) 
{
    double fa = *(const double*)a;
    double fb = *(const double*)b;
    
    return (fa > fb) - (fa < fb);
}
/*===========================================================================
FUNCTION medianVoltage

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
static double medianVoltage(double* voltages) 
{
    qsort(voltages, NUM_SAMPLES, sizeof(double), compare);
    if (NUM_SAMPLES % 2 == 0) {
        return (voltages[NUM_SAMPLES/2 - 1] + voltages[NUM_SAMPLES/2]) / 2.0;
    } else {
        return voltages[NUM_SAMPLES/2];
    }
}
/*===========================================================================
FUNCTION battery_error_check

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
static void battery_error_check(double voltage)
{
	static bool check;

	if(check == false)
	{
		/* battery 오류 체크 */
		if((voltage >= (ADC_CHECK_VOLTAGE_LVL - ADC_CHECK_VOLTAGE_LVL_OFFSET)) && (voltage <= (ADC_CHECK_VOLTAGE_LVL + ADC_CHECK_VOLTAGE_LVL_OFFSET))) 
		{
			system_init_check_set(SYSINIT_ADC, true);
		}
		else
		{
			system_init_check_set(SYSINIT_ADC, false);
		}
		check = true;
	}
}
/*===========================================================================

								Shared Func.

===========================================================================*/
/*===========================================================================
FUNCTION user_battery_read

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
int user_battery_read(void)
{
    /* 활성화 */
	User_Battery_init();
    /* 측정 시작 */
	double voltageSamples[NUM_SAMPLES];
//	uint32_t adcSamples[NUM_SAMPLES];
	uint32_t adc = 0;
	if(HAL_ADC_Start(&hadc1))
	{
		/* ADC conversion start error */
		Error_Handler();
	}
	/* Default */
	user_HAL_Delay(5);
	for (int i = 0; i < NUM_SAMPLES; i++)
	{
		adc = ADC_Read();
		voltageSamples[i] = calculateVoltage(adc);
//		adcSamples[i] = adc;
	}
    double medianVoltageValue = (medianVoltage(voltageSamples) * 2);
	double offset = calculate_offset(medianVoltageValue);
	double Sumoffsetvoltage = medianVoltageValue + offset;
    int percentage = estimateBatteryPercentage(Sumoffsetvoltage);
	if(HAL_ADC_Stop(&hadc1))
	{
		/* ADC conversion start error */
		Error_Handler();
	}
    /* 비활성화 */
    User_Battery_Deinit();// 비활성화

	/* battery 오류 체크 */
	battery_error_check(Sumoffsetvoltage);	
	CLI_PRINT("\r\nMedian Voltage:%.2f(%.2f+%.2f)V, Battery:%d%%\r\n",Sumoffsetvoltage, medianVoltageValue, offset, percentage);
	battery_percent = percentage;
    return percentage;
}

/*===========================================================================
FUNCTION battery_percent_get

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
uint16_t battery_percent_get(void)
{
  return battery_percent;
}
