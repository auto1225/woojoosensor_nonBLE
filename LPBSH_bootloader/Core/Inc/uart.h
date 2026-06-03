#ifndef UART_H
#define UART_H
/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*

   		U R A T    H  E  A  D  E  R    F  I  L  E

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

  Copyright (c) 2022 by CS INCORPORATED.
  All Rights Reserved.
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/
#include <stdint.h>
#include <stdbool.h>
/*===========================================================================

						 M A C R O

===========================================================================*/
#define UART_115200_120BYTE_DELAY_MS (10) // 115200buadrate -> 1바이트 보내는데 걸리는 시간: 69.44us, 120바이트 보내는데 걸리는 시간 : 8.33ms
#define SENSOR_COMMON_BUFFER_SIZE_MAX (128 + 64)
/*uart2*/
/*usart1*/
#define NETWORK_UART_BAUDRATE_NBIOT 9600
#define NETWORK_UART_BAUDRATE_RAK3172 115200
#define US1_RX_BUF_SIZE_MAX 	16
/* usart2 */
#define US2_UART_BAUDRATE 115200
#define US2_RX_BUF_SIZE_MAX 	512
#if defined(FEATURE_OPC_UA)
#define U4_RX_BUF_SIZE_MAX 	(512 + 256)
#else
#define U4_RX_BUF_SIZE_MAX 	16
#endif
/* usart2 */
#define LPU1_BAUDRATE 9600
#define LPU1_RX_BUF_SIZE_MAX 	512
#define MAX14778_CONVERT_CHANNEL_DRIVING_MS 5

/* define function */
/*===========================================================================
 
                         T Y P E   D E F
 
===========================================================================*/
typedef enum {
	DEF_DMA_RX,
	DEF_DMA_TX
} def_dma_irq_type;
typedef enum {
	DEF_UART1,				
	DEF_UART2,		
	DEF_UART3,		
	DEF_UART4,			
	DEF_UART5,	
	DEF_USART1,		
	DEF_USART2,	
	DEF_USART3,	
	DEF_USART4,	
	DEF_USART5,	
	DEF_LPUART1,

	DEF_MAX   	
} def_uart_ch_type;

/*mux 사용시 uart의 채널을 정의 한 곳. 사용안할 때는 NONE으로 설정해두면 됨. */
typedef enum {
	DEF_U_NUM_0,           	
	DEF_U_NUM_1,    
	DEF_U_NUM_2,    
	DEF_U_NUM_3,    

	DEF_U_NUM_MAX   	/* MAX */
} def_uart_num_type;


typedef enum {
	DEF_CP_NONE,           	/* NONE CMD */

	DEF_CP_TTL,           	
	DEF_CP_RS232,    
	DEF_CP_RS422,    
	DEF_CP_RS485,
	DEF_CP_TCP,			//WIZNET-W7500P -> TCP, UDP, IPv4, ICMP, ARP, IGMP and PPPoE have benn used
	DEF_CP_UDP,			//WIZNET-W7500P -> TCP, UDP, IPv4, ICMP, ARP, IGMP and PPPoE have benn use
	
	DEF_CP_MAX   	/* MAX */
} def_cp_type;


/*===========================================================================

						 STATE MACHINE

===========================================================================*/
/*===========================================================================

						 Shared Variable.

===========================================================================*/
extern UART_HandleTypeDef hlpuart1;
extern UART_HandleTypeDef huart1;
/*===========================================================================

						 Shared Func.

===========================================================================*/
extern bool uartdeInit(def_uart_ch_type ch);
extern bool uartInit(def_uart_ch_type ch, uint32_t baud);
extern uint32_t uartGetBaud(def_uart_ch_type ch);
extern bool uartSetBaud(def_uart_ch_type ch, uint32_t baud);
extern bool uart_select_num(def_uart_num_type num);
extern bool uart_tx(def_uart_ch_type ch, def_cp_type cp, uint8_t* msg, uint16_t len);
extern uint16_t get_uart_tx_count(def_uart_ch_type ch);
extern bool io_uart_tx(def_uart_ch_type ch, def_cp_type cp, uint8_t* msg, uint16_t len);
extern bool uart_data_process(def_uart_ch_type ch, uint8_t* inout, uint16_t* len_out);
extern uint16_t get_uart_idle_count(def_uart_ch_type ch);
extern void DMA_irq_ctrl(def_uart_ch_type ch, def_dma_irq_type irq_type, bool on);
extern void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart);
extern void UART_IDLECallback(UART_HandleTypeDef *huart);
#endif /* UART_H */
