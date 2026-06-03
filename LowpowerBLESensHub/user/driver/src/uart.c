

/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*


					U A R T    C O D E

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

  Copyright (c) 2022 by CS INCORPORATED.
  All Rights Reserved.
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/


/* <EJECT> */
/*===========================================================================
						EDIT HISTORY FOR MODULE

$Header:   thtimer.h

when           who     what, where, why
--------       ---     ----------------------------------------------------------

===========================================================================*/


/* <EJECT> */
/*===========================================================================

					 INCLUDE FILES FOR MODULE

===========================================================================*/
/* Every thread including : except main thread */
#include "user_common.h"
/*===========================================================================
 
                         M A C R O 
 
===========================================================================*/
#define RS485_1BYTE_DELAY_MS (0.833) // 9600buadrate -> 1바이트 보내는데 걸리는 시간: 0.833ms -> 833.33us
#define RS485_DELAY_OFFSET_MS (10) 


/*usart1*/
#define US1_DMA_BUF_REMAIN_SIZE()		 huart1.hdmarx->Instance->CNDTR // DMA버퍼가 쓰이고 남은 여유 공간 크기
#define US1_DMA_BUF_TOTAL_SIZE()  		huart1.RxXferSize							// DMA와 연결된 버퍼 크기

/*lpuart1*/
#define LPU1_DMA_BUF_REMAIN_SIZE()		 hlpuart1.hdmarx->Instance->CNDTR // DMA버퍼가 쓰이고 남은 여유 공간 크기
#define LPU1_DMA_BUF_TOTAL_SIZE()  		hlpuart1.RxXferSize							// DMA와 연결된 버퍼 크기

/*===========================================================================
 
                         T Y P E   D E F
 
===========================================================================*/
typedef struct{
	uint16_t remain_size;
	uint16_t total_size;
	uint16_t wrPtr;
	uint16_t rdPtr;
	uint16_t rcvdLen;
}UART_DMA_Rx_info_def;
/*===========================================================================

	                     Variable

===========================================================================*/

bool uart_open_status[DEF_MAX]={0,};
bool rcvFlag = false;



/*USART1*/
uint16_t US1_HT_Count = 0;
uint16_t US1_TC_Count = 0;
uint16_t US1_IDLE_Count = 0;
uint16_t US1_TXC_Count = 0;
UART_HandleTypeDef huart1;
DMA_HandleTypeDef hdma_usart1_rx;
DMA_HandleTypeDef hdma_usart1_tx;
uint8_t us1_dma_rxbuf[US1_RX_BUF_SIZE_MAX];
UART_DMA_Rx_info_def us1_dma_rx_info;
/* LPUART1 */
uint16_t LPU1_HT_Count = 0;
uint16_t LPU1_TC_Count = 0;
uint16_t LPU1_IDLE_Count = 0;
uint16_t LPU1_TXC_Count = 0;
UART_HandleTypeDef hlpuart1;
DMA_HandleTypeDef hdma_lpuart1_rx;
DMA_HandleTypeDef hdma_lpuart1_tx;
uint8_t lpu1_dma_rxbuf[LPU1_RX_BUF_SIZE_MAX];
UART_DMA_Rx_info_def lpu1_dma_rx_info;
/*===========================================================================

	                     Private function

===========================================================================*/


