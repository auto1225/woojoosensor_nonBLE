/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*

							user_lowpower.c

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

    Created on: 2024. 1. 31.
    Author: songkw
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/
#include "common.h"
/*===========================================================================

								M A C R O

===========================================================================*/
#define FEATURE_LED2_ENABLE 1
/*===========================================================================

								T Y P E   D E F

===========================================================================*/
typedef struct
{
	uint32_t MODER;               /*!< GPIO port mode register              */
	uint32_t OTYPER;              /*!< GPIO port output type register       */
	uint32_t OSPEEDR;             /*!< GPIO port output speed register      */
	uint32_t PUPDR;               /*!< GPIO port pull-up/pull-down register */
	uint32_t AFR[2];              /*!< GPIO alternate function registers    */
	uint32_t ASCR;                /*!< GPIO analog switch control register  */
	uint32_t RCC_GPIO_CLK_ENABLE; /*!< GPIO Port Clock Enable               */
} gpio_config_t;
/*===========================================================================

								Local Variable

===========================================================================*/
RCC_OscInitTypeDef prepare_saved_rcc_oscinitstruct;
RCC_ClkInitTypeDef prepare_saved_rcc_clkinitstruct;
uint32_t           prepare_saved_flatency;
gpio_config_t saved_gpio_status[5];

static uint32_t lp_enter_ms;
static uint32_t lp_enter_exit_ms;
static uint32_t lp_enter_exit_cnt;
/*===========================================================================

								Variable

===========================================================================*/

/*===========================================================================

								Local Func.

===========================================================================*/

/*===========================================================================

								Shared Func.

===========================================================================*/


