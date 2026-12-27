/**
*****************************************************************************************
*     Copyright(c) 2015, Realtek Semiconductor Corporation. All rights reserved.
*****************************************************************************************
  * @file     nlc_models.h
  * @brief    Source file for nlc models.
  * @details  Data types and external functions declaration.
  * @author   sterling
  * @date     2023-12-5
  * @version  v1.0
  * *************************************************************************************
  */
#ifndef _NLC_MODELS_H_
#define _NLC_MODELS_H_

#include "platform_types.h"

BEGIN_DECLS

typedef enum
{
    OCS_DEVICE_PROPERTY_MOTION_SENSED,
    OCS_DEVICE_PROPERTY_PEOPLE_COUNT,
    OCS_DEVICE_PROPERTY_PRESENCE_DETECTED,
} osc_device_property_t;

void als_models_init(uint8_t element_index);
void blc_models_init(uint8_t element_index);
void bss_models_init(uint8_t element_index);
void dic_models_init(uint8_t element_index);
void enm_models_init(uint8_t element_index);
void ocs_models_init(uint8_t element_index, osc_device_property_t ocs_device_property);

END_DECLS

#endif /* _NLC_MODELS_H_ */