/*===========================================================================

                                Local Func.

===========================================================================*/
/*===========================================================================
FUNCTION get_dma_rx_type

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
DMA_HandleTypeDef* get_dma_rx_type(def_uart_ch_type ch)
{
	DMA_HandleTypeDef *dma_sel = NULL;
	
	switch(ch)
	{
		case DEF_UART1:
			break;
		case DEF_UART2:
			break;
		case DEF_UART3:
			break;
		case DEF_UART4:
			break;
		case DEF_UART5:
			break;
		case DEF_USART1:
			dma_sel = &hdma_usart1_rx;
			break;	
		case DEF_USART2:
			break;
		case DEF_USART3:
			break;
		case DEF_USART4:
			break;
		case DEF_USART5:
			break;

		default:
		break;
	}

	return dma_sel;
}
/*===========================================================================
FUNCTION get_dma_tx_type

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
DMA_HandleTypeDef* get_dma_tx_type(def_uart_ch_type ch)
{
	DMA_HandleTypeDef *dma_sel = NULL;
	
	switch(ch)
	{
		case DEF_UART1:
			break;
		case DEF_UART2:
			break;
		case DEF_UART3:
			break;
			
		case DEF_UART4:
			break;
		
		case DEF_UART5:
			break;
			
		case DEF_USART1:
			dma_sel = &hdma_usart1_tx;
			break;	
		
		case DEF_USART2:
			break;
			
		case DEF_USART3:
			break;
		
		case DEF_USART4:
			break;
		case DEF_USART5:
			break;

		default:
		break;
	}

	return dma_sel;
}
///*===========================================================================
//FUNCTION HAL_UART_RxCpltCallback
//
//DESCRIPTION
//"HAL_UART_Receive_DMA"에서 지정한 크기 이상이 들어오면 인터럽트 발생.
//
//DEPENDENCIES
//
//SIDE EFFECTS
//
//===========================================================================*/
//void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
//{
//
//	if (huart->Instance == USART1)
//	{
//		US1_TC_Count++;
//		//messageput_sensor_common(SENSOR_RECV_F);
//	}
//	else
//	if (huart->Instance == LPUART1)
//	{
//		LPU1_TC_Count++;
//	}
//}
//
//
//
///*===========================================================================
//FUNCTION HAL_UART_RxHalfCpltCallback
//
//DESCRIPTION
//"HAL_UART_Receive_DMA"에서 지정한 크기의 절반 이상이 들어오면 인터럽트 발생.
//DEPENDENCIES
//
//SIDE EFFECTS
//
//===========================================================================*/
//
//void HAL_UART_RxHalfCpltCallback(UART_HandleTypeDef *huart)
//{
//	if (huart->Instance == USART1)
//	{
//		US1_HT_Count++;
//	}
//	else
//	if (huart->Instance == LPUART1)
//	{
//		LPU1_HT_Count++;
//	}
//}
//
///*===========================================================================
//FUNCTION UART_IDLECallback
//
//DESCRIPTION
// 9600baudrate로 1바이트 데이터를 보내는데 걸리는 시간은 833us이며
// 10바이트 데이터가 들어오는데 8330us가 걸린다.
// IDEL interrupt는 마지막 바이트 수신하고나서 833us 이후 1바이트도 수신하지 못했을 경우 발생하므로
// 인터럽트가 발생할때마다 타이머를 시작하여 일정시간 기다린 후 timeout이 발생할 경우에 DMA buf에 접근하여
// 가지고 오면 됨.
//DEPENDENCIES
//
//SIDE EFFECTS
//
//===========================================================================*/
void UART_IDLECallback(UART_HandleTypeDef *huart)
{
	if (huart->Instance == USART1) // network
	{
		messageput_network_common(NETWORK_IDLE_RECV_F, true);
		US1_IDLE_Count++;
	}
	else
	if (huart->Instance == LPUART1) // debug
	{
		messageput_io_common(IO_RECV_F, true);
		LPU1_IDLE_Count++;
	}
}
///*===========================================================================
//FUNCTION HAL_UART_RxCpltCallback
//
//DESCRIPTION
//UART에서 전송이 완료되면 인터벌트가 발생하는 곳
//DEPENDENCIES
//
//SIDE EFFECTS
//
//===========================================================================*/
//void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
//{
//	if (huart->Instance == USART1)
//	{
//		US1_TXC_Count++;
//	}
//	else
//	if (huart->Instance == LPUART1)
//	{
//		LPU1_TXC_Count++;
//	}
//}

