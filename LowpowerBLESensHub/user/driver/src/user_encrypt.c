/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*

							user_encrypt.c

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

    Created on: 2024. 7. 30.
    Author: songkw
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/
#include "user_common.h"
/*===========================================================================

								M A C R O

===========================================================================*/
#define PIN_BACKUP_BUFFER_SIZE_MAX 16
#define MAX_DATA_SIZE 64
/*===========================================================================

								T Y P E   D E F

===========================================================================*/
typedef enum
{
  PIN_MS_NONE,
  PIN_MS_PIN_SET_START,
  PIN_MS_PIN_SET_NEWPIN,
  PIN_MS_PIN_SET_CONFIRM,
  PIN_MS_PIN_SET_RESET,
	PIN_MS_PIN_VERIFY, // PIN 활성화 상태이고, PIN 입력 화면 출력 
	PIN_MS_CHANGE,
	PIN_MS_ENABLE,
	PIN_MS_DISABLE, // 바활성화 하는 곳
	PIN_MS_UNBLOCK,
  /* event */
  PIN_MS_PUK_BLOCK,

	PIN_MS_MAX,
}pinMain_menu_state_type;
/*===========================================================================

								Local Variable

===========================================================================*/
__ALIGN_BEGIN static uint32_t pKeyAES1[4] __ALIGN_END = {0x2b7e1516, 0x28aed2a6, 0xabf7cf24, 0x517de73b};
__ALIGN_BEGIN static uint32_t pInitVectorAES1[4] __ALIGN_END = {0x00010203, 0x04050607, 0x08090a0b, 0x0c0d0e0f};