static bool get_gpio_port_clock(GPIO_TypeDef *gpio_bank)
{
	if (gpio_bank == GPIOA)
	{
		return __HAL_RCC_GPIOA_IS_CLK_ENABLED();
	}
	else if (gpio_bank == GPIOB)
	{
		return __HAL_RCC_GPIOB_IS_CLK_ENABLED();
	}
	else if (gpio_bank == GPIOC)
	{
		return __HAL_RCC_GPIOC_IS_CLK_ENABLED();
	}
	else if (gpio_bank == GPIOD)
	{
		return __HAL_RCC_GPIOD_IS_CLK_ENABLED();
	}
	else if (gpio_bank == GPIOE)
	{
		return __HAL_RCC_GPIOE_IS_CLK_ENABLED();
	}

	/* We should never end up here */
	Error_Handler();
	return false;
}
static void enable_gpio_port_clock(GPIO_TypeDef *gpio_bank, bool enable)
{
	if (gpio_bank == GPIOA)
	{
		if (enable)
		{
			__HAL_RCC_GPIOA_CLK_ENABLE();
		}
		else
		{
			__HAL_RCC_GPIOA_CLK_DISABLE();
		}
	}
	else if (gpio_bank == GPIOB)
	{
		if (enable)
		{
			__HAL_RCC_GPIOB_CLK_ENABLE();
		}
		else
		{
			__HAL_RCC_GPIOB_CLK_DISABLE();
		}
	}
	else if (gpio_bank == GPIOC)
	{
		if (enable)
		{
			__HAL_RCC_GPIOC_CLK_ENABLE();
		}
		else
		{
			__HAL_RCC_GPIOC_CLK_DISABLE();
		}
	}
	else if (gpio_bank == GPIOD)
	{
		if (enable)
		{
			__HAL_RCC_GPIOD_CLK_ENABLE();
		}
		else
		{
			__HAL_RCC_GPIOD_CLK_DISABLE();
		}
	}
	else if (gpio_bank == GPIOE)
	{
		if (enable)
		{
			__HAL_RCC_GPIOE_CLK_ENABLE();
		}
		else
		{
			__HAL_RCC_GPIOE_CLK_DISABLE();
		}
	}
	else if (gpio_bank == GPIOH)
	{
		if (enable)
		{
			__HAL_RCC_GPIOH_CLK_ENABLE();
		}
		else
		{
			__HAL_RCC_GPIOH_CLK_DISABLE();
		}
	}
}
static void save_gpio_bank(GPIO_TypeDef *gpio_bank, gpio_config_t *config)
{
	config->MODER   = READ_REG(gpio_bank->MODER);
	config->OTYPER  = READ_REG(gpio_bank->OTYPER);
	config->OSPEEDR = READ_REG(gpio_bank->OSPEEDR);
	config->PUPDR   = READ_REG(gpio_bank->PUPDR);
	config->AFR[0]  = READ_REG(gpio_bank->AFR[0]);
	config->AFR[1]  = READ_REG(gpio_bank->AFR[1]);
}
static void restore_gpio_bank(GPIO_TypeDef *gpio_bank, gpio_config_t *config)
{
	/* Enable GPIO port clock to be able to change the configuration */
	enable_gpio_port_clock(gpio_bank, true);

	WRITE_REG(gpio_bank->MODER, config->MODER);
	WRITE_REG(gpio_bank->OTYPER, config->OTYPER);
	WRITE_REG(gpio_bank->OSPEEDR, config->OSPEEDR);
	WRITE_REG(gpio_bank->PUPDR, config->PUPDR);
	WRITE_REG(gpio_bank->AFR[0], config->AFR[0]);
	WRITE_REG(gpio_bank->AFR[1], config->AFR[1]);

	/* Restore GPIO port clock to what it was prior to suspending */
	enable_gpio_port_clock(gpio_bank, config->RCC_GPIO_CLK_ENABLE);
}
void wakeup_start(void)
{
	/* HAL_ResumeTick */
//	HAL_RCC_OscConfig(&prepare_saved_rcc_oscinitstruct);
//	HAL_RCC_ClockConfig(&prepare_saved_rcc_clkinitstruct, prepare_saved_flatency);

	/* gpio_resume(); */
	restore_gpio_bank(GPIOA, &saved_gpio_status[0]);
	restore_gpio_bank(GPIOB, &saved_gpio_status[1]);
	restore_gpio_bank(GPIOC, &saved_gpio_status[2]);
	restore_gpio_bank(GPIOD, &saved_gpio_status[3]);
	restore_gpio_bank(GPIOE, &saved_gpio_status[4]);
	/* driver init */
	uartInit(DEF_LPUART1,115200);
//	HAL_SPI_Init(&A121_SPI_HANDLE);
}
void sleep_start(void)
{
	GPIO_InitTypeDef GPIO_InitStructOff={0,};
//	HAL_RCC_GetOscConfig(&prepare_saved_rcc_oscinitstruct);
//	HAL_RCC_GetClockConfig(&prepare_saved_rcc_clkinitstruct, &prepare_saved_flatency);
	// HAL_UART_DeInit(&huart1);
	/* Save Clocks */
	saved_gpio_status[0].RCC_GPIO_CLK_ENABLE = get_gpio_port_clock(GPIOA);
	saved_gpio_status[1].RCC_GPIO_CLK_ENABLE = get_gpio_port_clock(GPIOB);
	saved_gpio_status[2].RCC_GPIO_CLK_ENABLE = get_gpio_port_clock(GPIOC);
	saved_gpio_status[3].RCC_GPIO_CLK_ENABLE = get_gpio_port_clock(GPIOD);
	saved_gpio_status[4].RCC_GPIO_CLK_ENABLE = get_gpio_port_clock(GPIOE);

	/* Enable all GPIO port clocks now when we have saved the status */
	__HAL_RCC_GPIOA_CLK_ENABLE();
	__HAL_RCC_GPIOB_CLK_ENABLE();
	__HAL_RCC_GPIOC_CLK_ENABLE();
	__HAL_RCC_GPIOD_CLK_ENABLE();
	__HAL_RCC_GPIOE_CLK_ENABLE();
	__HAL_RCC_GPIOH_CLK_ENABLE();

//	network_goto_sleep();
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	GPIO_InitStruct.Pin = USART1_RX_PIN | USART1_TX_PIN;
	GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
	GPIO_InitStruct.Pull = GPIO_PULLUP;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(USART1_RX_GPIO_Port, &GPIO_InitStruct);

	HAL_UART_DeInit(&hlpuart1);
//	HAL_SPI_DeInit(&A121_SPI_HANDLE);
	/* Save all GPIO banks */
	save_gpio_bank(GPIOA, &saved_gpio_status[0]);
	save_gpio_bank(GPIOB, &saved_gpio_status[1]);
	save_gpio_bank(GPIOC, &saved_gpio_status[2]);
	save_gpio_bank(GPIOD, &saved_gpio_status[3]);
	save_gpio_bank(GPIOE, &saved_gpio_status[4]);

	/* Set all unused GPIO pins in the lowest power consuming state according to AN4899*/
	#if 0
	GPIO_InitStructOff.Mode = GPIO_MODE_ANALOG;
	GPIO_InitStructOff.Pull = GPIO_NOPULL;
	HAL_GPIO_Init(GPIOA, &GPIO_InitStructOff); 
	HAL_GPIO_Init(GPIOB, &GPIO_InitStructOff);
	HAL_GPIO_Init(GPIOC, &GPIO_InitStructOff);
	HAL_GPIO_Init(GPIOD, &GPIO_InitStructOff); 
	HAL_GPIO_Init(GPIOE, &GPIO_InitStructOff);
	HAL_GPIO_Init(GPIOH, &GPIO_InitStructOff);
	__HAL_RCC_GPIOA_CLK_DISABLE();
	__HAL_RCC_GPIOB_CLK_DISABLE();
	__HAL_RCC_GPIOC_CLK_DISABLE();
	__HAL_RCC_GPIOD_CLK_DISABLE();
	__HAL_RCC_GPIOE_CLK_DISABLE();
	__HAL_RCC_GPIOH_CLK_DISABLE();
	#else
	GPIO_InitStructOff.Mode = GPIO_MODE_ANALOG;
	GPIO_InitStructOff.Pull = GPIO_NOPULL;

	/* GPIO Bank A */
	GPIO_InitStructOff.Pin = GPIO_PIN_All;

	#if (USER_DEBUGGER_SUPPORTED == 1)
	GPIO_InitStructOff.Pin &= (uint16_t) ~(SPI1_SCK_Pin |
											SPI1_MISO_Pin |
											SPI1_MOSI_Pin |
											A121_ENABLE_Pin |
											SPI1_NSS_Pin |
											LED1_Pin|
											SWDIO_Pin|
											SWD_CLK_Pin) ;
	#else
	GPIO_InitStructOff.Pin &= (uint16_t) ~(SPI1_SCK_Pin |
											SPI1_MISO_Pin |
											SPI1_MOSI_Pin |
											A121_ENABLE_Pin |
											SPI1_NSS_Pin |
											LED1_Pin	|
											BAT_ADC_EN_Pin);
	#endif
	HAL_GPIO_Init(GPIOA, &GPIO_InitStructOff);
	GPIO_InitStructOff.Pin = SPI1_SCK_Pin; // 2uA
	GPIO_InitStructOff.Mode = GPIO_MODE_INPUT;
	GPIO_InitStructOff.Pull = GPIO_PULLDOWN;
	GPIO_InitStructOff.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(GPIOA, &GPIO_InitStructOff);	
	// GPIO_InitStructOff.Pin = SPI1_MISO_Pin; // 달라지는거없음
	// GPIO_InitStructOff.Mode = GPIO_MODE_INPUT;
	// GPIO_InitStructOff.Pull = GPIO_PULLDOWN;
	// GPIO_InitStructOff.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(GPIOA, &GPIO_InitStructOff);	
	GPIO_InitStructOff.Pin = SPI1_MOSI_Pin;  // 2uA
	GPIO_InitStructOff.Mode = GPIO_MODE_INPUT;
	GPIO_InitStructOff.Pull = GPIO_PULLDOWN;
	GPIO_InitStructOff.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(GPIOA, &GPIO_InitStructOff);	

	GPIO_InitStructOff.Pin = SPI1_NSS_Pin;
	GPIO_InitStructOff.Mode = GPIO_MODE_INPUT;
	GPIO_InitStructOff.Pull = GPIO_PULLUP;
	GPIO_InitStructOff.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(SPI1_NSS_GPIO_Port, &GPIO_InitStructOff);	

	GPIO_InitStructOff.Pin = A121_ENABLE_Pin;
	GPIO_InitStructOff.Mode = GPIO_MODE_INPUT;
	GPIO_InitStructOff.Pull = GPIO_PULLDOWN;
	GPIO_InitStructOff.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(A121_ENABLE_GPIO_Port, &GPIO_InitStructOff);	
	
	/* GPIO Bank B */
	GPIO_InitStructOff.Pin = GPIO_PIN_All;
	// GPIO_InitStructOff.Pin &= (uint16_t) ~(EVENT_KEY_Pin);
	GPIO_InitStructOff.Pin &= (uint16_t) ~(A121_INTERRUPT_Pin |
											EVENT_KEY_Pin|
											A121_PS_ENABLE_Pin | USART1_TX_PIN | USART1_RX_PIN | MCU_RF_RST_Pin);
	GPIO_InitStructOff.Mode = GPIO_MODE_ANALOG;
	GPIO_InitStructOff.Pull = GPIO_NOPULL;
	HAL_GPIO_Init(GPIOB, &GPIO_InitStructOff);

	GPIO_InitStructOff.Pin = A121_PS_ENABLE_Pin;
	GPIO_InitStructOff.Mode = GPIO_MODE_INPUT;
	GPIO_InitStructOff.Pull = GPIO_PULLDOWN;
	GPIO_InitStructOff.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(A121_PS_ENABLE_GPIO_Port, &GPIO_InitStructOff);
	/* GPIO Bank C */
	GPIO_InitStructOff.Pin = GPIO_PIN_All;
	GPIO_InitStructOff.Mode = GPIO_MODE_ANALOG;
	GPIO_InitStructOff.Pull = GPIO_NOPULL;
	HAL_GPIO_Init(GPIOC, &GPIO_InitStructOff);
	/* GPIO Bank D */
	GPIO_InitStructOff.Pin = GPIO_PIN_All;
	GPIO_InitStructOff.Mode = GPIO_MODE_ANALOG;
	GPIO_InitStructOff.Pull = GPIO_NOPULL;
	HAL_GPIO_Init(GPIOD, &GPIO_InitStructOff);
	/* GPIO Bank E */
	GPIO_InitStructOff.Pin = GPIO_PIN_All;
	GPIO_InitStructOff.Pin &= (uint16_t) ~(BAT_LOAD_EN_Pin);
	GPIO_InitStructOff.Mode = GPIO_MODE_ANALOG;
	GPIO_InitStructOff.Pull = GPIO_NOPULL;
	HAL_GPIO_Init(GPIOE, &GPIO_InitStructOff);

	GPIO_InitStructOff.Pin = BAT_LOAD_EN_Pin;
	GPIO_InitStructOff.Mode = GPIO_MODE_INPUT;
	GPIO_InitStructOff.Pull = GPIO_PULLDOWN;
	GPIO_InitStructOff.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(BAT_LOAD_EN_GPIO_Port, &GPIO_InitStructOff);
	
	/* GPIO Bank H */
	GPIO_InitStructOff.Pin = GPIO_PIN_All;
	GPIO_InitStructOff.Mode = GPIO_MODE_ANALOG;
	GPIO_InitStructOff.Pull = GPIO_NOPULL;	
	HAL_GPIO_Init(GPIOH, &GPIO_InitStructOff);
	/* Disable GPIOs clock */
	__HAL_RCC_GPIOA_CLK_DISABLE();
	__HAL_RCC_GPIOB_CLK_DISABLE();
	__HAL_RCC_GPIOC_CLK_DISABLE();
	__HAL_RCC_GPIOD_CLK_DISABLE();
	__HAL_RCC_GPIOE_CLK_DISABLE();
	__HAL_RCC_GPIOH_CLK_DISABLE();

	

	#endif
}
/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
uint32_t user_sleep_start_time_get(void)
{
	return lp_enter_ms;
}
void user_sleep_start_time_update(void)
{
	lp_enter_ms += HAL_GetTick();
}