/*===========================================================================

                                share Func.

===========================================================================*/
/*===========================================================================
FUNCTION get_uart_idle_count

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void DMA_irq_ctrl(def_uart_ch_type ch, def_dma_irq_type irq_type, bool on)
{
	DMA_HandleTypeDef *type;
	if(irq_type == DEF_DMA_RX)
	{
		type = get_dma_rx_type(ch);
	}
	else
	{
		type = get_dma_tx_type(ch);
	}

	if(on)
	{
		__HAL_DMA_ENABLE(type);
	}
	else
	{
		__HAL_DMA_DISABLE(type);
	}
}
/*===========================================================================
FUNCTION get_uart_idle_count

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
uint16_t get_uart_idle_count(def_uart_ch_type ch)
{
	uint16_t ret = 0;
	switch(ch)
	{
	case DEF_UART1:
		ret = 0;
		break;
	case DEF_UART2:
		ret = 0;
		break;
	case DEF_UART3:
		ret = 0;
		break;
	case DEF_UART4:
		break;
	case DEF_UART5:
		ret = 0;
		break;
	case DEF_USART1:
		ret = US1_IDLE_Count;
		break;
	case DEF_USART2:
		ret = 0;
		break;
	case DEF_USART3:
		break;
	case DEF_USART4:
		ret = 0;
		break;
	case DEF_USART5:
		ret = 0;
		break;
	case DEF_LPUART1:
		ret = LPU1_IDLE_Count;
		break;
		default:
			break;
	}
	return ret;
}
/*===========================================================================
FUNCTION get_uart_tx_count

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
uint16_t get_uart_tx_count(def_uart_ch_type ch)
{
	uint16_t ret = 0;
	switch(ch)
  {
    case DEF_UART1:
      ret = 0;
      break;
    case DEF_UART2:
      ret = 0;
      break;
    case DEF_UART3:
      ret = 0;
      break;
    case DEF_UART4:
      break;
    case DEF_UART5:
      ret = 0;
      break;
    case DEF_USART1:
      ret = US1_TXC_Count;
      break;
    case DEF_USART2:
      ret = 0;
      break;
    case DEF_USART3:
      break;
    case DEF_USART4:
      ret = 0;
      break;
    case DEF_USART5:
      ret = 0;
      break;
	case DEF_LPUART1:
		ret = LPU1_TXC_Count;
		break;
		default:
			break;
  }
	return ret;
}
/*===========================================================================
FUNCTION uartInit

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/

bool uartInit(def_uart_ch_type ch, uint32_t baud)
{
  bool ret = false;

  switch(ch)
  {
    case DEF_UART1:
      uart_open_status[ch] = true;
      ret = true;
      break;
    case DEF_UART2:
      uart_open_status[ch] = true;
      ret = true;
      break;
    case DEF_UART3:
      uart_open_status[ch] = true;
      ret = true;
      break;
	  
    case DEF_UART4:
		{
			uart_open_status[ch] = true;
			ret = true;
		}
		break;

    case DEF_USART1:
		{
			huart1.Instance         = USART1;
			huart1.Init.BaudRate    = baud;
			huart1.Init.WordLength  = UART_WORDLENGTH_8B;
			huart1.Init.StopBits    = UART_STOPBITS_1;
			huart1.Init.Parity      = UART_PARITY_NONE;
			huart1.Init.Mode        = UART_MODE_TX_RX;
			huart1.Init.HwFlowCtl   = UART_HWCONTROL_NONE;
			huart1.Init.OverSampling= UART_OVERSAMPLING_16;

			HAL_UART_DeInit(&huart1);
			if (HAL_UART_Init(&huart1) != HAL_OK)
			{
				ret = false;
			}
			else
			{
				__HAL_UART_ENABLE_IT(&huart1,UART_IT_IDLE);
				if(HAL_UARTEx_ReceiveToIdle_DMA(&huart1,us1_dma_rxbuf, US1_RX_BUF_SIZE_MAX) != HAL_OK)
				{
					ret = false;
				}
				else
				{
						ret = true;
						uart_open_status[ch] = true;
				}
			}
			/* buffer initialize */
			memset(us1_dma_rxbuf,0,US1_RX_BUF_SIZE_MAX);
			memset(&us1_dma_rx_info,0,sizeof(UART_DMA_Rx_info_def));
		}
		break;
		case DEF_USART2:
		{
			uart_open_status[ch] = true;
		}
		break;
		case DEF_USART3:
			uart_open_status[ch] = true;
      		ret = true;
			break;
		case DEF_USART4:
			uart_open_status[ch] = true;
      		ret = true;
			break;
		case DEF_USART5:
			uart_open_status[ch] = true;
      		ret = true;
			break;
		case DEF_LPUART1:
		{
			hlpuart1.Instance         = LPUART1;
			hlpuart1.Init.BaudRate    = baud;
			hlpuart1.Init.WordLength  = UART_WORDLENGTH_8B;
			hlpuart1.Init.StopBits    = UART_STOPBITS_1;
			hlpuart1.Init.Parity      = UART_PARITY_NONE;
			hlpuart1.Init.Mode        = UART_MODE_TX_RX;
			hlpuart1.Init.HwFlowCtl   = UART_HWCONTROL_NONE;
			hlpuart1.Init.OverSampling= UART_OVERSAMPLING_16;

			HAL_UART_DeInit(&hlpuart1);
			if (HAL_UART_Init(&hlpuart1) != HAL_OK)
			{
				ret = false;
			}
			else
			{
				__HAL_UART_ENABLE_IT(&hlpuart1,UART_IT_IDLE);
				if(HAL_UARTEx_ReceiveToIdle_DMA(&hlpuart1, lpu1_dma_rxbuf, LPU1_RX_BUF_SIZE_MAX) != HAL_OK)
				{
					ret = false;
				}
				else
				{
						ret = true;
						uart_open_status[ch] = true;
				}
			}
			/* buffer initialize */
			memset(lpu1_dma_rxbuf,0,LPU1_RX_BUF_SIZE_MAX);		
			memset(&lpu1_dma_rx_info,0,sizeof(UART_DMA_Rx_info_def));	
		}
		break;
			
		default:
			break;
  }

  return ret;
}
/*===========================================================================
FUNCTION uartdeInit

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/

bool uartdeInit(def_uart_ch_type ch)
{
  bool ret = false;

  switch(ch)
  {
    case DEF_UART1:
      uart_open_status[ch] = true;
      ret = true;
      break;
    case DEF_UART2:
      uart_open_status[ch] = true;
      ret = true;
      break;
    case DEF_UART3:
      uart_open_status[ch] = true;
      ret = true;
      break;
	  
    case DEF_UART4:
		uart_open_status[ch] = true;
		ret = true;	
		break;

    case DEF_USART1:
		{

			huart1.Instance         = USART1;
			// huart1.Init.WordLength  = UART_WORDLENGTH_8B;
			// huart1.Init.StopBits    = UART_STOPBITS_1;
			// huart1.Init.Parity      = UART_PARITY_NONE;
			// huart1.Init.Mode        = UART_MODE_TX_RX;
			// huart1.Init.HwFlowCtl   = UART_HWCONTROL_NONE;
			// huart1.Init.OverSampling= UART_OVERSAMPLING_16;
			// __HAL_UART_DISABLE_IT(&huart1,UART_IT_IDLE);
			// HAL_NVIC_DisableIRQ(USART1_IRQn);
			/* DMA1_Channel3_IRQn interrupt configuration */
			// HAL_NVIC_SetPriority(DMA1_Channel3_IRQn, 5, 0);
			// HAL_NVIC_DisableIRQ(DMA1_Channel3_IRQn);
			/* DMA1_Channel4_IRQn interrupt configuration */
			// HAL_NVIC_SetPriority(DMA1_Channel4_IRQn, 5, 0);
			// HAL_NVIC_DisableIRQ(DMA1_Channel4_IRQn);
			HAL_UART_DeInit(&huart1);

		}
		break;
		case DEF_USART2:
		{
			uart_open_status[ch] = true;
		}
		break;
		case DEF_USART3:
		{
			uart_open_status[ch] = true;
      		ret = true;			
		}
			break;
		case DEF_USART4:
			uart_open_status[ch] = true;
      		ret = true;
			break;
		case DEF_USART5:
			uart_open_status[ch] = true;
      		ret = true;
			break;

			
		default:
			break;
  }

  return ret;
}
/*===========================================================================
FUNCTION uartGetBaud

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
uint32_t uartGetBaud(def_uart_ch_type ch)
{
  uint32_t ret = 0;

  switch(ch)
  {
    case DEF_UART1:
      ret = 9600;
      break;
    case DEF_UART2:
      ret = 9600;
      break;
    case DEF_UART3:
      ret = 9600;
      break;
    case DEF_UART4:
      break;
    case DEF_UART5:
      ret = 9600;
      break;
    case DEF_USART1:
      ret = huart1.Init.BaudRate;
      break;
    case DEF_USART2:
      ret = 9600;
      break;
    case DEF_USART3:
      ret = 9600;
      break;
    case DEF_USART4:
      ret = 9600;
      break;
    case DEF_USART5:
      ret = 9600;
      break;
    case DEF_LPUART1:
      ret = hlpuart1.Init.BaudRate;
      break;
		default:
			break;
  }

  return ret;
}
/*===========================================================================
FUNCTION uartSetBaud

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/

bool uartSetBaud(def_uart_ch_type ch, uint32_t baud)
{
	bool ret = false;

	ret = uartInit(ch,baud);
	return ret;

}
bool copy_dma_Ringbuffer(UART_DMA_Rx_info_def* info, uint8_t* dma_rxbuf, uint8_t* inout)
{
	UART_DMA_Rx_info_def* us = info;
	bool status = false;
	
	memset(inout, 0,  us->total_size);
	/*wrPtr은 DMA가 쓰인 위치의 인덱스를 가리킴 */
	us->wrPtr = us->total_size - us->remain_size;
	/*rdPtr은 읽었던 위치이고 현재 위치와 다르므로 DMA로 데이터가 들어왔음을 확인 */
	if(us->wrPtr != us->rdPtr)
	{
		/*현재위치와 이전에 읽었던 위치보다 크면 */
		if (us->wrPtr > us->rdPtr)
		{
			/* 쓰인위치 - 전에 읽었던 위치 = DMA버퍼에 데이터 들어온 크기 */
			us->rcvdLen = us->wrPtr - us->rdPtr;  
			/*DMA버퍼에서 전에 읽었던 위치부터 쓰인 크기만큼 카피버퍼에 복사 */
			memcpy(inout, dma_rxbuf + us->rdPtr, us->rcvdLen);
		}
		else
		{
			/*이전에 읽었떤 위치로부터 DMA버퍼는 데이터를 채워넣기에 원형버퍼가 오버플로우 일때 처리하는 곳임 */
			us->rcvdLen = us->total_size - us->rdPtr;
			/* DMA버퍼에서 첫번째 인덱스부터 가장 마지막 인덱스까지 카피버퍼에 복사 함.*/
			memcpy(inout, dma_rxbuf + us->rdPtr, us->rcvdLen);
			if(us->wrPtr > 0)
			{
				/* 오버플로우 된 데이터들이 DMA버퍼 첫번째 인덱스부터 DMA가 쓰인 마지막 인덱스까지 카피버퍼에 남은 데이터 들 복사 ※ LEN = 0 ~ wrPtr  */
				memcpy(inout + us->rcvdLen, dma_rxbuf, us->wrPtr);
				us->rcvdLen = us->rcvdLen + us->wrPtr;
			}
		}
		us->rdPtr = us->wrPtr;
	
		status = true;
	}
	else
	{
		status = false;
	}

	return status;
}
/*===========================================================================
FUNCTION uart_data_process

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool uart_data_process(def_uart_ch_type ch, uint8_t* inout, uint16_t* len_out)
{
	bool status = false;
	switch(ch)
	{
		case DEF_UART1:
			break;
		case DEF_UART2:
			break;
		case DEF_UART4:
			break;

		case DEF_USART1:
			us1_dma_rx_info.total_size = US1_DMA_BUF_TOTAL_SIZE();
			us1_dma_rx_info.remain_size = US1_DMA_BUF_REMAIN_SIZE();
			status = copy_dma_Ringbuffer(&us1_dma_rx_info,us1_dma_rxbuf,inout);
			*len_out = us1_dma_rx_info.rcvdLen;
			break;
		case DEF_USART2:
			break;			
		case DEF_USART3:
			break;
		case DEF_LPUART1:
		{
			lpu1_dma_rx_info.total_size = LPU1_DMA_BUF_TOTAL_SIZE();
			lpu1_dma_rx_info.remain_size = LPU1_DMA_BUF_REMAIN_SIZE();
			status = copy_dma_Ringbuffer(&lpu1_dma_rx_info,lpu1_dma_rxbuf,inout);
			*len_out = lpu1_dma_rx_info.rcvdLen;
		}
			break;
		default:
			/* unknown */
			break;
	}


	return status;
}


