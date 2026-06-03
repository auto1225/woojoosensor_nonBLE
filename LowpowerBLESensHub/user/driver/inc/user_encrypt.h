#ifndef DRIVER_INC_USER_ENCRYPT_H_
#define DRIVER_INC_USER_ENCRYPT_H_
/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*

							user_encrypt.h

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

    Created on: 2024. 7. 30.
    Author: songkw
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/

/*===========================================================================

								M A C R O

===========================================================================*/

/*===========================================================================

								T Y P E   D E F

===========================================================================*/
typedef struct 
{
	uint8_t* ptr;
	uint16_t len;
}aes128_data_type;

typedef enum 
{
	PIN_CP_NONE,
	PIN_CP_VERIFY,
	PIN_CP_CHANGE,
	PIN_CP_ENABLE,
	PIN_CP_DISABLE,
	PIN_CP_UNBLOCK,
	PIN_CP_RESET,
	PIN_CP_ATTACH,
	PIN_CP_MAX,
}pin_check_process_def;
typedef enum 
{
	PIN_CP_RES_NONE,
	/* 입력 이벤트 */
	PIN_CP_RES_INPUT, // 아무런 이벤트도 없음.
	/* PIN활성화 이벤트 */
	PIN_CP_RES_PIN_SET_START,
	PIN_CP_RES_PIN_SET_NEW,
	PIN_CP_RES_PIN_SET_CONFIRM,
	PIN_CP_RES_PIN_SET_RESET,
	PIN_CP_RES_PIN_EXIT,
	/* PIN 비활성화 이벤트 */
	PIN_CP_RES_PIN_DISABLED,
	PIN_CP_RES_PIN_DISABLED_SUCCESS,
	/* PUK 비활성화 이벤트 */
	PIN_CP_RES_PUK_DISABLED,
	PIN_CP_RES_PUK_DISABLED_SUCCESS,	
	/* 상태 확인용 이벤트 */
	PIN_CP_RES_PIN_REQUIRED, // "+NUSIM: PIN REQUIRED" // PIN이 활성화되어있음
	PIN_CP_RES_PIN_BLOCKED, // "+NUSIM: PUK REQUIRED" // PIN이 블록되어 PUK를 요구
	PIN_CP_RES_PUK_BLOCKED, // "+NUSIM: PUK BLOCKED" // PUK가 블록되어 아예 사용못함
	/* 커맨드 전달 한 것에 따른 결과 값 */
	PIN_CP_RES_OK,//"OK", Successful configuration.
	PIN_CP_RES_PIN_ALREADY_ENABLED, //"PIN already enabled", PIN already enabled.
	PIN_CP_RES_ERR_PIN_DISABLED, //"ERROR PIN disabled", PIN is disabled.
	PIN_CP_RES_ERR_PIN_RETRY, // "ERROR wrong PIN <PIN_retries_remaining>", remaining PIN retries.
	PIN_CP_RES_ERR_PIN_BLOCK, // "ERROR PIN blocked", PIN is locked.
	PIN_CP_RES_ERR_PUK_RETRY, // "ERROR wrong PUK <puk_retries_remaining>", remaining PUK retries.
	PIN_CP_RES_ERR_PUK_BLOCK, // "ERROR PUK blocked", PUK blocked.
	PIN_CP_RES_ERR_WRONG, // "ERROR wrong format", Format is wrong.
	PIN_CP_RES_ERR, // "ERROR", Failed configuration.

	PIN_CP_RES_MAX,
}pin_check_process_res_def;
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

/*===========================================================================

								Shared Func.

===========================================================================*/
extern bool pinMain(char* password, pin_check_process_res_def res, uint8_t count);
extern void EncryptData(uint8_t *input, uint16_t length, uint8_t *output, uint16_t *output_length);
extern void DecryptData(uint8_t *input, uint16_t length, uint8_t *output, uint16_t *output_length);
extern void AES128_sample3(void);
#endif /* DRIVER_INC_USER_ENCRYPT_H_ */