uint32_t user_sleep_end_time_get(void)
{
	return lp_enter_exit_ms;
}
void user_sleep_end_time_update(void)
{
	lp_enter_exit_ms += HAL_GetTick();
}
void user_sleep_time_clear(void)
{
	lp_enter_ms = 0;
	lp_enter_exit_ms = 0;
}

uint32_t user_sleep_exit_cnt_get(void)
{
	return lp_enter_exit_cnt;
}
void user_sleep_exit_cnt_update(void)
{
	lp_enter_exit_cnt++;
}
void user_sleep_exit_cnt_clear(void)
{
	lp_enter_exit_cnt = 0 ;
}
void user_update_system_tick(uint32_t update_tick)
{
	// Take care of wrapping which will occur every 24h
	uwTick += (uint32_t)update_tick;
}

void debugger_onoff(bool sw)
{
	if(sw)
	{
		HAL_DBGMCU_EnableDBGSleepMode();
		HAL_DBGMCU_EnableDBGStopMode();

		/***************** ENABLE DEBUGGER *************************************/
		LL_EXTI_EnableIT_32_63(LL_EXTI_LINE_48);
	}
	else
	{
		GPIO_InitTypeDef gpio_config = {0};

		gpio_config.Pull = GPIO_NOPULL;
		gpio_config.Mode = GPIO_MODE_ANALOG;

		gpio_config.Pin =  SWDIO_Pin | SWD_CLK_Pin;
		__HAL_RCC_GPIOA_CLK_ENABLE();
		HAL_GPIO_Init(SWD_CLK_GPIO_Port, &gpio_config);
		__HAL_RCC_GPIOA_CLK_DISABLE();

		HAL_DBGMCU_DisableDBGSleepMode();
		HAL_DBGMCU_DisableDBGStopMode();
		HAL_DBGMCU_DisableDBGStandbyMode();
	}
}

