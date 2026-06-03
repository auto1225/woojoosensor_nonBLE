/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*


					NVTASK    C O D E

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

    Copyright (c) 2023 by CS INCORPORATED.
    All Rights Reserved.
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/


/* <EJECT> */
/*===========================================================================
						EDIT HISTORY FOR MODULE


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
#define NV_RW_RETRY_MAX 5
#define NVTASK_FLAG 0x00000070U
/*===========================================================================

                        T Y P E   D E F

===========================================================================*/
/*===========================================================================

                        Variable

===========================================================================*/

/*===========================================================================

                        Private function

===========================================================================*/


/*===========================================================================

                                Local Func.

===========================================================================*/

/*===========================================================================
FUNCTION nv_page_init

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
static bool nv_var_init(void)
{
    bool status = false;
    sensor_info_var_type get_sens = {0,};
    nv_setting_value_type data = {0,};
    si_info_var_type get_si = {0,};
    nv_freespace2_group_type info = {0,};
    uint32_t addr;
    uint32_t length;

    addr = FLASH_SETTING_VALUE_START_ADDR;
    length = sizeof(nv_setting_value_type);

    status = nv_read(NST_INTERNAL_FLASH, addr, (uint8_t*)&data, length);
    if(status)
    {
        if(data.gen.check == FLASH_CHECK_MAGICNUMBER)
        {   
            /* general */
            user_device_mode_set(data.gen.mode);
            common.act_magic_num = data.gen.act_magic_num;
            /* network & lora & LGU+  */
            get_si_info_var(&get_si);
            memcpy(&get_si.net,&data.net,sizeof(nv_network_group_type));
            memcpy(&get_si.lora, &data.lora,sizeof(nv_lora_group_type));
            memcpy(&get_si.lg, &data.lg,sizeof(nv_lguplus_group_type));
            set_si_info_var(get_si);
            /* sensor*/
            memcpy(&get_sens.a121, &data.sens.a121,sizeof(nv_sensor_a121_group_type));
            set_sens_info_var(get_sens);
            bool sensor_check = a121_setval_read(&get_sens.a121.thresh_hold, &get_sens.a121.period);
            nv_read(NST_INTERNAL_FLASH, FLASH_FREE_SPACE2_START_ADDR, (uint8_t*)&info, sizeof(nv_freespace2_group_type));
            bool NewFirmware_check = false;
            if(info.fw_check_flag == FW_CHECK_MAGICNUMBER)
            {
                NewFirmware_check = true;
            }

            if((!sensor_check) || (NewFirmware_check == true))
            {
            	/* 기본값으로 재설정 */
                data.sens.a121.thresh_hold = A121_DEFAULT_THRESHOLD;
                data.sens.a121.period = A121_DEFAULT_PERIOD;
                memcpy(&get_sens.a121, &data.sens.a121,sizeof(nv_sensor_a121_group_type));
                status = nv_write(NST_INTERNAL_FLASH, true, addr, (uint8_t*)&data, length);
                if(status)
                {
                    /* sensor */
                    set_sens_info_var(get_sens);
                    a121_setval_read(&get_sens.a121.thresh_hold, &get_sens.a121.period);
                    SensorTask_common_messageput(SENSOR_INIT_F, false);
                }
                // FATAL_PRINT("NV sensor rewrite %s[%d,%d]", status ? "success":"fail",!sensor_check, NewFirmware_check);
            }
            // DBG_PRINT(TT_C_BLACK,"NV read ok");
        }
        else
        {
            /* general */
            data.gen.mode = UDM_NOT_USED;
            user_device_mode_set(data.gen.mode);
            data.gen.check = FLASH_CHECK_MAGICNUMBER;
            /* network & lora  */
            // get_si_info_var(&get_si);
            safe_strncpy(get_si.net.host, CS_SERVER_HOST);
            safe_strncpy(get_si.net.port, CS_SERVER_PORT);
            memcpy(&data.net,&get_si.net,sizeof(nv_network_group_type));
            // safe_strncpy(get_si.lora.deveui, CS_LORA_DEVEUI);
            // safe_strncpy(get_si.lora.appeui, CS_LORA_APPEUI);
            // safe_strncpy(get_si.lora.appkey, CS_LORA_APPKEY);
            // memcpy(&data.lora, &get_si.lora,sizeof(nv_lora_group_type));
            memset(&data.lora, 0x00, sizeof(nv_lora_group_type));

            /* LGUPLUS */
            /* ip/port */
            safe_strncpy(get_si.lg.qr.host, LGUPLUS_SERVER_HOST);
            safe_strncpy(get_si.lg.qr.port, LGUPLUS_SERVER_PORT);            
            /* lwm2m ip/port */
            safe_strncpy(get_si.lg.lwm2m.host, LGUPLUS_LWM2M_SERVER_HOST);
            safe_strncpy(get_si.lg.lwm2m.port, LGUPLUS_LWM2M_SERVER_PORT);            
            /* lwm2m info */
            safe_strncpy(get_si.lg.service_code, LGUPLUS_LWM2M_SERVICE_CODE);
            safe_strncpy(get_si.lg.device_name, LGUPLUS_LWM2M_DEVICE_NAME);            
            safe_strncpy(get_si.lg.pin_number, LGUPLUS_LWM2M_PIN_DEFAULT); 
            // safe_strncpy(get_si.lg.iccid, LGUPLUS_LWM2M_PIN_DEFAULT); 
            memcpy(&data.lg, &get_si.lg, sizeof(nv_lguplus_group_type));            
            /* sensor */
            get_sens.a121.thresh_hold = A121_DEFAULT_THRESHOLD;
            get_sens.a121.period = A121_DEFAULT_PERIOD;
            memcpy(&data.sens.a121, &get_sens.a121,sizeof(nv_sensor_a121_group_type));

            status = nv_write(NST_INTERNAL_FLASH, true, addr, (uint8_t*)&data, length);
            if(status)
            {
                /* network & LoRa*/
                set_si_info_var(get_si);
                /* sensor */
                set_sens_info_var(get_sens);
                a121_setval_read(&get_sens.a121.thresh_hold, &get_sens.a121.period);
                // DBG_PRINT(TT_C_BLACK,"NV init ok");
            }
            /* 펌웨어 최초 부팅 시 RAM초기화용 */
            reset_system_resetcode();
        }
    }

    /* error check log */
    // if( status == false )
    // {
    //     DBG_PRINT(TT_C_GREEN,"NV Fail");
    //     // DBG_PRINT(TT_C_RED,"NV fail check:%d, err:%d, stat:%d",gen.check, error_cnt, status);
    // }

    return status;
}
/*===========================================================================

                            share Func.

===========================================================================*/
void NvTask_init(void)
{
    bool status;
    status = nv_var_init();
    if(!status)
    {
        FATAL_PRINT("NV init Fail");
    }
    // DBG_PRINT(TT_C_GREEN,"[NV INIT, %s]", status ? "SUCCESS" : "FAIL");
    system_init_check_set(SYSINIT_NV, status);
}
/*===========================================================================
FUNCTION nv_write

DESCRIPTION
length : sizeof 
erase : erase 사용여부 확인 
DEPENDENCIES  

SIDE EFFECTS

===========================================================================*/
bool nv_write(nv_storage_type type, bool erase, uint32_t addr, uint8_t *data, uint32_t length)
{
    bool status = false;
    uint8_t err_cnt = 0;
    uint16_t write_crc16 = 0;
    uint16_t read_crc16 = 0;
    uint32_t len = 0;
    len = length;
    switch(type)
    {
        case NST_INTERNAL_FLASH:
        {
            if(erase)
            {
                status = flashErase(addr, len);
                if(!status) err_cnt++;
                user_HAL_Delay(10);// 강제로 텀 줘야함.. erase하고 바로 쓰기하면 터질 수 있음.
            }
            status = flashWrite(addr, data, len);
            if(!status) err_cnt++;
            write_crc16 = CRC16(0, data, len);
            memset(data,0, len);
            status = flashRead(addr, (uint8_t *)data, len);
            if(!status) err_cnt++;

            if(err_cnt == 0)
            {
                read_crc16 = CRC16(0, (uint8_t *)data, len);
                if(write_crc16 == read_crc16)
                {
                    status = true;
                }
                else
                {
                    status = false;
                }
            }
        }
        break;
        case NST_I2C_EEPROM:
        {
            status = false;
        }
        break;
        case NST_SPI_EEPROM:
        {
            status = false;
        }
        break;
        default:
        break;
    }

    return status;
}
/*===========================================================================
FUNCTION nv_burst_write

DESCRIPTION
length : sizeof 
erase : erase 사용여부 확인 
DEPENDENCIES  

SIDE EFFECTS

===========================================================================*/
bool nv_burst_write(nv_storage_type type, uint32_t addr, uint8_t *data, uint32_t length)
{
    bool status = false;
    uint32_t len = 0;
    len = length;
    switch(type)
    {
        case NST_INTERNAL_FLASH:
        {
            status = flashWrite(addr, data, len);
        }
        break;
        case NST_I2C_EEPROM:
        {
            status = false;
        }
        break;
        case NST_SPI_EEPROM:
        {
            status = false;
        }
        break;
        default:
        break;
    }

    return status;
}
/*===========================================================================
FUNCTION nv_read

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool nv_read(nv_storage_type type, uint32_t addr, uint8_t *data, uint32_t length)
{
    bool status = false;
    switch(type)
    {
        case NST_INTERNAL_FLASH:
        {
            memset(data,0,length);
            status = flashRead(addr, (uint8_t *)data, length);
        }
        break;
        case NST_I2C_EEPROM:
        {
            status = false;
        }
        break;
        case NST_SPI_EEPROM:
        {
            status = false;
        }
        break;
        default:
        break;
    }
    return status;
}
/*===========================================================================
FUNCTION nv_eraseall

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool nv_eraseall(nv_storage_type type, uint32_t addr, uint32_t length)
{
    bool status = false;
    switch(type)
    {
        case NST_INTERNAL_FLASH:
        {
            status = flashErase(addr, length);
        }
        break;
        case NST_I2C_EEPROM:
        {
            status = false;
        }
        break;
        case NST_SPI_EEPROM:
        {
            status = false;
        }
        break;
        default:
        break;
    }
    return status;
}
/*===========================================================================
FUNCTION nv_test

DESCRIPTION
    테스트 결과 : write하고 read 했을 때 값이 뒤집혀 있지 않았음.. 그대로 쓰면 될듯.
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void nv_test(void)
{
    uint16_t crc16 = 0;
    uint16_t crc16_read = 0;
    uint16_t crc16_read1 = 0;
    UNUSED(crc16);
    UNUSED(crc16_read);
    UNUSED(crc16_read1);
	bool flash_ret = false;
	UNUSED(flash_ret);
    uint32_t length,length1,length2,length3,length4;
    uint32_t addr;
    nv_setting_value_type data = {0,};
    nv_setting_value_type data1 = {0,};

    data.gen.check = 0xAABBCCDD;
    data.gen.act_magic_num = 0x12345678;
    data.sens.a121.period = 0xABCD;
    data.sens.a121.thresh_hold = 0x1234;
    addr = FLASH_SETTING_VALUE_START_ADDR;
    length1 = sizeof(nv_general_group_type);
    length2 = sizeof(nv_network_group_type);
    length3 = sizeof(nv_lora_group_type);
    length4 = sizeof(nv_sensor_group_type);
    length = length1+length2+length3+length4;
    length = sizeof(nv_setting_value_type);
//    memcpy(test_buf,&data,length);// 데이터 안뒤집힘..
//    memcpy(&data3,&data,length); // 데이터 안뒤집힘..

    flash_ret = flashErase(addr, length);

    crc16 = CRC16(0, (uint8_t*)&data, length);
    flash_ret = flashWrite(addr, (uint8_t *)&data, length);
    flash_ret = flashRead(addr, (uint8_t *)&data1, length);
    crc16_read = CRC16(0, (uint8_t*)&data1, length);
    memset(&data, 0, length);
    flash_ret = flashRead(addr, (uint8_t*)&data, length);

//    memset(&data, 0, length);
    flash_ret = nv_read(NST_INTERNAL_FLASH, addr, (uint8_t*)&data, length);
    crc16_read1 = CRC16(0, (uint8_t *)&data, length);


    flash_ret = false;
}
/*===========================================================================
FUNCTION nv_flash_write

DESCRIPTION
   *  Notify the CPU2 that some flash erase activity may be executed
   *  On reception of this command, the CPU2 enables the BLE timing protection versus flash erase processing
   *  The Erase flash activity will be executed only when the BLE RF is idle for at least 25ms
   *  The CPU2 will prevent all flash activity (write or erase) in all cases when the BL RF Idle is shorter than 25ms.
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool nv_flash_write(uint32_t addr, uint8_t* ptr, uint32_t len)
{
    bool ret = false;
	osStatus_t status;
	nv_cmd_type msg = {0,};
	msg.req.hdr.cmd = NV_INTERNAL_FLASH_WRITE_F;
	msg.req.hdr.id = osThreadGetId();
    msg.req.addr = addr;
    msg.req.ptr = ptr;
    msg.req.len = len;
    msg.req.status = &ret;
	status = osMessageQueuePut(Nv_MsgQueueHandle, &msg, 0, osWaitForever);
	if (status != osOK)
	{
        FreeRTOS_exceptionCb();
	}
    osThreadFlagsWait(NVTASK_FLAG, osFlagsWaitAny, osWaitForever);

    return ret;
}
/*===========================================================================
FUNCTION nv_flash_burst_write

DESCRIPTION
   *  Notify the CPU2 that some flash erase activity may be executed
   *  On reception of this command, the CPU2 enables the BLE timing protection versus flash erase processing
   *  The Erase flash activity will be executed only when the BLE RF is idle for at least 25ms
   *  The CPU2 will prevent all flash activity (write or erase) in all cases when the BL RF Idle is shorter than 25ms.
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool nv_flash_burst_write(uint32_t addr, uint8_t* ptr, uint32_t len)
{
    bool ret = false;
	osStatus_t status;
	nv_cmd_type msg = {0,};
	msg.req.hdr.cmd = NV_INTERNAL_FLASH_BURST_WRITE_F;
	msg.req.hdr.id = osThreadGetId();
    msg.req.addr = addr;
    msg.req.ptr = ptr;
    msg.req.len = len;
    msg.req.status = &ret;
	status = osMessageQueuePut(Nv_MsgQueueHandle, &msg, 0, osWaitForever);
	if (status != osOK)
	{
        FreeRTOS_exceptionCb();
	}
    osThreadFlagsWait(NVTASK_FLAG, osFlagsWaitAny, osWaitForever);
    return ret;
}
/*===========================================================================
FUNCTION nv_flash_read

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool nv_flash_read(uint32_t addr, uint8_t* ptr, uint32_t len)
{
    bool ret = false;
	osStatus_t status;
	nv_cmd_type msg = {0,};
	msg.req.hdr.cmd = NV_INTERNAL_FLASH_READ_F;
	msg.req.hdr.id = osThreadGetId();
    msg.req.addr = addr;
    msg.req.ptr = ptr;
    msg.req.len = len;
    msg.req.status = &ret;
	status = osMessageQueuePut(Nv_MsgQueueHandle, &msg, 0, osWaitForever);
	if (status != osOK)
	{
        FreeRTOS_exceptionCb();
	}
    osThreadFlagsWait(NVTASK_FLAG, osFlagsWaitAny, osWaitForever);

    return ret;
}
/*===========================================================================
FUNCTION nv_flash_erase

DESCRIPTION
   *  Notify the CPU2 that some flash erase activity may be executed
   *  On reception of this command, the CPU2 enables the BLE timing protection versus flash erase processing
   *  The Erase flash activity will be executed only when the BLE RF is idle for at least 25ms
   *  The CPU2 will prevent all flash activity (write or erase) in all cases when the BL RF Idle is shorter than 25ms.
DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool nv_flash_erase(uint32_t addr, uint32_t len)
{
    bool ret = false;
	osStatus_t status;
	nv_cmd_type msg = {0,};
	msg.req.hdr.cmd = NV_INTERNAL_FLASH_ERASEALL_F;
	msg.req.hdr.id = osThreadGetId();
    msg.req.addr = addr;
    msg.req.len = len;
    msg.req.status = &ret;
	status = osMessageQueuePut(Nv_MsgQueueHandle, &msg, 0, osWaitForever);
	if (status != osOK)
	{
        FreeRTOS_exceptionCb();
	}
    osThreadFlagsWait(NVTASK_FLAG, osFlagsWaitAny, osWaitForever);

    return ret;
}
/*===========================================================================
FUNCTION nv_flash_init

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
bool nv_flash_init(void)
{
    bool ret = false;
	osStatus_t status;
	nv_cmd_type msg = {0,};
	msg.req.hdr.cmd = NV_THREAD_INIT_F;
	msg.req.hdr.id = osThreadGetId();
    msg.req.status = &ret;
	status = osMessageQueuePut(Nv_MsgQueueHandle, &msg, 0, osWaitForever);
	if (status != osOK)
	{
        FreeRTOS_exceptionCb();
	}
    osThreadFlagsWait(NVTASK_FLAG, osFlagsWaitAny, osWaitForever);

    return ret;
}
/*===========================================================================
FUNCTION NvTask

DESCRIPTION

DEPENDENCIES

SIDE EFFECTS

===========================================================================*/
void NvTask(void *argument)
{
	nv_cmd_type msg={0,};
	osStatus_t status;
    osPriority_t priority = osPriorityNone;
	osThreadId_t id = NULL;
	UNUSED(id);
	UNUSED(priority);
    NvTask_init();
  /* Infinite loop */
    for(;;)
    {
        status = osMessageQueueGet(Nv_MsgQueueHandle, &msg, NULL, osWaitForever);   // wait for message
        if (status == osOK)
        {
            /* 우선순위 올리기 */
			switch(msg.hdr.cmd)
			{
                case NV_THREAD_INIT_F:
				case NV_INTERNAL_FLASH_WRITE_F:
                case NV_INTERNAL_FLASH_BURST_WRITE_F:
                case NV_INTERNAL_FLASH_READ_F:
                case NV_INTERNAL_FLASH_ERASEALL_F:
				{
					id = osThreadGetId();
					priority = osThreadGetPriority(id);
					status = osThreadSetPriority(id, osPriorityBelowNormal);  // Set thread priority
					if (status == osOK)
					{
						// Thread priority changed to BelowNormal
					}
				}
				default:
					break;
			}
			/* processing */
            switch(msg.hdr.cmd)
            {
                case NV_THREAD_INIT_F:
                {
                    osSemaphoreAcquire(SemNvId, osWaitForever);
                    *msg.req.status = nv_var_init();
                    osSemaphoreRelease(SemNvId);
                    osThreadFlagsSet(msg.hdr.id, NVTASK_FLAG);  
                }
                    break;
                case NV_TIMER_F:
                {
                }
                    break;
                case NV_EEPROM_WRITE_F:
                {
                }
                    break;
                case NV_EEPROM_READ_F:
                {
                }
                    break;
                case NV_EEPROM_ERASEALL_F:
                {
                }
                    break;
                case NV_INTERNAL_FLASH_WRITE_F:
                {
                    osSemaphoreAcquire(SemNvId, osWaitForever);
                    *msg.req.status = nv_write(NST_INTERNAL_FLASH, true, msg.req.addr, msg.req.ptr, msg.req.len); 
                    osSemaphoreRelease(SemNvId);
                    osDelay(30); // BLE timing 방지용 
                    osThreadFlagsSet(msg.hdr.id, NVTASK_FLAG);     
                }
                    break;
                case NV_INTERNAL_FLASH_BURST_WRITE_F:
                {
                    osSemaphoreAcquire(SemNvId, osWaitForever);
                    *msg.req.status = nv_burst_write(NST_INTERNAL_FLASH, msg.req.addr, msg.req.ptr, msg.req.len); 
                    osSemaphoreRelease(SemNvId);
                    osDelay(30);
                    osThreadFlagsSet(msg.hdr.id, NVTASK_FLAG);     
                }
                    break;                    
                case NV_INTERNAL_FLASH_READ_F:
                {
                    osSemaphoreAcquire(SemNvId, osWaitForever);
                    *msg.req.status = nv_read(NST_INTERNAL_FLASH, msg.req.addr, msg.req.ptr, msg.req.len);
                    osSemaphoreRelease(SemNvId); 
                    osThreadFlagsSet(msg.hdr.id, NVTASK_FLAG);                       
                }
                    break;
                case NV_INTERNAL_FLASH_ERASEALL_F:
                {
                    osSemaphoreAcquire(SemNvId, osWaitForever);
                    *msg.req.status = flashErase(msg.req.addr, msg.req.len);
                    osSemaphoreRelease(SemNvId);
                    osDelay(30);
                    osThreadFlagsSet(msg.hdr.id, NVTASK_FLAG);  
                }
                    break;
                default:
                    break;
            }
			/* 우선순위 설정 원복*/
			switch(msg.hdr.cmd)
			{
                case NV_THREAD_INIT_F:
				case NV_INTERNAL_FLASH_WRITE_F:
                case NV_INTERNAL_FLASH_BURST_WRITE_F:
                case NV_INTERNAL_FLASH_READ_F:
                case NV_INTERNAL_FLASH_ERASEALL_F:
				{
					status = osThreadSetPriority(id, priority);  // Set thread priority
					if (status == osOK)
					{
						// Thread priority changed to BelowNormal
					}
				}
				default:
					break;
			}            
        }
    }
  /* USER CODE END WakeupTask */
}
