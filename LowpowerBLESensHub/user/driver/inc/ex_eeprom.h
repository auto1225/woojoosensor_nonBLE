#ifndef EX_EEPROM
#define EX_EEPROM
/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*

                EX_EEPROM   H  E  A  D  E  R    F  I  L  E

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

    Copyright (c) 2023 by CS INCORPORATED.
    All Rights Reserved.
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/

/*===========================================================================

                        M A C R O

===========================================================================*/
//#define M24128XFCU
#define EEPROM_ADDRESS             0xA0    /* EEPROM M24128XFCU Address  */
#define EEPROM_PAGESIZE            32     /* EEPROM M24128XFCU used     */
#define EEPROM_LONG_TIMEOUT        1000    /* Long Timeout 1s */

/* When using M24128 set TIMING to 0x00D00E28 to reach 1 MHz speed */
/* (Rise time = 120ns, Fall time = 25ns) */
#define EEPROM_TIMING              0x00D00E28
/*===========================================================================

                        T Y P E   D E F

===========================================================================*/

/*===========================================================================

                        STATE MACHINE

===========================================================================*/


/*===========================================================================

                            Shared Func.

===========================================================================*/
extern bool ex_eeprom_read(uint16_t address, uint8_t *ptr, uint16_t size);
extern bool ex_eeprom_write(uint16_t address, uint8_t *ptr, uint16_t size);
extern void ex_eeprom_test(void);
#endif /* EX_EEPROM */