void user_HAL_Delay(uint32_t Delay)
{
  uint32_t tickstart = HAL_GetTick();
  uint32_t wait = Delay;

  /* Add a freq to guarantee minimum wait */
  if (wait < HAL_MAX_DELAY)
  {
    wait += (uint32_t)(uwTickFreq);
  }

  while ((HAL_GetTick() - tickstart) < wait)
  {
  }
}

/*===========================================================================
FUNCTION state_led1

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void state_led1(bool on)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	__HAL_RCC_GPIOA_CLK_ENABLE();
	if(on)
	{
		GPIO_InitStruct.Pin = LED1_Pin;
		GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		HAL_GPIO_Init(LED1_GPIO_Port, &GPIO_InitStruct);
		HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_RESET);
	}
	else
	{
		HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_SET);
		GPIO_InitStruct.Pin = LED1_Pin;
		GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
		GPIO_InitStruct.Pull = GPIO_PULLUP;
		HAL_GPIO_Init(LED1_GPIO_Port, &GPIO_InitStruct);
	}
}
/*===========================================================================
FUNCTION state_led2

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void state_led2(bool on)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	__HAL_RCC_GPIOB_CLK_ENABLE();

	#if FEATURE_LED2_ENABLE
	/* 활성화 */
	if(on)
	{
		GPIO_InitStruct.Pin = LED2_Pin;
		GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		HAL_GPIO_Init(LED2_GPIO_Port, &GPIO_InitStruct);
		HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, GPIO_PIN_RESET);
	}
	else
	{
		HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, GPIO_PIN_SET);
		GPIO_InitStruct.Pin = LED2_Pin;
		GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
		GPIO_InitStruct.Pull = GPIO_PULLUP;
		HAL_GPIO_Init(LED2_GPIO_Port, &GPIO_InitStruct);
	}
	#else
	/* 비활성화 */
	GPIO_InitStruct.Pin = LED2_Pin;
	GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	HAL_GPIO_Init(LED2_GPIO_Port, &GPIO_InitStruct);
	#endif
}