/*===========================================================================
FUNCTION uart_select_num

DESCRIPTION

DEPENDENCIES
PA6	PA5	485channel (1 ~ 4)
0	0	channel 1
0	1	channel 2
1	0	channel 3
1	1	channel 4

SIDE EFFECTS
#define KEV_MUX_SELECT_A_POPT 	MCU_ADC2_GPIO_Port
#define KEV_MUX_SELECT_A_PIN	MCU_ADC2_Pin
#define KEV_MUX_SELECT_B_POPT 	MCU_ADC1_GPIO_Port
#define KEV_MUX_SELECT_B_PIN	MCU_ADC1_Pin

===========================================================================*/
bool uart_select_num(def_uart_num_type num)
{
	bool status = false;
//	GPIO_PinState outputA = GPIO_PIN_RESET;
//	GPIO_PinState outputB = GPIO_PIN_RESET;
//
//	/* swiching uart */
//	/*i2c 또는 gpio로 제어하여 uart를 바꿔주는 기능을 수행 하는 곳. */
//	if(num == DEF_U_NUM_0)
//	{
//		outputA = GPIO_PIN_RESET;
//		outputB = GPIO_PIN_RESET;;
//		status = true;
//	}
//	else if(num == DEF_U_NUM_1)
//	{
//		outputA = GPIO_PIN_RESET;
//		outputB = GPIO_PIN_SET;
//		status = true;
//	}
//	else if(num == DEF_U_NUM_2)
//	{
//		outputA = GPIO_PIN_SET;
//		outputB = GPIO_PIN_RESET;
//		status = true;
//	}
//	else if(num == DEF_U_NUM_3)
//	{
//		outputA = GPIO_PIN_SET;
//		outputB = GPIO_PIN_SET;
//		status = true;
//	}
//	else
//	{
//		/*  mux 범위가 넘어 감  */
//		status = false;
//	}
	// HAL_GPIO_WritePin(KEV_MUX_SELECT_A_POPT, KEV_MUX_SELECT_A_PIN, outputA);
	// HAL_GPIO_WritePin(KEV_MUX_SELECT_B_POPT, KEV_MUX_SELECT_B_PIN, outputB);
	// HAL_Delay(MAX14778_CONVERT_CHANNEL_DRIVING_MS);
	
	return status;
}

