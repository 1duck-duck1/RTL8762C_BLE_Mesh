/**
*****************************************************************************************
*     Copyright(c) 2015, Realtek Semiconductor Corporation. All rights reserved.
*****************************************************************************************
  * @file     gap_manufacture_adv.h
  * @brief    Head file for GAP manufacture adv used by RTK.
  * @details  Data types and external functions declaration.
  * @author   bill
  * @date     2018-10-10
  * @version  v1.0
  * *************************************************************************************
  */

#ifndef _GAP_MANUFACTURE_ADV_H
#define _GAP_MANUFACTURE_ADV_H

/* Add Includes here */
#include "platform_misc.h"
#include "gap.h"
#include "gap_conn_le.h"

BEGIN_DECLS

/** @addtogroup GAP_Manufacture_Adv
  * @{
  */

/** @defgroup GAP_Manufacture_Adv_Exported_Macros Exported Macros
  * @brief
  * @{
  */
#define MANUFACTURE_ADV_DATA_COMPANY_ID         0x005d //!< Realtek

#define MANUFACTURE_ADV_DATA_TYPE_BT_ADDR       0x00
#define MANUFACTURE_ADV_DATA_TYPE_DFU           0x01
#define MANUFACTURE_ADV_DATA_TYPE_GROUP         0x02
#define MANUFACTURE_ADV_DATA_TYPE_FAST_PROV     0x07

/* For Bee2 Bcut */
#define DFU_PRODUCT_ID_TEST                     0x00000000
#define DFU_PRODUCT_ID_MESH_PROVISIONER         0x00000001
#define DFU_PRODUCT_ID_MESH_DEVICE              0x00000002
#define DFU_PRODUCT_ID_MESH_LIGHT               0x00000003
#define DFU_PRODUCT_ID_MESH_ALI_LIGHT           0x00000004
#define DFU_PRODUCT_ID_MESH_SINGLE_FIRE_SWITCH  0x00000005
#define DFU_PRODUCT_ID_MESH_UNKNOWN             0x00000006
#define DFU_PRODUCT_ID_GROUP_RCU                0x00000007

/* fast provision */
#define FAST_PROV_ADV                           0x01
#define FAST_PROV_NET_KEY                       0x02
#define FAST_PROV_APP_KEY                       0x03
#define FAST_PROV_IV_INDEX                      0x04
#define FAST_PROV_DEV_ADDR                      0x05
#define FAST_PROV_DEV_KEY                       0x06
/** @} */

/** @defgroup GAP_Manufacture_Adv_Exported_Types Exported Types
  * @brief
  * @{
  */
typedef struct
{
    uint32_t product_id;
    uint32_t app_version;
    uint32_t patch_version;
} _PACKED4_ manufacture_adv_data_dfu_t;

typedef struct
{
    uint8_t node_state : 1;
    uint8_t net_key_valid : 1;
    uint8_t iv_index_valid : 1;
    uint8_t app_key_valid : 1;
    uint8_t dev_key_valid : 1;
    uint8_t dev_addr_valid : 1;
    uint8_t rfu : 2;
} _PACKED4_ fast_prov_node_state_t;

typedef struct
{
    uint32_t pid;
    uint8_t mac_addr[6];
    uint8_t elem_num;
    union
    {
        fast_prov_node_state_t node_state;
        uint8_t state_val;
    };
} _PACKED4_ fast_prov_adv_t;

typedef struct
{
    uint8_t key_refresh_flag;
    uint16_t net_key_index;
    uint8_t net_key[16];
} _PACKED4_ fast_prov_net_key_t;

typedef struct
{
    uint16_t app_key_index;
    uint8_t app_key[16];
} _PACKED4_ fast_prov_app_key_t;

typedef struct
{
    uint8_t iv_update_flag;
    uint32_t iv_index;
} _PACKED4_ fast_prov_iv_index_t;

typedef struct
{
    uint8_t mac_addr[6];
    uint16_t unicast_addr;
} _PACKED4_ fast_prov_dev_addr_t;

typedef struct
{
    uint8_t mac_addr[6];
    uint8_t dev_key[16];
} _PACKED4_ fast_prov_dev_key_t;

typedef struct
{
    uint16_t trans_id;
    uint8_t seq : 4;
    uint8_t ttl : 4;
    uint8_t msg_type;
    union
    {
        uint8_t data[1]; //!< fake data
        fast_prov_adv_t adv;
        fast_prov_net_key_t net_key;
        fast_prov_app_key_t app_key;
        fast_prov_iv_index_t iv_index;
        fast_prov_dev_addr_t dev_addr;
        fast_prov_dev_key_t dev_key;
    };
} _PACKED4_ manufacture_adv_data_fast_prov_t;

typedef struct
{
    uint16_t company_id;
    uint8_t type;
    union
    {
        uint8_t data[1]; //!< fake
        /* MANUFACTURE_ADV_DATA_TYPE_BT_ADDR */
        uint8_t bt_addr[6];
        /* MANUFACTURE_ADV_DATA_TYPE_DFU */
        manufacture_adv_data_dfu_t dfu;
        /* MANUFACTURE_ADV_DATA_TYPE_FAST_PROV */
        manufacture_adv_data_fast_prov_t fast_prov;
    };
} _PACKED4_ manufacture_adv_data_t;
/** @} */
/** @} */

END_DECLS

#endif /* _GAP_MANUFACTURE_ADV_H */