static pin_check_process_res_def wait_state;
static pinMain_menu_state_type menu_state;
static char backup_buf1[PIN_BACKUP_BUFFER_SIZE_MAX];
static char backup_buf2[PIN_BACKUP_BUFFER_SIZE_MAX];
static char NewPin[PIN_BACKUP_BUFFER_SIZE_MAX];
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
FUNCTION MX_AES128_Init

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool MX_AES128_Init(void)
{
 
 #if 1
 /* CBC모드 설정 */
   hcryp1.Instance = AES1;
   hcryp1.Init.DataType = CRYP_DATATYPE_32B; // 데이터 타입 설정
   hcryp1.Init.KeySize = CRYP_KEYSIZE_128B;  // 128비트 키 사용
   hcryp1.Init.pKey = pKeyAES1;              // AES 키 설정
   hcryp1.Init.Algorithm = CRYP_AES_CBC;     // CBC 모드 설정
   hcryp1.Init.pInitVect = pInitVectorAES1;  // 초기화 벡터(IV) 설정
   hcryp1.Init.DataWidthUnit = CRYP_DATAWIDTHUNIT_WORD;
   hcryp1.Init.KeyIVConfigSkip = CRYP_KEYIVCONFIG_ONCE;
   if (HAL_CRYP_Init(&hcryp1) != HAL_OK) 
   {
       // Error_Handler(); // 초기화 오류 처리
       return false;
   }  
 #else
 /* ECB모드 설정 */
 hcryp1.Instance = AES1;
 hcryp1.Init.DataType = CRYP_DATATYPE_32B;
 hcryp1.Init.KeySize = CRYP_KEYSIZE_128B;
 hcryp1.Init.pKey = (uint32_t *)pKeyAES1;
 hcryp1.Init.Algorithm = CRYP_AES_ECB;
 hcryp1.Init.DataWidthUnit = CRYP_DATAWIDTHUNIT_WORD;
 hcryp1.Init.KeyIVConfigSkip = CRYP_KEYIVCONFIG_ALWAYS;
 if (HAL_CRYP_Init(&hcryp1) != HAL_OK)
 {
   Error_Handler();
 }
 #endif

 return true;
}
/*===========================================================================
FUNCTION pinMain_menu

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
pin_check_process_res_def pinMain_menu(pinMain_menu_state_type state, char* data)
{
  pin_check_process_def req = PIN_CP_NONE;
  pin_check_process_res_def ret_state = PIN_MS_NONE;
  uint32_t len = 0;
  char* data1_ptr = NULL;
  char* data2_ptr = NULL;
  uint8_t modem_argc = 0;
	char **argv;
  if(strnlen_s(data))
  {
    PIN_PRINT("\r\n");
    modem_resp_parsing(",\r\n", data, &modem_argc, &argv, NULL, 0);
  }  
  switch(state)
  {
    case PIN_MS_PIN_SET_START:
    {
      if(modem_argc)
      {
        memset(backup_buf1,0, PIN_BACKUP_BUFFER_SIZE_MAX);
        memset(backup_buf2,0, PIN_BACKUP_BUFFER_SIZE_MAX);
        memset(NewPin,0, PIN_BACKUP_BUFFER_SIZE_MAX);
        /* PIN저장해둠 */
        safe_strncpy(backup_buf1,argv[0]);        
        data1_ptr = argv[0];
        req = PIN_CP_ENABLE;
      }
      else
      {
        PIN_PRINT("Old PIN:");
      }        
    }
    break; 
    case PIN_MS_PIN_SET_NEWPIN:
    {
      if(modem_argc)
      {
        /* PIN저장해둠 */
        
        len = strnlen_s(argv[0]);
        if((len >= 4) && (len <= 8)) // 4 ~ 8자리만 들어오도록 함.
        {
          safe_strncpy(backup_buf2,argv[0]);
          ret_state = PIN_CP_RES_OK ;// 강제적으로 스테이트 변경 시킴
        }
        else
        {
          ret_state = PIN_CP_RES_ERR;
        }
      }
      else
      {
        PIN_PRINT("New PIN:");
      }        
    }
    break;     
    case PIN_MS_PIN_SET_CONFIRM:
    {
      if(modem_argc)
      {
        uint32_t data1_len, data2_len;
        data1_len = strnlen_s(argv[0]);
        data2_len = strnlen_s(backup_buf2);
        if((data1_len == data2_len) && (strncmp(argv[0], backup_buf2, data1_len) == 0))
        {
          data1_ptr = backup_buf1;//old
          data2_ptr = backup_buf2;//new
          strncpy(NewPin, backup_buf2, PIN_BACKUP_BUFFER_SIZE_MAX);
          req = PIN_CP_CHANGE;
        }
        else
        {
          ret_state = PIN_CP_RES_PIN_SET_START;
          PIN_PRINT("The PIN do not match\r\n");
        }
      }
      else
      {
        PIN_PRINT("Confirm PIN:");
      }        
    }
    break;    
    case PIN_MS_PIN_SET_RESET:
    {
      req = PIN_CP_RESET;
      modem_argc = 1; // 강제적으로 보낼 수 있도록 함.. // 걍 메모리 아낄라고 해둠..
    }
    break;
    case PIN_MS_PIN_VERIFY:
    {
      if(modem_argc)
      {
        data1_ptr = argv[0];
        req = PIN_CP_VERIFY;
      }
      else
      {
        PIN_PRINT("PIN:");
      }      
    }
    break;
    case PIN_MS_CHANGE:
    {
      if(modem_argc)
      {
        data1_ptr = argv[0];
        data2_ptr = argv[1];
        req = PIN_CP_CHANGE;
      }
      else
      {
        // PIN_PRINT("\r\nPIN for %s:",LGUPLUS_LWM2M_DEVICE_NAME);
      }       
    }
    break;
    case PIN_MS_ENABLE:
    {
      if(modem_argc)
      {
        data1_ptr = argv[0];
        req = PIN_CP_ENABLE;
      }
      else
      {
        // PIN_PRINT("\r\nPIN for %s:",LGUPLUS_LWM2M_DEVICE_NAME);
      }       
    }   
    break;
    case PIN_MS_DISABLE:
    {
      if(modem_argc)
      {
        data1_ptr = argv[0];
        req = PIN_CP_DISABLE;
      }
      else
      {
        PIN_PRINT("PIN:");
      }       
    }    
    break;
    case PIN_MS_UNBLOCK:
    {
      if(modem_argc)
      {
        len = strnlen_s(argv[1]);
        if((len >= 4) && (len <= 8)) // 4 ~ 8자리만 들어오도록 함.
        {
          strncpy(NewPin, argv[1], PIN_BACKUP_BUFFER_SIZE_MAX);
          data1_ptr = argv[0];
          data2_ptr = argv[1];
          req = PIN_CP_UNBLOCK;
        }
        else
        {
          ret_state = PIN_CP_RES_ERR;
        }
      }
      else
      {
        PIN_PRINT("PUK[<PUK>,<New PIN>]:");
      }       
    }    
    break;         
    case PIN_MS_PUK_BLOCK:
    {
      ret_state = PIN_CP_RES_PUK_BLOCKED ;
    }
    break;           
    default:
    break;
  }

  if(modem_argc)
  {
    if(req != PIN_CP_NONE)
    {
      NetworkTask_pin_check_messageput(req, data1_ptr, data2_ptr);
    }
  }
  return ret_state;
}
pin_check_process_res_def pinMain_next_state(pin_check_process_res_def state)
{
  pin_check_process_res_def new_state = PIN_CP_RES_NONE;
  switch(state)
  {
    /* PIN 설정 */
    case PIN_CP_RES_PIN_SET_START:
    {
      new_state = PIN_CP_RES_PIN_SET_NEW;
    }
    break;
    case PIN_CP_RES_PIN_SET_NEW:
    {
      new_state = PIN_CP_RES_PIN_SET_CONFIRM;
    }
    break;
    case PIN_CP_RES_PIN_SET_CONFIRM:
    {
      NetworkTask_pin_write(NewPin);
      new_state = PIN_CP_RES_PIN_SET_RESET;
    }
    break;
    case PIN_CP_RES_PIN_SET_RESET:
    {
      new_state = PIN_CP_RES_NONE;
    }
    break;        
    /* PIN 비활성화 */
    case PIN_CP_RES_PIN_DISABLED:
    {
      new_state = PIN_CP_RES_PIN_DISABLED_SUCCESS;
    }
    break;
    case PIN_CP_RES_PIN_DISABLED_SUCCESS:
    {
      new_state = PIN_CP_RES_NONE;
    }
    break;
    /* PUK 비활성화 */
    case PIN_CP_RES_PUK_DISABLED:
    {
      new_state = PIN_CP_RES_PUK_DISABLED_SUCCESS;
      NetworkTask_pin_write(NewPin);
    }
    break;
    case PIN_CP_RES_PUK_DISABLED_SUCCESS:
    {
      new_state = PIN_CP_RES_NONE;
    }
    break;     
    default:
    break;
    /* 끝 */
  }
  return new_state;
}
/*===========================================================================

								Shared Func.

===========================================================================*/
/*===========================================================================
FUNCTION AES128_sample2

DESCRIPTION
  NetworkTask에서 상태값이 들어왔을 때 그에 따른 메시지를 출력하는 곳
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void AES128_sample2(void)
{
  // 암호화할 데이터
  uint8_t data[22] = {
      0x33, 0x14, 0x08, 0x35, 0x08, 0x64, 0x89, 0x80, 
      0x64, 0x60, 0x23, 0x21, 0x00, 0x00, 0x00, 0x03, 
      0x01, 0x00, 0x00, 0x5A, 0xAE, 0xCB
  };  // CBC 모드에서는 블록 크기(16바이트)에 맞추어야 하므로 32바이트로 패딩됨  
  uint8_t plain_text[32] = {0};
  // 암호화된 데이터가 저장될 배열
  uint8_t encrypted_text[32] = {0};

  // 복호화된 데이터가 저장될 배열
  uint8_t decrypted_text[32] = {0};
  memcpy(plain_text, data, 22);
   /* AES128 활성화 */
  MX_AES128_Init();
  // AES128 CBC 암호화 수행
  if (HAL_CRYP_Encrypt(&hcryp1, (uint32_t *)plain_text, sizeof(plain_text), (uint32_t *)encrypted_text, HAL_MAX_DELAY) != HAL_OK) {
      Error_Handler(); // 오류 처리
  }
  MX_AES128_Init();// IV가 적용안되는 현상이 발생하여 다시 초기화 해야 함.
  // AES128 CBC 복호화 수행
  if (HAL_CRYP_Decrypt(&hcryp1, (uint32_t *)encrypted_text, sizeof(encrypted_text), (uint32_t *)decrypted_text, HAL_MAX_DELAY) != HAL_OK) {
      Error_Handler(); // 오류 처리
  }

  /* AES128 비활성화 */
  if (HAL_CRYP_DeInit(&hcryp1) != HAL_OK)
  {
      Error_Handler();
  }  
}
/*===========================================================================
FUNCTION AES128_sample3

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void AES128_sample3(void)
{
  // 암호화 데이터 버퍼
  uint8_t encrypted_text[MAX_DATA_SIZE] = {0};
  // 복호화 데이터 버퍼
  uint8_t decrypted_text[MAX_DATA_SIZE] = {0};  

  uint8_t data[22] = 
  {
      0x33, 0x14, 0x08, 0x35, 0x08, 0x64, 0x89, 0x80, 
      0x64, 0x60, 0x23, 0x21, 0x00, 0x00, 0x00, 0x03, 
      0x01, 0x00, 0x00, 0x5A, 0xAE, 0xCB
  };  // CBC 모드에서는 블록 크기(16바이트)에 맞추어야 하므로 32바이트로 패딩됨   
  uint16_t encrypted_length = 0;
  uint16_t decrypted_length = 0;
  EncryptData(data, 22, encrypted_text, &encrypted_length);

  DecryptData(encrypted_text, encrypted_length, decrypted_text, &decrypted_length);

  data[0] = 0;

}
/*===========================================================================
FUNCTION EncryptData

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void EncryptData(uint8_t *input, uint16_t length, uint8_t *output, uint16_t *output_length)
{
  // 패딩 계산 (제로 패딩)
  uint16_t padded_length = ((length + 15) / 16) * 16;
  uint8_t padding_value = padded_length - length;
  // 입력 데이터에 제로 패딩 적용
  uint8_t padded_input[MAX_DATA_SIZE] = {0};  // 이미 0으로 초기화됨
  memcpy(padded_input, input, length);
  // 입력 데이터에 PKCS#7 패딩 적용
  for (uint32_t i = length; i < padded_length; i++)
  {
      padded_input[i] = padding_value;
  }
  // 출력 길이 설정
  *output_length = padded_length;

  // AES 핸들러 초기화
  // MX_AES128_Init();
  hcryp1.Instance = AES1;
  hcryp1.Init.DataType = CRYP_DATATYPE_8B;
  hcryp1.Init.KeySize = CRYP_KEYSIZE_128B;
  hcryp1.Init.pKey = pKeyAES1;
  hcryp1.Init.Algorithm = CRYP_AES_CBC;
  hcryp1.Init.pInitVect = pInitVectorAES1;
  hcryp1.Init.DataWidthUnit = CRYP_DATAWIDTHUNIT_WORD;
  hcryp1.Init.KeyIVConfigSkip = CRYP_KEYIVCONFIG_ONCE;

  if (HAL_CRYP_Init(&hcryp1) != HAL_OK) {
      Error_Handler();
  }  
  // AES128 CBC 암호화 수행
  if (HAL_CRYP_Encrypt(&hcryp1, (uint32_t*)padded_input, padded_length/4, (uint32_t *)output, HAL_MAX_DELAY) != HAL_OK) {
      Error_Handler();
  }
  /* Wait for processing to be done */
  while (HAL_CRYP_GetState(&hcryp1) != HAL_CRYP_STATE_READY);
  HAL_CRYP_DeInit(&hcryp1); // 사용 후 핸들러 비활성화

  padded_length = 0;
}
/*===========================================================================
FUNCTION DecryptData

DESCRIPTION
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void DecryptData(uint8_t *input, uint16_t length, uint8_t *output, uint16_t *output_length)
{

 uint8_t decrypt[MAX_DATA_SIZE] = {0};  // 이미 0으로 초기화됨
 uint8_t decrypt_length;
  // AES 핸들러 초기화
  // MX_AES128_Init();
  hcryp1.Instance = AES1;
  hcryp1.Init.DataType = CRYP_DATATYPE_8B;
  hcryp1.Init.KeySize = CRYP_KEYSIZE_128B;
  hcryp1.Init.pKey = pKeyAES1;
  hcryp1.Init.Algorithm = CRYP_AES_CBC;
  hcryp1.Init.pInitVect = pInitVectorAES1;
  hcryp1.Init.DataWidthUnit = CRYP_DATAWIDTHUNIT_WORD;
  hcryp1.Init.KeyIVConfigSkip = CRYP_KEYIVCONFIG_ONCE;

  if (HAL_CRYP_Init(&hcryp1) != HAL_OK) {
      Error_Handler();
  }
  // AES128 CBC 복호화 수행
  if (HAL_CRYP_Decrypt(&hcryp1, (uint32_t*)input, length/4, (uint32_t*)decrypt, HAL_MAX_DELAY) != HAL_OK) {
      Error_Handler();
  }
  /* Wait for processing to be done */
  while (HAL_CRYP_GetState(&hcryp1) != HAL_CRYP_STATE_READY);

  HAL_CRYP_DeInit(&hcryp1); // 사용 후 핸들러 비활성화

  // PKCS#7 패딩 제거 및 검증
  uint8_t padding_value = decrypt[length - 1];
  if (padding_value <= 16)
  {
      decrypt_length = length - padding_value;
      memcpy(output, decrypt, decrypt_length);
      *output_length = decrypt_length;
  }
  else
  {
      // 패딩 오류 처리
      Error_Handler();
  }
}
/*===========================================================================
FUNCTION cliMain

DESCRIPTION
  NetworkTask에서 상태값이 들어왔을 때 그에 따른 메시지를 출력하는 곳
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool pinMain(char* data, pin_check_process_res_def res, uint8_t count)
{
  bool print_ok = false;
  bool print_lncr = false;
  char data_buffer[32]={0,};
  memcpy(data_buffer, data, 32);
  bool status = false;
  /* HIDDEN exception */
  if(strstr(data_buffer,"CCDD2544")) // CS_ACTIVATION_MAGICNUMBER
  {
    /* 패스워드를 까먹었을 경우 강제적으로 디버그화면  */
    debug_level_set = DBG_LV_CLI;
    PIN_PRINT("\r\ngo to CLI\r\n");
    return true; // 강제로 빠져나감
  }
  else
  if(strncmp(data_buffer,"exit",4) == 0) // CS_ACTIVATION_MAGICNUMBER
  {
    /* 패스워드를 까먹었을 경우 강제적으로 디버그화면  */
    res = PIN_CP_RES_PIN_EXIT;
    return true; // 강제로 빠져나감
  }
  /* 데이터 확인 */

  // RUN CMD
  pin_check_process_res_def state = res;
  pin_check_process_res_def new_state; // while문을 빠져나가지 않고 다음 스테이트를 이동하고 싶을 때 값을 바꾸면 된다.
  new_state = state;
  while (new_state != PIN_CP_RES_NONE)
  {
		state = new_state;
		new_state = PIN_CP_RES_NONE;    
    switch(state)
    {
      case PIN_CP_RES_NONE:
      {
        /* 사용안함 */
      }
      break;
      case PIN_CP_RES_INPUT:
      {
        pin_check_process_res_def ret_state;
        ret_state = pinMain_menu(menu_state, data_buffer);
        memset(data_buffer,0,32);
        if(ret_state != PIN_CP_RES_NONE)
        {
          new_state = ret_state;
        }
      }
      break;
      /*#########################################################
                        PIN 활성화 설정 
      #########################################################*/
      case PIN_CP_RES_PIN_SET_START:
      {
        /* PIN set 시작, "Old PIN:" 출력하도록 함 */
        debug_level_set = DBG_LV_DISABLE;
        menu_state = PIN_MS_PIN_SET_START;
        new_state = PIN_CP_RES_INPUT;
        /* 명령 날렸던 state 저장 */
        wait_state = PIN_CP_RES_PIN_SET_START;
      }
      break;
      case PIN_CP_RES_PIN_SET_NEW:
      {
        /* PIN set 시작, "New PIN:" 출력하도록 함 */
        menu_state = PIN_MS_PIN_SET_NEWPIN;
        new_state = PIN_CP_RES_INPUT;
        /* 명령 날렸던 state 저장 */
        wait_state = PIN_CP_RES_PIN_SET_NEW;
      }
      break;
      case PIN_CP_RES_PIN_SET_CONFIRM:
      {
        /* PIN set 시작, "New PIN:" 출력하도록 함 */
        menu_state = PIN_MS_PIN_SET_CONFIRM;
        new_state = PIN_CP_RES_INPUT;
        /* 명령 날렸던 state 저장 */
        wait_state = PIN_CP_RES_PIN_SET_CONFIRM;
      }
      break;
      case PIN_CP_RES_PIN_SET_RESET:
      {
        menu_state = PIN_MS_PIN_SET_RESET;
        new_state = PIN_CP_RES_INPUT;
        /* 명령 날렸던 state 저장 */
        wait_state = PIN_CP_RES_PIN_SET_RESET;
        // PIN_PRINT("OK\r\n");
        print_ok = true;
      }
      break;      
      /*#########################################################
                        PIN 확인 및 비활성화 
      #########################################################*/
      case PIN_CP_RES_PIN_DISABLED:
      {
        /* PIN set 시작, "New PIN:" 출력하도록 함 */
        debug_level_set = DBG_LV_DISABLE;
        menu_state = PIN_MS_DISABLE;
        new_state = PIN_CP_RES_INPUT;
        /* 명령 날렸던 state 저장 */
        wait_state = PIN_CP_RES_PIN_DISABLED;
      }
      break;
      case PIN_CP_RES_PIN_DISABLED_SUCCESS:
      {
        debug_level_set = DBG_LV_CLI;
        menu_state = PIN_MS_NONE;
        // PIN_PRINT("OK\r\n");
        print_ok = true;
      }
      break;
      /*#########################################################
                        PUK 비활성화 
      #########################################################*/
      case PIN_CP_RES_PUK_DISABLED:
      {
        /* PIN set 시작, "New PIN:" 출력하도록 함 */
        debug_level_set = DBG_LV_DISABLE;
        menu_state = PIN_MS_UNBLOCK;
        new_state = PIN_CP_RES_INPUT;
        /* 명령 날렸던 state 저장 */
        wait_state = PIN_CP_RES_PUK_DISABLED;
      }
      break;
      case PIN_CP_RES_PUK_DISABLED_SUCCESS:
      {
        /* PUK 확인이 될 경우, PIN 입력화면으로 이동해야 함. */
        new_state = PIN_CP_RES_PIN_DISABLED;
        // PIN_PRINT("OK\r\n");
        print_ok = true;
      }
      break;      
      /*#########################################################
                              ETC
      #########################################################*/
      case PIN_CP_RES_PIN_EXIT:
      {
        debug_level_set = DBG_LV_CLI;
        menu_state = PIN_MS_NONE;
        // PIN_PRINT("OK\r\n");
        print_ok = true;
      }
      break;
      /* BC95 첫부팅때 상태 메시지 전달 받는 곳 */
      case PIN_CP_RES_PIN_REQUIRED:
      {
        new_state = PIN_CP_RES_PIN_DISABLED;
        print_lncr = true;
      }
      break;
      case PIN_CP_RES_PIN_BLOCKED:
      {
        new_state = PIN_CP_RES_PUK_DISABLED;
        PIN_PRINT("\r\nPIN 입력 3회 연속 오류, 영업점을 방문하세요.\r\n");
        /* NW Detach 해야함  ->> 이부분은 BC95가 알아서 하는 듯.*/ 
        si_data_request(SI_DETACH_F,false,false,0);
      }
      break;
      case PIN_CP_RES_PUK_BLOCKED:
      {
        /* 아예 막혀있어서 "UICC가 영구적으로 사용할 수 없음 출력" */
        debug_level_set = DBG_LV_DISABLE;
        menu_state = PIN_MS_PUK_BLOCK; // 입력값을 받아도 다시 여기로와서 아래 문구 출력시키려고 추가
        PIN_PRINT("\r\nUICC 영구 사용 불가, UICC 교체를 위해 영업점을 방문하세요.\r\n"); 
        // print_lncr = true;
      }
      break;
      /* AT+CMD에 대한 응답값 */
      case PIN_CP_RES_OK:
      {
        new_state = pinMain_next_state(wait_state);
        // PIN_PRINT("OK\r\n");
        wait_state = PIN_CP_RES_NONE;
      }
      break;   
      case PIN_CP_RES_PIN_ALREADY_ENABLED:
      {
        /* 이미 PIN 활성화 상태 */
        new_state = pinMain_next_state(wait_state);
        // PIN_PRINT("이미 활성화 상태 입니다.\r\n"); 
        wait_state = PIN_CP_RES_NONE;
      }
      break;
      case PIN_CP_RES_ERR_PIN_DISABLED:
      {
        /* 이미 PIN 비활성화 상태 */
        debug_level_set = DBG_LV_CLI;
        // PIN_PRINT("이미 비활성화 상태 입니다.\r\n");      
      }
      break;   
      case PIN_CP_RES_ERR_PIN_RETRY:
      {
        /* PIN 입력 횟수 출력 */
        PIN_PRINT("PIN 남은 입력 횟수: (%d)\r\n", count);
        if((menu_state == PIN_MS_PIN_SET_NEWPIN) || (menu_state == PIN_MS_PIN_SET_CONFIRM) )
        {
          new_state = PIN_CP_RES_PIN_SET_START; // 다시 Old PIN 입력하는 곳으로 이동함.
        }
        else
        {
          new_state = PIN_CP_RES_INPUT; 
        }
      }
      break;
      case PIN_CP_RES_ERR_PIN_BLOCK:
      {
        /* 경고 메시지 출력 하는 곳으로 이동. */
        /* 이 부분은 PIN을 입력하다가 3회 오류가 발생되면 들어오는 곳임  */
        new_state = PIN_CP_RES_PIN_BLOCKED;
      }
      break;   
      case PIN_CP_RES_ERR_PUK_RETRY:
      {
        /* PUK 입력 횟수 출력 */
        PIN_PRINT("PUK 남은 입력 횟수 (%d)\r\n", count);
        new_state = PIN_CP_RES_INPUT; 
      }
      break;
      case PIN_CP_RES_ERR_PUK_BLOCK:
      {
        /* 경고 메시지 출력 하는 곳으로 이동. */
        new_state = PIN_CP_RES_PUK_BLOCKED;
      } 
      break;   
      case PIN_CP_RES_ERR_WRONG:
      {
        /* 언제뜨는 지모르겠음 */
      }
      break;
      case PIN_CP_RES_ERR:
      {
        /* 커맨드 잘못 입력했을 경우 */
        /* 예를들어 비밀번호를 짧게 썼다든지 
        AT+NPIN=0,000
        ERROR
        */
        /* 보통 이때는 "4~8자리로 설정해주세요"라고 출력해야함 */
        PIN_PRINT("\r\n4~8자리로 설정해주세요.\r\n"); 
        new_state = PIN_CP_RES_INPUT;
      }
      break;   
      default:
      break;
    }
    /* OK, CR & LN 프린트 구간  */
    if(print_lncr)
    {
      print_lncr = false;
      PIN_PRINT("\r\n");
    }

    if(print_ok)
    {
      print_ok = false;
      PIN_PRINT("OK\r\n");
    }
    // PIN_PRINT("TEST\r\n");
    osDelay(1);
  }
  return status;
}
