enum { __FILE_NUM__ = 0 };

/**
************************************************************************************************************
*               Copyright(c) 2014, Realtek Semiconductor Corporation. All rights reserved.
************************************************************************************************************
* @file     device_cmd.c
* @brief    User defined Mesh test commands.
* @details  User command interfaces.
* @author
* @date     2015-03-19
* @version  v0.1
*************************************************************************************************************
*/
#include "trace.h"
#include "gap_wrapper.h"
#include "mesh_cmd.h"
#include "test_cmd.h"
#include "mesh_api.h"
#include "device_cmd.h"
#include "device_app.h"
#include "datatrans_server.h"
#include "provision_client.h"
#include "remote_provisioning.h"
#include "mem_config.h"

static user_cmd_parse_result_t user_cmd_node_reset(user_cmd_parse_value_t *pparse_value)
{
    switch (pparse_value->dw_parameter[0])
    {
    case 0:
        mesh_node_reset();
        break;
    case 1:
        mesh_node_clean();
        break;
    case 2:
        mesh_node_restore();
        break;
    default:
        break;
    }
    return USER_CMD_RESULT_OK;
}

user_cmd_parse_result_t user_cmd_prov_capa_set(user_cmd_parse_value_t *pparse_value)
{
    prov_capabilities_t prov_capabilities = {0};
    prov_capabilities.algorithm = PROV_CAP_ALGO_FIPS_P256_ELLIPTIC_CURVE;
    prov_capabilities.public_key = pparse_value->dw_parameter[0] ? PROV_CAP_PUBLIC_KEY_OOB : 0;
    prov_capabilities.static_oob = pparse_value->dw_parameter[1] ? PROV_CAP_STATIC_OOB : 0;
    prov_capabilities.output_oob_size = pparse_value->dw_parameter[2];
    prov_capabilities.output_oob_action = pparse_value->dw_parameter[3];
    prov_capabilities.input_oob_size = pparse_value->dw_parameter[4];
    prov_capabilities.input_oob_action = pparse_value->dw_parameter[5];
    if (prov_capabilities.output_oob_size > OUTPUT_OOB_SIZE_MAX ||
        prov_capabilities.input_oob_size > INPUT_OOB_SIZE_MAX)
    {
        return USER_CMD_RESULT_VALUE_OUT_OF_RANGE;
    }
    else
    {
        prov_params_set(PROV_PARAMS_CAPABILITIES, &prov_capabilities, sizeof(prov_capabilities_t));
        return USER_CMD_RESULT_OK;
    }
}

#if MESH_LPN
static user_cmd_parse_result_t user_cmd_lpn_init(user_cmd_parse_value_t *pparse_value)
{
    uint8_t fn_num = pparse_value->dw_parameter[0];
    return lpn_init(fn_num, lpn_cb) ? USER_CMD_RESULT_OK : USER_CMD_RESULT_ERROR;
}

static user_cmd_parse_result_t user_cmd_lpn_req(user_cmd_parse_value_t *pparse_value)
{
    uint8_t fn_index = pparse_value->dw_parameter[0];
    uint16_t net_key_index = pparse_value->dw_parameter[1];
    lpn_req_params_t req_params = {50, 100, {1, 0, 0}, NULL};
    if (pparse_value->dw_parameter[2])
    {
        req_params.poll_interval = pparse_value->dw_parameter[2];
    }
    if (pparse_value->dw_parameter[3])
    {
        req_params.poll_timeout = pparse_value->dw_parameter[3];
    }
    if (pparse_value->dw_parameter[4] >= 0xa && pparse_value->dw_parameter[4] <= 0xff)
    {
        mesh_node.frnd_rx_delay = pparse_value->dw_parameter[4];
    }
    if (pparse_value->para_count >= 6 && pparse_value->dw_parameter[5] <= 0xff)
    {
        mesh_node.frnd_rx_widen = pparse_value->dw_parameter[5];
    }
    return lpn_req(fn_index, net_key_index,
                   &req_params) == LPN_REQ_REASON_SUCCESS ? USER_CMD_RESULT_OK : USER_CMD_RESULT_ERROR;
}

static user_cmd_parse_result_t user_cmd_lpn_sub(user_cmd_parse_value_t *pparse_value)
{
    uint8_t fn_index = pparse_value->dw_parameter[0];
    uint16_t addr = pparse_value->dw_parameter[1];
    bool add_rm = pparse_value->dw_parameter[2];
    frnd_sub_list_add_rm(fn_index, &addr, 1, add_rm);
    return (USER_CMD_RESULT_OK);
}

