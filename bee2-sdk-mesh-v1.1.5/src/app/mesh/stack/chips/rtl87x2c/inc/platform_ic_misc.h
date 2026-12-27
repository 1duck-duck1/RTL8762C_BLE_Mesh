/**
*****************************************************************************************
*     Copyright(c) 2015, Realtek Semiconductor Corporation. All rights reserved.
*****************************************************************************************
  * @file     platform_ic_misc.h
  * @brief    Head file for platform miscellaneous of different ic.
  * @details  Data types and external functions declaration.
  * @author   sterling
  * @date     2024-2-21
  * @version  v1.0
  * *************************************************************************************
  */

/* Define to prevent recursive inclusion */
#ifndef _PLATFORM_IC_MISC_H_
#define _PLATFORM_IC_MISC_H_

/* Add Includes here */
#include <string.h>
#include "platform_types.h"
#include "rtl876x_wdg.h"
#include "ftl.h"
BEGIN_DECLS

#define plt_reset(reason)                                     WDG_SystemReset(RESET_ALL, UPPER_CMD_RESET)

#define _os_msg_queue_create(pp_handle, msg_num, msg_size)    os_msg_queue_create(pp_handle, msg_num, msg_size)

/** @} */
/** @} */

END_DECLS

#endif /* _PLATFORM_IC_MISC_H_ */