UART_HandleTypeDef* get_uart_type(def_uart_ch_type ch)
{
	UART_HandleTypeDef *uart_sel = NULL;
	
	switch(ch)
	{
		case DEF_UART1:
			break;
		case DEF_UART2:
			break;
		case DEF_UART3:
			break;
			
		case DEF_UART4:
			break;
		
		case DEF_UART5:
			break;
			
		case DEF_USART1:
			uart_sel = &huart1;
			break;	
		
		case DEF_USART2:
			break;
			
		case DEF_USART3:
			break;
		
		case DEF_USART4:
			break;
		case DEF_USART5:
			break;
		case DEF_LPUART1:
		{
			uart_sel = &hlpuart1;
		}
			break;
		default:
		break;
	}

	return uart_sel;
}

/*===========================================================================
FUNCTION 	uart_tx

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/

bool uart_tx(def_uart_ch_type ch, def_cp_type cp, uint8_t* msg, uint16_t len)
{
	bool busy = true;
	HAL_StatusTypeDef Status = HAL_OK;
	uint32_t pre_time;
	UART_HandleTypeDef *uart_sel;
	pre_time = HAL_GetTick();

	uart_sel = get_uart_type(ch);	
	/* DMA 상태 체크  */
	while(HAL_GetTick() - pre_time < 2000) 
	{
			/*max 100ms wait timeout*/
		if(uart_sel->gState == HAL_UART_STATE_READY)
		{
			busy = false;
			break;
		}
	}
	/* busy error가 발생했을 경우에는 다시 초기화 해야 함. */
	uint32_t baud = uartGetBaud(ch);
	if(busy)
	{
		uartInit(ch, baud);
	}
	/* communication protocol seclection  & data send */
	//DMA_irq_ctrl(ch,DEF_DMA_RX, false);
	switch(cp)
	{
		case DEF_CP_TTL:
			// Status = HAL_UART_Transmit_DMA(uart_sel, msg, len);
			Status = HAL_UART_Transmit(uart_sel, msg, len, 2000);
			// if(Status != HAL_OK)
			// {
			// 	DBG_PRINT(TT_C_RED,"UART TX ERROR:%d",Status);
			// }
			break;
		
		case DEF_CP_RS232:
			Status = HAL_UART_Transmit_DMA(uart_sel, msg, len);	
			break;
		
		case DEF_CP_RS422:
			Status = HAL_UART_Transmit_DMA(uart_sel, msg, len);			
			break;
		
		case DEF_CP_RS485:
			Status = HAL_UART_Transmit_DMA(uart_sel, msg, len);
			// HAL_Delay(RS485_DELAY_OFFSET_MS);//osDelay( (RS485_1BYTE_DELAY_MS * len) + RS485_DELAY_OFFSET_MS);		
			// KVE_485SB_RD_SET;
			// RS485_RTS_CLR;		
			break;
			
		case DEF_CP_TCP:
			/*부강 E&S와 같은 tcp/ip 스텍을 이용한 통신 방식*/

			/* 연결 상태 확인 및 init 시작 */


			/* 데이터 전송 */


			/* 소켓통신 종료 */		
			break;

		case DEF_CP_UDP:
			break;

		default:
		break;	
	}
	//DMA_irq_ctrl(ch, DEF_DMA_RX, true);
	if(Status == HAL_OK)
	{
		return true;
	}
	else
	{
		return false;
	}

}