static user_cmd_parse_result_t user_cmd_lpn_clear(user_cmd_parse_value_t *pparse_value)
{
    uint8_t fn_index = pparse_value->dw_parameter[0];
    lpn_clear(fn_index);
    return (USER_CMD_RESULT_OK);
}
#endif

#if F_BT_MESH_1_1_RPR_SUPPORT
static user_cmd_parse_result_t user_cmd_rmt_prov_set_prefer_bearer(user_cmd_parse_value_t
                                                                   *pparse_value)
{
    rmt_prov_set_prefer_bearer(pparse_value->dw_parameter[0]);
    return USER_CMD_RESULT_OK;
}

static user_cmd_parse_result_t user_cmd_rmt_prov_discovery(user_cmd_parse_value_t *pparse_value)
{
    prov_client_start_discovery(pparse_value->dw_parameter[0]);
    return (USER_CMD_RESULT_OK);
}

static user_cmd_parse_result_t user_cmd_rmt_prov_link_close(user_cmd_parse_value_t *pparse_value)
{
    rmt_prov_server_link_close(pparse_value->dw_parameter[0], pparse_value->dw_parameter[1]);
    return (USER_CMD_RESULT_OK);
}

static user_cmd_parse_result_t user_cmd_set_product_id(user_cmd_parse_value_t *pparse_value)
{
    uint16_t product_id = pparse_value->dw_parameter[0];
    compo_data_page0_header_t compo_data_page0_header = {COMPANY_ID, product_id, VERSION_ID};
    compo_data_page128_gen(&compo_data_page0_header);
    return USER_CMD_RESULT_OK;
}
#endif

static user_cmd_parse_result_t user_cmd_data_transmission_notify(user_cmd_parse_value_t
                                                                 *pparse_value)
{
    uint8_t conn_id = pparse_value->dw_parameter[0];
    uint8_t data_len = pparse_value->para_count - 1;
    uint8_t data[USER_CMD_MAX_PARAMETERS - 1];
    if (data_len > USER_CMD_MAX_PARAMETERS - 1)
    {
        data_len = USER_CMD_MAX_PARAMETERS - 1;
    }

    for (uint8_t i = 0; i < data_len; ++i)
    {
        data[i] = pparse_value->dw_parameter[i + 1];
    }

    datatrans_server_notify(conn_id, data, data_len);
    return USER_CMD_RESULT_OK;
}

/*----------------------------------------------------
 * command table
 * --------------------------------------------------*/
const user_cmd_table_entry_t device_cmd_table[] =
{
    // mesh common cmd
    MESH_COMMON_CMD,
    TEST_CMD,
    // device cmd
    {
        "nr",
        "nr [mode]\n\r",
        "node reset\n\r",
        user_cmd_node_reset
    },
    // prov
    {
        "pcs",
        "pcs [public key oob] [static oob] [output size] [output action] [input size] [input action]\n\r",
        "provision capability set\n\r",
        user_cmd_prov_capa_set
    },
#if MESH_LPN
    {
        "lpninit",
        "lpninit [fn_num]\n\r",
        "low power node init\n\r",
        user_cmd_lpn_init
    },
    {
        "lpnreq",
        "lpnreq [fn_index] [net_key_index] [poll int(100ms)] [poll to(100ms)] [rx delay(ms)] [rx widen(ms)]\n\r",
        "LPN request to estabish a friendship\n\r",
        user_cmd_lpn_req
    },
    {
        "lpnsub",
        "lpnsub [fn_index] [addr] [add/rm]\n\r",
        "LPN subsript list add or rm\n\r",
        user_cmd_lpn_sub
    },
    {
        "lpnclear",
        "lpnclear [fn_index]\n\r",
        "LPN clear\n\r",
        user_cmd_lpn_clear
    },
#endif
#if F_BT_MESH_1_1_RPR_SUPPORT
    {
        "rppb",
        "rppb [bearer]\n\r",
        "remote provision set prefer bearer\n\r",
        user_cmd_rmt_prov_set_prefer_bearer
    },
    {
        "rmtprovdis",
        "rmtprovdis [conn_id]\n\r",
        "remote provision discovery service\n\r",
        user_cmd_rmt_prov_discovery
    },
    {
        "rmtprovlc",
        "rmtprovlc [status] [reason]\n\r",
        "remote provision link close\n\r",
        user_cmd_rmt_prov_link_close
    },
    {
        "pids",
        "pids [product id]\n\r",
        "set product id\n\r",
        user_cmd_set_product_id
    },
#endif
    {
        "dtn",
        "dtn [conn_id] [value...]\n\r",
        "data transmission notify\n\r",
        user_cmd_data_transmission_notify
    },
    /* MUST be at the end: */
    {
        0,
        0,
        0,
        0
    }
};
