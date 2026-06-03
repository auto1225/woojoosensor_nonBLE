#ifndef CLI_H
#define CLI_H
/*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*

               CLI   H  E  A  D  E  R    F  I  L  E

GENERAL DESCRIPTION


EXTERNALIZED FUNCTIONS

INITIALIZATION AND SEQUENCING REQUIREMENTS

    Copyright (c) 2023 by CS INCORPORATED.
    All Rights Reserved.
*====*====*====*====*====*====*====*====*====*====*====*====*====*====*====*/

/*===========================================================================

                        M A C R O

===========================================================================*/
#define SYSTEM_RESET_COUNT_MS 5000
/*===========================================================================

                        T Y P E   D E F

===========================================================================*/

/*===========================================================================

                        STATE MACHINE

===========================================================================*/


/*===========================================================================

                        Shared Func.

===========================================================================*/
extern bool cliMain(char* rawdata);
extern bool cliInit(void);
extern void safe_strncpy(char *dest, char *src);
extern uint32_t strnlen_s(char *str) ;
extern bool copy_last_n_chars(char *dest, uint32_t dest_size, char *source, int n) ;
#endif /* CLI_H */
