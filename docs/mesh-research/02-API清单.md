# RTL8762C BLE Mesh API 清单（阶段一）

- **基线**：`sdk/bee2_mesh_sdk_v1.1.5/`
- **证据等级**：本清单所有 API、宏、结构体均直接取自当前仓库头文件/源码，标注〔源码依据〕；凡头文件未声明、仅库内存在的接口标注〔待确认〕。**未编译、未运行，不代表已验证可用性。**
- **配套文档**：[SDK 调研报告](computer:///workspace/RTL8762C_BLE_Mesh-woemru4l/docs/mesh-research/01-SDK调研报告.md)、[已有功能清单](computer:///workspace/RTL8762C_BLE_Mesh-woemru4l/docs/mesh-research/03-已有功能清单.md)

## 1. 头文件入口与模块地图

应用层统一入口：`src/app/mesh/stack/inc/mesh_api.h`，其包含：〔源码依据〕

```c
platform_misc.h, platform_diagnose.h, platform_os.h, platform_list.h,
mesh_config.h, model_config.h,
mesh_access.h, heartbeat.h, configuration.h, gap_scheduler.h,
mesh_beacon.h, mesh_service.h, mesh_common.h, mesh_provision.h,
mesh_node.h, mesh_bearer.h, mesh_network.h, mesh_transport.h,
friendship_fn.h, friendship_lpn.h, provision_adv.h,
mesh_flash.h, private_beacon_model.h, subnet_bridge.h,
subnet_bridge_model.h, directed_forwarding.h, directed_forwarding_model.h
```

| 模块 | 主要头文件（`src/app/mesh/stack/`） | 说明 |
|---|---|---|
| 公共/生命周期 | `inc/mesh_common.h`、`common/mesh_sdk.h`、`gap/gap_scheduler.h` | 初始化/启动/重启/版本、GAP 调度 |
| 节点与模型管理 | `inc/mesh_node.h` | 节点特性/资源、Element/Model、密钥、地址、发布/订阅、RPL、IV、Composition Data |
| 访问层 | `inc/mesh_access.h` | `mesh_msg_t` 发送/接收、发送结果码 |
| 配网 | `inc/mesh_provision.h`、`inc/provision_adv.h`、`inc/provision_device.h`、`inc/provision_provisioner.h`、`inc/provision_generic.h` | 配网 PDU、能力、回调、PB-ADV/Provisioner 流程 |
| 配置模型 | `model/configuration.h` | Config Server（库内）/Config Client API 与消息结构 |
| 承载/代理/服务/Beacon | `inc/mesh_bearer.h`、`inc/mesh_network.h`、`inc/mesh_transport.h`、`inc/proxy_protocol.h`、`inc/mesh_service.h`、`inc/mesh_beacon.h` | Adv/GATT/Other/Loopback 承载、代理、服务广播、Beacon |
| 友谊/心跳 | `inc/friendship_fn.h`、`inc/friendship_lpn.h`、`inc/heartbeat.h` | Friend/LPN、Heartbeat |
| Flash | `inc/mesh_flash.h` | FTL 封装、参数存取、Flash 访问回调 |
| Mesh 1.1 | `inc/subnet_bridge.h`、`model/subnet_bridge_model.h`、`inc/directed_forwarding.h`、`model/directed_forwarding_model.h`、`model/private_beacon_model.h`、`model/blob_transfer.h`、`model/firmware_update.h`、`model/firmware_distribution.h`、`model/remote_provisioning.h` | SBR/DF/PRB/MBT/DFU/RPR |
| 模型 | `model/*.h`、`model/realtek/*.h`、`model/ali/*.h` | SIG/Realtek/Ali 模型 |
| 公共应用 | `common/*.h` | 灯控、客户端、DFU/Blob/RMT 应用封装、NLC |
| Profile | `profile/*.h` | DataTrans、AIS |

## 2. 生命周期与系统 API

来源：`inc/mesh_common.h`、`common/mesh_sdk.h`、`gap/gap_scheduler.h`。〔源码依据〕

```c
/* 版本与初始化 */
int  mesh_sdk_version(void);                 /* 打印版本并校验 SDK/Lib 兼容性 */
int  mesh_version_check(const char *sdk_ver, uint32_t gcid);
void mesh_init(void);                        /* 初始化 Mesh 协议栈 */
void mesh_start(uint8_t event_mesh, uint8_t event_app,
                void *event_queue, void *app_queue); /* 启动协议栈事件循环 */
void mesh_deinit(void);                      /* 释放资源并复位全局变量 */
void mesh_reboot(mesh_reboot_reason_t reason, uint32_t delay_ms);

/* Mesh 内部消息/定时器 */
bool mesh_inner_msg_send(mesh_inner_msg_t *pmsg);
void mesh_inner_msg_handle(uint8_t event);
void mesh_tick_timer_start(uint32_t tick_ms, tick_timeout_cb tick_cb);
void mesh_tick_timer_stop(void);
bool mesh_tick_timer_is_running(void);
void mesh_model_delay_execution_init(model_delay_execution_timeout_cb delay_cb);

/* 邻居设备信息回调 */
void device_info_cb_reg(device_info_cb_pf cb);

/* GAP Scheduler 配置（mesh_init 前调用） */
void gap_sched_cfg(void);
bool gap_sched_params_set(gap_sched_params_type_t param_type, void *pvalue, uint16_t len);
bool gap_sched_params_get(gap_sched_params_type_t param_type, void *pvalue, uint16_t len);
```

关键枚举/结构：
- `mesh_inner_msg_type_t`：包含 `MESH_REBOOT`、`MESH_BT_STATUS_UPDATE`、`MESH_GAP_SCHEDULER_TIMEOUT`、`MESH_IV_TIMEOUT`、`MESH_BEACON_TIMEOUT`、`MESH_PROVISIONING_TIMEOUT`、`MESH_PB_ADV_TIMEOUT`、`MESH_TRANS_TRX_TIMEOUT`、`MESH_HB_TIMEOUT`、`MESH_MODEL_PUB_TIMEOUT`、`MESH_TICK_TIMEOUT` 等（以及 `MESH_PRB/MBT/RPR/DF` 条件项）。〔源码依据〕
- `mesh_reboot_reason_t`：`MESH_UNKNOWN`、`MESH_PROVED`、`MESH_NODE_RESET`、`MESH_OTA`。〔源码依据〕
- `mesh_inner_msg_t`：`{ uint16_t type; uint16_t sub_type; union { uint32_t parm; void *pbuf; }; }`。〔源码依据〕
- `device_info_type_t`：`DEVICE_INFO_UDB`、`DEVICE_INFO_SNB`、`DEVICE_INFO_PROV_ADV`、`DEVICE_INFO_PROXY_ADV`；`device_info_cb_pf` 回调携带 `device_info_t *`。〔源码依据〕

## 3. 节点、密钥、地址、模型管理 API

来源：`inc/mesh_node.h`（该头文件含 123 个非 `@cond` 函数声明，完整签名见附录 A）。〔源码依据〕

### 3.1 设备与节点配置

```c
void device_uuid_set(const uint8_t dev_uuid[16]);
void mesh_node_cfg(mesh_node_features_t features, mesh_node_cfg_p pnode_cfg);
void mesh_node_cfg_update(mesh_node_features_t features, mesh_node_cfg_p pnode_cfg);
void mesh_node_cfg_check(mesh_node_features_t features, mesh_node_cfg_p pnode_cfg);
void mesh_node_clear(void);      /* 清 NVM */
void mesh_node_clean(void);      /* 清 RAM */
void mesh_node_reset(void);      /* 清 NVM + RAM */
void mesh_node_restore(void);
void mesh_node_uncheck_group_addr(bool enable);
void mesh_node_set_reprov(bool enable);
void mesh_node_set_cccd_not_check(bool enable);
void mesh_node_set_trans_seg_ack_delay(uint16_t delay_min, uint16_t delay_max);

/* Composition Data */
bool compo_data_page0_gen(compo_data_page0_header_p pcompo_data_page0_header);
bool compo_data_page1_gen(void);
bool compo_data_page128_gen(compo_data_page0_header_t *p);
bool compo_data_page128_valid(void);
bool compo_data_page128_to_page0(void);
bool compo_data_page2_entry_add(mesh_profile_identifier_t identifier,
                                mesh_profile_version_p pversion,
                                uint8_t num_element_offsets, uint8_t *pelement_offset_list,
                                uint16_t add_data_len, uint8_t *padd_data);
```

### 3.2 Element / Model

```c
bool mesh_element_create(uint16_t loc);
mesh_element_p mesh_element_get(uint8_t element_index);
mesh_element_p mesh_element_get_by_addr(uint16_t addr);

bool mesh_model_reg(uint8_t element_index, mesh_model_info_p pmodel_info);
void mesh_model_bind_one(mesh_model_info_t *pmodel_info, uint16_t app_key_index, bool bind);
void mesh_model_bind_all(mesh_model_info_t *pmodel_info, bool bind);
void mesh_model_bind(bool bind);
#define mesh_model_bind_all_key() mesh_model_bind(true)
uint16_t mesh_model_bind_dump(mesh_model_info_t *pmodel_info, uint16_t app_key_index_g[],
                              uint16_t max_count);
int mesh_model_get_available_key(mesh_model_info_p pmodel_info);

bool mesh_model_sub(mesh_model_p pmodel, uint16_t addr);
bool mesh_model_unsub(mesh_model_p pmodel, uint16_t addr);
uint8_t mesh_model_sub_all(uint16_t addr);
bool mesh_model_sub_check(mesh_model_p pmodel, uint16_t addr);
uint16_t mesh_model_sub_dump(mesh_model_p pmodel, uint16_t addr[], uint16_t max_count);
void mesh_model_sub_load(mesh_model_p pmodel, uint16_t addr[], uint16_t num);
void mesh_model_sub_clear(mesh_model_p pmodel);

void mesh_model_pub_start(mesh_model_p pmodel);
uint32_t mesh_model_pub_period_get(mesh_model_p pmodel);
void mesh_model_pub_params_set(mesh_model_t *pmodel, mesh_model_pub_params_t pub_params);
mesh_model_pub_params_t mesh_model_pub_params_get(const mesh_model_t *pmodel);
bool mesh_model_pub_check(mesh_model_info_p pmodel_info);

mesh_model_p mesh_model_get(uint8_t element_index, uint8_t model_index);
mesh_model_p mesh_model_get_by_model_id(mesh_element_p pelement, uint32_t model_id);
mesh_model_p mesh_model_get_by_num(uint8_t model_num);
mesh_model_info_p mesh_model_info_get_by_model_id(uint8_t element_index, uint32_t model_id);
uint8_t mesh_model_get_index(mesh_model_p pmodel_in);
uint8_t mesh_model_num(void);

void mesh_msg_cfg(mesh_msg_t *pmsg);
```

### 3.3 密钥、地址、序列号、IV、RPL

```c
/* Device Key */
void dev_key_set(uint16_t dev_key_index, uint16_t unicast_addr, uint8_t element_num, uint8_t *pdev_key);
void dev_key_get(uint16_t dev_key_index, uint8_t *pdev_key);
int  dev_key_get_available_idx(void);
int  dev_key_find(uint16_t unicast_addr);
int  dev_key_add(uint16_t unicast_addr, uint8_t element_num, uint8_t *pdev_key);
void dev_key_delete(uint16_t dev_key_index);

/* NetKey / AppKey / Virtual Address */
uint16_t net_key_add(uint16_t net_key_index_g, const uint8_t net_key[16]);
bool net_key_update(uint16_t net_key_index, uint16_t net_key_index_g, const uint8_t net_key[16]);
void net_key_delete(uint16_t net_key_index);
bool net_key_refresh(uint16_t net_key_index);
uint16_t net_key_dump(uint16_t net_key_indexes[]);
uint16_t net_key_valid_num(void);
uint16_t net_key_available(void);
uint16_t app_key_add(uint16_t net_key_index, uint16_t app_key_index_g, const uint8_t app_key[16]);
bool app_key_update(uint16_t app_key_index, uint16_t net_key_index, uint16_t app_key_index_g,
                    const uint8_t app_key[16]);
void app_key_delete(uint16_t app_key_index);
bool app_key_refresh(uint16_t app_key_index);
uint16_t app_key_dump(uint16_t net_key_index, uint16_t app_key_index_g[]);
void mesh_key_refresh(uint8_t key_refresh, uint16_t net_key_index);
uint16_t vir_addr_add(const uint8_t label_uuid[16]);
uint16_t vir_addr_get_index(const uint8_t label_uuid[16]);
uint16_t vir_addr_get(uint16_t va_index);
bool vir_addr_available(void);
void vir_addr_delete(uint16_t va_index);

/* 地址分类/范围工具 */
mesh_addr_type_t mesh_addr_type_classify(uint16_t addr);
bool unicast_addr_range_valid(bool access, mesh_addr_range_t addr_range);
bool unicast_addr_range_overlap(bool access, mesh_addr_range_t r1, mesh_addr_range_t r2);
bool unicast_addr_range_contain(bool access, mesh_addr_range_t r1, mesh_addr_range_t r2);
mesh_addr_range_t unicast_addr_range_transform(bool access, uint16_t unicast_addr, uint8_t element_num);

/* 序列号 / IV / RPL / Attention */
void mesh_seq_set(uint32_t seq);
void mesh_seq_clear(void);
uint32_t mesh_seq_use(void);
void iv_index_cb_reg(iv_index_cb_pf p_function);
uint32_t iv_index_get(void);
void iv_index_set(uint32_t iv_index);
void iv_index_update(uint32_t iv_index, bool iv_update_flag);
uint32_t iv_index_update_try(uint32_t iv_index, bool iv_update_flag);
void iv_index_transit_to_iv_update(void);
void iv_index_transit_to_normal(void);
void rpl_clear(void);
void rpl_clear_per_loop(uint8_t rpl_loop);
void rpl_set_seq(uint16_t src, uint32_t seq, uint8_t rpl_loop);
void rpl_cb_reg(rpl_cb_t cb);
void attn_timer_set(uint32_t interval_ms, mesh_attn_cb_pf attn_cb);
uint8_t attn_timer_get(uint8_t element_index);
void attn_timer_start(uint8_t element_index, uint8_t second);
void attn_timer_stop(void);
```

### 3.4 关键结构体/枚举（`mesh_node.h`）

**`mesh_node_features_t`**（`mesh_node.h:88-121`）〔源码依据〕

| 字段 | 位宽/类型 | 含义 |
|---|---|---|
| `used` | 1 bit | Flash 使用标志 |
| `role` | 1 bit | `0`: node，`1`: provisioner（`mesh_role_t`） |
| `relay` / `proxy` / `fn` / `lpn` / `prov` | 各 2 bit | 0=支持但关闭，1=支持并开启，2=不支持 |
| `udb` / `snb` / `bg_scan` | 各 1 bit | `udb`: 初始启动 UDB；`snb`: SNB 状态可由 Config Beacon Set 修改；`bg_scan`: 初始启动后台扫描 |
| `cfg_model_use_app_key` | 1 bit | 配置模型使用 AppKey（非规范行为） |
| `flash` / `flash_rpl` | 各 1 bit | Flash 存储 / RPL 级联存储 |
| `prb` / `private_proxy` | 1 bit / 2 bit | Private Beacon / Mesh Private Proxy |
| `sbr` | 1 bit | Subnet Bridge |
| `df` | 1 bit | Directed Forwarding |
| `rfu` | 9 bit | 保留 |

**`mesh_node_cfg_t`**（`mesh_node.h:57-86`）：`dev_key_num`、`net_key_num`、`master_key_num`（≤ `net_key_num`）、`app_key_num`、`vir_addr_num`、`rpl_num`、`sub_addr_num`（每模型订阅地址数）、`proxy_num`（当前仅支持最多 1 个）；周期参数 `udb_interval/snb_interval/prov_interval/proxy_interval/identity_interval`（单位 100 ms，0=栈默认）；条件字段 `prb_interval`、`prb_random_update_interval`、`bridging_table_size`、`dependent_addr_size`、`df_fixed_path_size`。〔源码依据〕

**`mesh_model_info_t`**（`mesh_node.h:220-249`）：应用提供 `model_id`、`model_receive`、`model_send_cb`、`model_pub_cb`、`model_data_cb`（`MESH_MODEL_ENABLE_DEINIT` 时还有 `model_deinit`）、`pmodel_bound`、扩展信息字段；协议栈回填 `element_index`、`model_index`、`pelement`、`pmodel`、`pargs`。模型 ID 编码规则：`MESH_IS_SIG_MODEL(model_id)` 定义为 `((model_id) & 0xffff) == 0xffff`，`MESH_IS_VENDOR_MODEL` 为低 16 位不等于 `0xffff`（实际 SIG 模型如 `0x1000FFFF`）。注意 `mesh_model_info_t.model_id` 的字段注释写“>=0xffff0000 为 SIG 模型”，与宏及实际 ID 不一致，应以宏和 Demo 实际值为准。〔源码依据 + 待确认〕

**`mesh_msg_t`**（`mesh_node.h:474-508`）：发送/接收核心结构，含 `pmodel_info`、`pbuffer/msg_offset/msg_len`、`access_opcode`、`src/dst/seq/iv_index`、`ttl/ctl/aid/akf/seg/trans_opcode/szmic/net_key_loop/frnd_flag/rfu`、`trans_mic[8]`、`app_key_index/net_key_index`、`rssi`、`net_trans_count/net_trans_steps`、`delay_time`、`bearer_field`、`link`、`net_key_type`、条件 `df_tag`。〔源码依据〕

**`mesh_model_pub_params_t`**（`mesh_node.h:251-262`）：`pub_addr`、`pub_key_info`、`pub_ttl`、`pub_period`、`pub_retrans_info`、条件 `pub_policy`。〔源码依据〕

**`mesh_node_t`**（全局变量 `extern mesh_node_t mesh_node;`，`mesh_node.h:510-680`）：运行时节点状态，包含密钥列表指针/数量、`seq/seq_siv/iv_index`、`ttl`、`dev_uuid`、`node_state`、`features`、广播周期参数、`unicast_addr`、Element 队列、`model_num`、Composition Data 页指针、Attention、承载/网络/传输/友谊/Beacon/平台参数、Flash offset/size、IV/URI/承载标志、SBR/DF 参数。应用可直接读写部分字段（Demo 中常见：`mesh_node.node_state`、`unicast_addr`、`net_trans_count`、`relay_retrans_count`、`trans_retrans_count`、`relay_parallel_max`）。〔源码依据〕

## 4. 消息发送与访问层 API

来源：`inc/mesh_access.h`、`inc/mesh_node.h`。〔源码依据〕

```c
mesh_msg_send_cause_t access_cfg(mesh_msg_p pmesh_msg);
mesh_msg_send_cause_t access_send(mesh_msg_p pmesh_msg);
void access_dispatch(mesh_msg_p pmesh_msg);
void access_set_dispatch_preprocess(dispatch_preprocess_t process);
```

- 最大 Access PDU：`ACCESS_PAYLOAD_MAX_SIZE = 380` 字节；非分片最大 11 字节（含 opcode）；分片 1/2/3 段上限 8/20/32 字节。〔源码依据〕
- `mesh_msg_send_cause_t`（同步返回）：`MESH_MSG_SEND_CAUSE_SUCCESS`、`..._INVALID_ACCESS_OPCODE`、`..._INVALID_ELEMENT`、`..._INVALID_MODEL`、`..._NODE_UNPROVISIONED`、`..._INVALID_SRC`、`..._INVALID_DST`、`..._PAYLOAD_SIZE_EXCEED`、`..._PAYLOAD_SIZE_EXCEED1`、`..._INVALID_VIR_ADDR`、`..._INVALID_APP_KEY_INDEX`、`..._INVALID_APP_KEY_STATE`、`..._APP_KEY_NOT_BOUND_TO_MODEL`、`..._INVALID_NET_KEY_INDEX`、`..._INVALID_NET_KEY_STATE`、`..._NO_BUFFER_AVAILABLE`、`..._NO_MEMORY`、`..._TRANS_TX_BUSY`、`..._INVALID_ACCESS_PARAMETER`（完整前缀均为 `MESH_MSG_SEND_CAUSE_`）。〔源码依据〕
- `mesh_msg_send_stat_t`（异步 `model_send_cb`）：`MESH_MSG_SEND_STAT_FAIL`、`..._SENT`、`..._ACKED`、`..._ACKED_CANCEL`、`..._ACKED_OBO`、`..._ACKED_OBO_CANCEL`、`..._TIMEOUT`、`..._CANCEL`（完整前缀均为 `MESH_MSG_SEND_STAT_`）。〔源码依据〕
- 模型发送通常使用各模型头文件提供的 `*_publish()` / `*_get()` / `*_set()`，内部构造消息并调用 `access_send()`；也可应用自行填充 `mesh_msg_t` 后调用 `access_send()`。〔源码依据〕

## 5. Provisioning API

来源：`inc/mesh_provision.h`、`inc/provision_adv.h`、`inc/provision_device.h`、`inc/provision_provisioner.h`。〔源码依据〕

### 5.1 通用参数与回调

```c
bool prov_ctx_set_cnt(uint8_t cnt);
void prov_ctx_set_def(prov_bearer_t bearer);
bool prov_params_get(prov_params_t params, void *pvalue, uint8_t len);
bool prov_params_set(prov_params_t params, void *pvalue, uint8_t len);
bool prov_auth_value_set(uint8_t *pvalue, uint8_t len);
bool prov_auth_value_change(uint8_t *pvalue, uint8_t len);
bool prov_auth_random_set(uint8_t random[]);
prov_auth_value_type_t prov_auth_value_type_get(prov_start_t *pprov_start);
bool prov_disconnect(pb_adv_link_close_reason_t reason);
bool prov_disconnect_by_ctx(prov_ctx_p pprov_ctx, pb_adv_link_close_reason_t reason);
bool prov_send(prov_ctx_p pprov_ctx, uint8_t *pdata, uint16_t len);
```

- `prov_params_t`：`PROV_PARAMS_CAPABILITIES`、`PROV_PARAMS_OOB_INFO`、`PROV_PARAMS_CALLBACK_FUN`、`PROV_PARAMS_PUBLIC_KEY`、`PROV_PARAMS_PRIVATE_KEY`。〔源码依据〕
- `prov_cb_pf`：`bool (*)(prov_cb_type_t cb_type, prov_cb_data_t cb_data)`；`prov_cb_type_t`：`PB_ADV_LINK_STATE`、`UNPROV`、`START`、`PATH_CHOOSE`、`PUBLIC_KEY`、`AUTH_DATA`、`RANDOM`、`COMPLETE`、`FAIL`、`PROV`（`MESH_PROV_WO_AUTH_VALUE` 时另有 `CONF_CHECK`）。〔源码依据〕
- `prov_capabilities_t`：`element_num`、`algorithm`、`public_key`、`static_oob`、`output_oob_size`、`output_oob_action`、`input_oob_size`、`input_oob_action`（packed 4）。〔源码依据〕
- `prov_cap_algorithm_t`：`PROV_CAP_ALGO_FIPS_P256_ELLIPTIC_CURVE`；`MESH_EPA` 时增加 `PROV_CAP_ALGO_BTM_ECDH_P256_HMAC_SHA256_AES_CCM`。〔源码依据〕
- `prov_start_t`：`algorithm`、`public_key`、`auth_method`、`auth_action`、`auth_size`；认证方法：No OOB / Static OOB / Output OOB / Input OOB。〔源码依据〕
- `prov_pdu_type_t`：`PROV_INVITE`、`PROV_CAPABILITIES`、`PROV_START`、`PROV_PUBLIC_KEY`、`PROV_INPUT_COMPLETE`、`PROV_CONFIRMATION`、`PROV_RANDOM`、`PROV_DATA`、`PROV_COMPLETE`、`PROV_FAILED`（`MESH_UNPROVISIONING_SUPPORT` 时增加 `UNPROV_CMD`/`UNPROV_COMPLETE`，默认关闭）。〔源码依据〕

### 5.2 Provisioner / PB-ADV / Device 接口

- 头文件 `provision_provisioner.h`（14 个非 `@cond` 函数）、`provision_device.h`（7 个）、`provision_adv.h`（2 个）、`provision_generic.h` 提供配网器邀请/分配地址/路径选择、设备端配网流程与 PB-ADV 链路操作；完整签名见附录 A。〔源码依据〕
- Demo 使用示例：
  - PB-ADV 配网：`pb_adv_link_open()` → 配网交互 → `prov_invite()` / `prov_assign()` / `prov_path_choose()`；`mesh_provisioner` 的 `prov_cb` 中处理 `PROV_CB_TYPE_COMPLETE` 后调用 `prov_disconnect()`。〔源码依据：`provisioner_app.c`、`provisioner_cmd.c`〕
  - PB-GATT 配网：Provisioner 侧通过 `prov_client_add()`/`proxy_client_add()` 发现服务、写 CCCD、分配代理上下文后走配网流程。〔源码依据：`provisioner/main.c`、`provisioner_app.c`〕

## 6. Configuration API

来源：`model/configuration.h`、`model/configuration_client.c`。〔源码依据〕

### 6.1 Server（库内实现）

```c
bool cfg_server_reg(void);                 /* 注释：由协议栈自身调用 */
bool cfg_server_receive(mesh_msg_p pmesh_msg);
void cfg_server_resp_with_seg_msg(bool seg);
void cfg_server_set_net_trans(uint8_t count, uint8_t steps);
extern mesh_model_info_t cfg_server;       /* 应用可挂接 model_receive 做 peek */
```

### 6.2 Client API（源码实现，provisioner 使用）

```c
bool cfg_client_reg(void);
bool cfg_client_key_set(uint16_t key_index);

/* 查询/设置类（均返回 mesh_msg_send_cause_t，首个参数为 dst） */
cfg_compo_data_get, cfg_beacon_get/set, cfg_default_ttl_get/set,
cfg_proxy_get/set, cfg_relay_get/set, cfg_net_transmit_get/set,
cfg_model_pub_get/set/va_set, cfg_model_sub_add/delete/delete_all/overwrite,
cfg_model_sub_va_add/va_delete/va_overwrite,
cfg_net_key_add/update/delete/get, cfg_app_key_add/update/delete/get,
cfg_model_app_bind/unbind/get, cfg_node_reset,
cfg_frnd_get/set, cfg_lpn_poll_timeout_get,
cfg_key_refresh_phase_get/set,
cfg_hb_pub_get/set, cfg_hb_sub_get/set,
cfg_sig_model_sub_get, cfg_vendor_model_sub_get,
cfg_sig_model_app_get, cfg_vendor_model_app_get,
cfg_node_identity_get/set
```

> 说明：上表省略了各函数完整参数；完整签名见附录 A（由头文件自动提取）。配置消息 opcode 覆盖 0x00~0x804E 区间（见 `configuration.h`），对应 Mesh 配置模型标准消息及私有扩展（如 `cfg_server_resp_with_seg_msg`、`MESH_CONFIGURATION_MODEL_USE_APP_KEY`）。〔源码依据〕

### 6.3 配置模型关键消息结构

- `cfg_model_pub_set_t`、`cfg_model_pub_va_set_t`、`cfg_model_sub_add_t`、`cfg_model_sub_va_add_t`、`cfg_model_sub_delete_all_t`、`cfg_model_sub_overwrite_t`、`cfg_net_key_add_t`、`cfg_app_key_add_t`、`cfg_node_identity_set_t` 等均在 `configuration.h` 中定义（`_PACKED4_`）。〔源码依据〕
- 通用发布参数：`pub_key_info_t`、`pub_period_t`、`pub_retrans_info_t`（`configuration.h:247-259`）。〔源码依据〕

## 7. Friendship / LPN / Heartbeat API

来源：`inc/friendship_fn.h`、`inc/friendship_lpn.h`、`inc/heartbeat.h`。〔源码依据〕

```c
/* Friend */
bool fn_init(uint8_t lpn_num, fn_params_t *pfn_params, pf_fn_cb_t pf_fn_cb);
void fn_deinit(void);
void fn_clear(void);

/* LPN */
bool lpn_init(uint8_t fn_num, pf_lpn_cb_t pf_lpn_cb);
void lpn_deinit(void);
bool lpn_clear(uint8_t fn_index);
bool lpn_set_frnd_offer(uint8_t fn_index, uint16_t net_key_index, uint16_t fn_addr, ...);
uint16_t lpn_get_counter(uint8_t fn_index);
bool lpn_set_counter(uint8_t fn_index, uint16_t lpn_counter);
bool lpn_poll(uint8_t fn_index, uint32_t poll_interval);
void frnd_sub_list_add_rm(uint8_t fn_index, uint16_t addr[], uint8_t addr_num, bool add_rm);

/* Heartbeat */
bool hb_init(hb_data_cb pcb);
void hb_run(void);
void hb_clear(void);
void hb_deinit(void);
void hb_timer_start(uint8_t timer);
void hb_timer_stop(uint8_t timer);
bool hb_receive_filter(uint16_t src, uint16_t dst);
bool hb_handle_msg(mesh_msg_p pmesh_msg);
void hb_msg_send(hb_trigger_type_t type);
void hb_handle_timeout(uint8_t timer);
void hb_publication_set(hb_pub_t pub);
void hb_subscription_set(hb_sub_t sub);
void hb_subscription_uncheck_src(bool enable);
uint8_t hb_log2_greater(uint16_t value);
uint8_t hb_log2_less(uint16_t value);
uint16_t hb_exp2(uint8_t log_value);
```

> 注：文档 V1.7 中 `fn_init` 第二参数为 `uint8_t queue_size`，源码已改为 `fn_params_t *pfn_params`，以源码为准。〔文档依据 + 源码依据〕

## 8. Bearer / Proxy / Service / Beacon / Flash API

### 8.1 Bearer（`inc/mesh_bearer.h`）

```c
void bearer_other_reg(pf_bearer_other_send_t send);
void bearer_other_receive(bearer_pkt_type_t pkt_type, uint8_t *pbuffer, uint16_t len);
void bearer_loopback_receive(uint8_t *pbuffer, uint16_t len);
void bearer_adv_receive(gap_sched_adv_report_type_t adv_report_type, uint8_t bt_addr[6],
                        uint8_t addr_type, int8_t rssi, uint8_t *pbuffer, uint16_t len);
bool bearer_adv_get(void);
void bearer_adv_set(bool on_off);
bool bearer_support_check(bearer_field_t bearer);
void bearer_send(bearer_pkt_type_t pkt_type, uint8_t *pbuffer, uint16_t data_len);
void bearer_send_mesh_msg(bearer_mesh_pkt_type_t pkt_type, mesh_msg_p pmesh_msg);
void bearer_init(void);
```

- `bearer_type_t`：`ADV`、`GATT`、`OTHER`、`LOOPBACK`；`bearer_field_t` 位图：`ADV=BIT0`、`GATT=BIT1`、`OTHER=BIT14`、`LOOPBACK=BIT15`、`ALL=0xFFFF`。〔源码依据〕

### 8.2 Proxy / Service / Beacon

- `inc/proxy_protocol.h`（8 个非 `@cond` 函数）、`inc/mesh_service.h`（3 个）、`inc/mesh_beacon.h`（15 个）提供代理连接/过滤/发送、Mesh 服务广播配置与 Beacon 配置；完整签名见附录 A。〔源码依据〕
- `mesh_service.h` 中 GATT 数量宏由 `MESH_PROVISIONER`/特性决定（如 `MESH_GATT_SERVER_COUNT`、`MESH_GATT_CLIENT_COUNT`），Demo 在 `app_le_profile_init()` 中以 `server_init(MESH_GATT_SERVER_COUNT + 0)`、`client_init(MESH_GATT_CLIENT_COUNT + 2)` 初始化。〔源码依据〕

### 8.3 Flash（`inc/mesh_flash.h`）

```c
#define mesh_flash_save(pdata, size, offset)  ftl_save(pdata, offset, size)
#define mesh_flash_load(pdata, size, offset)  ftl_load(pdata, offset, size)

#if MESH_SUPPORT_FLASH_ACCESS_CB
typedef void (*mesh_flash_access_cb_t)(flash_params_type_t param_type, void *param,
                                       bool store, uint8_t *value, uint8_t value_len);
void mesh_flash_reg_access_cb(mesh_flash_access_cb_t cb);
#endif
mesh_node_state_t mesh_flash_restore_node_state(void);
#define mesh_node_state_restore mesh_flash_restore_node_state
/* 以下在 ///@cond 区块中，头文件仍声明 */
void mesh_flash_store(flash_params_type_t param_type, void *param);
void mesh_flash_store_all(void);
void mesh_flash_restore(void);
void mesh_flash_clear(void);
bool mesh_flash_restore_msg_id(uint16_t *unicast_addr, uint32_t *iv_index, uint32_t *seq,
                               bool *iv_update_flag);
bool mesh_flash_restore_net_key(uint16_t net_key_index, uint16_t *net_key_index_g,
                                uint8_t key[MESH_COMMON_KEY_SIZE]);
bool mesh_flash_restore_signature(uint32_t *signature);
uint32_t mesh_flash_sign(void);
uint32_t mesh_flash_total_size(void);
```

- `flash_params_type_t` 枚举涵盖：节点信息、IV Index/Flag、SEQ、TTL、Features、网络发送参数、HB 参数、DevKey、NetKey、AppKey、虚拟地址、RPL 及其条目/SEQ、模型发布参数、AppKey 绑定、订阅地址、SBR 桥接表、DF 各类参数（19~30）。〔源码依据〕
- 注意：`mesh_flash.h` 中 `MESH_DEV_KEY_NUM_MAX` 等宏被注释为 “fake num”，且默认值（如 DevKey 1/3）与 Demo 实际 `node_cfg`（2/35）不一致；**不应把这些宏当作真实上限**，以 `mesh_node_cfg_t` 为准。〔源码依据 + 待确认〕

## 9. Mesh 1.1 相关 API

### 9.1 Private Beacon（`model/private_beacon_model.h`）

```c
bool private_beacon_server_reg(void);
bool private_beacon_client_reg(uint8_t element_index);
mesh_msg_send_cause_t private_beacon_get(uint16_t dst, uint16_t net_key_index);
mesh_msg_send_cause_t private_beacon_set(uint16_t dst, uint16_t net_key_index,
                                         uint8_t private_beacon, bool has_random_update,
                                         uint8_t random_update_interval_steps);
mesh_msg_send_cause_t private_gatt_proxy_get/set(...);
mesh_msg_send_cause_t private_node_identity_get/set(...);
```

Model ID：Server `0x000AFFFF`，Client `0x000BFFFF`；opcode `0x8060~0x8068`。〔源码依据〕

### 9.2 Subnet Bridge（`inc/subnet_bridge.h`、`model/subnet_bridge_model.h`）

```c
/* 核心 */
bool subnet_bridge_init(uint16_t bridging_table_size);
void subnet_bridge_deinit(void);
bool subnet_bridge_table_set(uint16_t index, uint8_t directions, uint16_t net_key_index1_g, ...);
void subnet_bridge_table_remove_by_index(uint16_t index);
void subnet_bridge_table_clean(void);
void subnet_bridge_table_clear(void);

/* 模型 */
bool subnet_bridge_server_reg(uint8_t element_index);
bool subnet_bridge_client_reg(uint8_t element_index);
mesh_msg_send_cause_t subnet_bridge_get/set(...);
mesh_msg_send_cause_t bridging_table_add/remove(...);
mesh_msg_send_cause_t bridged_subnets_get(...);
mesh_msg_send_cause_t bridging_table_get(...);
mesh_msg_send_cause_t bridging_table_size_get(...);
```

Model ID：Server `0x0008FFFF`，Client `0x0009FFFF`。〔源码依据〕

### 9.3 Directed Forwarding（`inc/directed_forwarding.h`、`model/directed_forwarding_model.h`）

- 核心：`df_cb_reg()`、`df_control_set()`、`df_path_metric_set()`、`df_discovery_table_cap_set()`、`df_wanted_lanes_get/set()`、`df_two_way_path_get/set()`、`df_unicast_echo_interval_get()`、`df_multicast_echo_interval_get()`、`df_path_echo_interval_set()`、`df_table_update_id_get()`、`df_path_dependents_update()`、`df_path_solicitation()`、`df_path_monitor_test_mode_trigger()`；`pf_df_cb_t` 回调。〔源码依据〕
- 模型：`directed_forwarding_server_reg()`、`directed_forwarding_client_reg()` 及 30+ 配置/查询消息 API（`directed_control_get/set`、`path_metric_get/set`、`forwarding_table_*`、`wanted_lanes_*`、`two_way_path_*`、`path_echo_interval_*`、`directed_network_transmit_*`、`directed_relay_retransmit_*`、`rssi_threshold_*`、`directed_paths_get`、`directed_publish_policy_*`、`path_discovery_timing_control_*` 等）。〔源码依据〕
- Model ID：Server `0x0006FFFF`，Client `0x0007FFFF`。〔源码依据〕

### 9.4 Blob Transfer（`model/blob_transfer.h`）

- `blob_transfer_server_reg(uint8_t element_index, model_data_cb_pf model_data_cb)`（服务端实现在库内）；客户端源码 `model/blob_transfer_client.c`；提供 `blob_transfer_client_reg` 及 BLOB Transfer 状态机 API（完整签名见附录 A）。〔源码依据〕
- Model ID：Server `0x1400FFFF`，Client `0x1401FFFF`；应用封装 `common/blob_client_app.h/.c`（受 `F_BT_MESH_1_1_MBT_SUPPORT` 控制）。〔源码依据〕

### 9.5 Firmware Update / Distribution（`model/firmware_update.h`、`model/firmware_distribution.h`）

- Firmware Update：`fw_update_server_reg()`、`fw_update_client_reg()`、固件信息/上传/状态查询 API；源码有 `firmware_update_server.c`、`firmware_update_client.c`。
- Firmware Distribution：`fw_dist_server_reg()`（服务端在库内）、`fw_dist_client_reg()`（源码 `firmware_distribution_client.c`）及分发/上传/状态 API。
- 应用封装：`common/dfu_updater_app.c/.h`、`dfu_initiator_app.c/.h`、`dfu_distributor_app.c/.h`（受 `F_BT_MESH_1_1_DFU_SUPPORT` 控制）。
- Model ID：FW Update Server `0x1402FFFF`、Client `0x1403FFFF`；FW Dist Server `0x1404FFFF`、Client `0x1405FFFF`。〔源码依据〕

### 9.6 Remote Provisioning（`model/remote_provisioning.h`）

- 服务端：`rmt_prov_server_reg()`、`rmt_prov_server_set_cb()`、`rmt_prov_server_set_capabilities()`、`rmt_prov_scan_report()`、`rmt_prov_extended_scan_report()`、`rmt_prov_server_handle_udb/prov/conn_state_change/mtu_info()`、`rmt_prov_server_link_close()`、`rmt_prov_server_net_key_delete()`、`rmt_prov_node_reset()`、`prov_init_rmt()`、`rmt_prov_set_prefer_bearer()` 等。
- 客户端：`rmt_prov_client_reg()`、`rmt_prov_client_scan_caps_get/get/scan_start/scan_stop/extended_scan_start`、`rmt_prov_client_link_get/link_open_prov/link_open_dkri/link_close`、`rmt_prov_client_pdu_send`、`rmt_prov_client_link_active`、`rmt_prov_client_refresh_dev_key/node_addr/compo_data`。
- 应用封装：`common/rmt_prov_client_app.c/.h`（`rmt_prov_client_init()`，受 `F_BT_MESH_1_1_RPR_SUPPORT` 控制）。
- Model ID：Server `0x0004FFFF`，Client `0x0005FFFF`。〔源码依据〕

## 10. 模型与 Model ID 总表

来源：`stack/model/*.h`、`model/realtek/*.h`、`model/ali/*.h`；共 79 个 Model ID 定义。〔源码依据〕

| Model ID | 宏名 | 类型/归属 |
|---|---|---|
| `0x0000005D` | `MESH_MODEL_PING_CONTROL` | Realtek 私有 |
| `0x000001A8` | `MESH_MODEL_ALI_VENDOR_SERVER` | Ali 私有 Server |
| `0x0000FFFF` | `MESH_MODEL_CFG_SERVER` | SIG Configuration Server |
| `0x0001005D` | `MESH_MODEL_LIGHT_CWRGB_SERVER` | Realtek 私有 Server |
| `0x000101A8` | `MESH_MODEL_ALI_VENDOR_CLIENT` | Ali 私有 Client |
| `0x0001FFFF` | `MESH_MODEL_CFG_CLIENT` | SIG Configuration Client |
| `0x0002005D` | `MESH_MODEL_LIGHT_CWRGB_CLIENT` | Realtek 私有 Client |
| `0x0002FFFF` | `MESH_MODEL_HEALTH_SERVER` | SIG Health Server |
| `0x0003005D` | `MESH_MODEL_TP_CONTROL` | Realtek 私有 |
| `0x0003FFFF` | `MESH_MODEL_HEALTH_CLIENT` | SIG Health Client |
| `0x0004005D` | `MESH_MODEL_DATATRANS_SERVER` | Realtek 私有 Server |
| `0x0004FFFF` | `MESH_MODEL_RMT_PROV_SERVER` | Mesh 1.1 RPR Server |
| `0x0005005D` | `MESH_MODEL_DATATRANS_CLIENT` | Realtek 私有 Client |
| `0x0005FFFF` | `MESH_MODEL_RMT_PROV_CLIENT` | Mesh 1.1 RPR Client |
| `0x0006FFFF` | `MESH_MODEL_DIRECTED_FORWARDING_SERVER` | Mesh 1.1 DF Server |
| `0x0007FFFF` | `MESH_MODEL_DIRECTED_FORWARDING_CLIENT` | Mesh 1.1 DF Client |
| `0x0008FFFF` | `MESH_MODEL_SUBNET_BRIDGE_SERVER` | Mesh 1.1 SBR Server |
| `0x0009FFFF` | `MESH_MODEL_SUBNET_BRIDGE_CLIENT` | Mesh 1.1 SBR Client |
| `0x000AFFFF` | `MESH_MODEL_PRIVATE_BEACON_SERVER` | Mesh 1.1 PRB Server |
| `0x000BFFFF` | `MESH_MODEL_PRIVATE_BEACON_CLIENT` | Mesh 1.1 PRB Client |
| `0x0010005D` | `MESH_MODEL_SWITCH` | Realtek 私有 |
| `0x1000FFFF` | `MESH_MODEL_GENERIC_ON_OFF_SERVER` | SIG Generic |
| `0x1001FFFF` | `MESH_MODEL_GENERIC_ON_OFF_CLIENT` | SIG Generic |
| `0x1002FFFF` | `MESH_MODEL_GENERIC_LEVEL_SERVER` | SIG Generic |
| `0x1003FFFF` | `MESH_MODEL_GENERIC_LEVEL_CLIENT` | SIG Generic |
| `0x1004FFFF` | `MESH_MODEL_GENERIC_DEFAULT_TRANSITION_TIME_SERVER` | SIG Generic |
| `0x1005FFFF` | `MESH_MODEL_GENERIC_DEFAULT_TRANSITION_TIME_CLIENT` | SIG Generic |
| `0x1006FFFF` | `MESH_MODEL_GENERIC_POWER_ON_OFF_SERVER` | SIG Generic |
| `0x1007FFFF` | `MESH_MODEL_GENERIC_POWER_ON_OFF_SETUP_SERVER` | SIG Generic |
| `0x1008FFFF` | `MESH_MODEL_GENERIC_POWER_ON_OFF_CLIENT` | SIG Generic |
| `0x1009FFFF` | `MESH_MODEL_GENERIC_POWER_LEVEL_SERVER` | SIG Generic |
| `0x100AFFFF` | `MESH_MODEL_GENERIC_POWER_LEVEL_SETUP_SERVER` | SIG Generic |
| `0x100BFFFF` | `MESH_MODEL_GENERIC_POWER_LEVEL_CLIENT` | SIG Generic |
| `0x100CFFFF` | `MESH_MODEL_GENERIC_BATTERY_SERVER` | SIG Generic |
| `0x100DFFFF` | `MESH_MODEL_GENERIC_BATTERY_CLIENT` | SIG Generic |
| `0x100EFFFF` | `MESH_MODEL_GENERIC_LOCATION_SERVER` | SIG Generic |
| `0x100FFFFF` | `MESH_MODEL_GENERIC_LOCATION_SETUP_SERVER` | SIG Generic |
| `0x1010FFFF` | `MESH_MODEL_GENERIC_LOCATION_CLIENT` | SIG Generic |
| `0x1011FFFF` | `MESH_MODEL_GENERIC_ADMIN_PROPERTY_SERVER` | SIG Generic Property |
| `0x1012FFFF` | `MESH_MODEL_GENERIC_MANUFACTURER_PROPERTY_SERVER` | SIG Generic Property |
| `0x1013FFFF` | `MESH_MODEL_GENERIC_USER_PROPERTY_SERVER` | SIG Generic Property |
| `0x1014FFFF` | `MESH_MODEL_GENERIC_CLIENT_PROPERTY_SERVER` | SIG Generic Property |
| `0x1015FFFF` | `MESH_MODEL_GENERIC_PROPERTY_CLIENT` | SIG Generic Property |
| `0x1100FFFF` | `MESH_MODEL_SENSOR_SERVER` | SIG Sensor |
| `0x1101FFFF` | `MESH_MODEL_SENSOR_SETUP_SERVER` | SIG Sensor |
| `0x1102FFFF` | `MESH_MODEL_SENSOR_CLIENT` | SIG Sensor |
| `0x1200FFFF` | `MESH_MODEL_TIME_SERVER` | SIG Time |
| `0x1201FFFF` | `MESH_MODEL_TIME_SETUP_SERVER` | SIG Time |
| `0x1202FFFF` | `MESH_MODEL_TIME_CLIENT` | SIG Time |
| `0x1203FFFF` | `MESH_MODEL_SCENE_SERVER` | SIG Scene |
| `0x1204FFFF` | `MESH_MODEL_SCENE_SETUP_SERVER` | SIG Scene |
| `0x1205FFFF` | `MESH_MODEL_SCENE_CLIENT` | SIG Scene |
| `0x1206FFFF` | `MESH_MODEL_SCHEDULER_SERVER` | SIG Scheduler |
| `0x1207FFFF` | `MESH_MODEL_SCHEDULER_SETUP_SERVER` | SIG Scheduler |
| `0x1208FFFF` | `MESH_MODEL_SCHEDULER_CLIENT` | SIG Scheduler |
| `0x1300FFFF` | `MESH_MODEL_LIGHT_LIGHTNESS_SERVER` | SIG Lighting |
| `0x1301FFFF` | `MESH_MODEL_LIGHT_LIGHTNESS_SETUP_SERVER` | SIG Lighting |
| `0x1302FFFF` | `MESH_MODEL_LIGHT_LIGHTNESS_CLIENT` | SIG Lighting |
| `0x1303FFFF` | `MESH_MODEL_LIGHT_CTL_SERVER` | SIG Lighting |
| `0x1304FFFF` | `MESH_MODEL_LIGHT_CTL_SETUP_SERVER` | SIG Lighting |
| `0x1305FFFF` | `MESH_MODEL_LIGHT_CTL_CLIENT` | SIG Lighting |
| `0x1306FFFF` | `MESH_MODEL_LIGHT_CTL_TEMPERATURE_SERVER` | SIG Lighting |
| `0x1307FFFF` | `MESH_MODEL_LIGHT_HSL_SERVER` | SIG Lighting |
| `0x1308FFFF` | `MESH_MODEL_LIGHT_HSL_SETUP_SERVER` | SIG Lighting |
| `0x1309FFFF` | `MESH_MODEL_LIGHT_HSL_CLIENT` | SIG Lighting |
| `0x130AFFFF` | `MESH_MODEL_LIGHT_HSL_HUE_SERVER` | SIG Lighting |
| `0x130BFFFF` | `MESH_MODEL_LIGHT_HSL_SATURATION_SERVER` | SIG Lighting |
| `0x130CFFFF` | `MESH_MODEL_LIGHT_XYL_SERVER` | SIG Lighting |
| `0x130DFFFF` | `MESH_MODEL_LIGHT_XYL_SETUP_SERVER` | SIG Lighting |
| `0x130EFFFF` | `MESH_MODEL_LIGHT_XYL_CLIENT` | SIG Lighting |
| `0x130FFFFF` | `MESH_MODEL_LIGHT_LC_SERVER` | SIG Lighting LC |
| `0x1310FFFF` | `MESH_MODEL_LIGHT_LC_SETUP_SERVER` | SIG Lighting LC |
| `0x1311FFFF` | `MESH_MODEL_LIGHT_LC_CLIENT` | SIG Lighting LC |
| `0x1400FFFF` | `MESH_MODEL_BLOB_TRANSFER_SERVER` | Mesh 1.1 MBT |
| `0x1401FFFF` | `MESH_MODEL_BLOB_TRANSFER_CLIENT` | Mesh 1.1 MBT |
| `0x1402FFFF` | `MESH_MODEL_FW_UPDATE_SERVER` | Mesh 1.1 DFU |
| `0x1403FFFF` | `MESH_MODEL_FW_UPDATE_CLIENT` | Mesh 1.1 DFU |
| `0x1404FFFF` | `MESH_MODEL_FW_DIST_SERVER` | Mesh 1.1 DFU |
| `0x1405FFFF` | `MESH_MODEL_FW_DIST_CLIENT` | Mesh 1.1 DFU |

模型 API 结构（典型模式）：
- 服务端注册：`bool xxx_server_reg(uint8_t element_index, mesh_model_info_p pmodel_info)`；部分库内模型为 `bool xxx_server_reg(uint8_t element_index)` 或 `(uint8_t element_index, model_data_cb_pf model_data_cb)`。
- 客户端注册：`bool xxx_client_reg(uint8_t element_index, mesh_model_info_p pmodel_info)`。
- 发布/控制：`mesh_msg_send_cause_t xxx_publish(...)`、`xxx_get(...)`、`xxx_set(...)`。
- 应用通过 `mesh_model_info_t.model_data_cb`（`int32_t (*)(const mesh_model_info_p, uint32_t type, void *pargs)`）接收模型事件；各模型头文件定义 `XXX_SERVER_*` / `XXX_CLIENT_*` 回调类型常量（如 `GENERIC_ON_OFF_SERVER_GET/SET`、`LIGHT_CTL_SERVER_SET`、`SCENE_CLIENT_STATUS` 等）。〔源码依据〕
- 完整模型函数签名见各模型头文件；核心注册函数清单可检索 `bool *_reg(`。本文附录 A 仅收录 `stack/inc` 核心头文件；模型头文件数量较多，建议以 `stack/model/` 源码为准。〔源码依据〕

## 11. 回调函数类型汇总

| 回调类型 | 签名/用途 | 头文件 |
|---|---|---|
| `model_receive_pf` | `bool (*)(mesh_msg_p)`，模型接收 Access 消息 | `mesh_node.h` |
| `model_pub_cb_pf` | `int32_t (*)(mesh_model_info_p, bool retrans)`，发布时刻回调 | `mesh_node.h` |
| `model_send_cb_pf` | `void (*)(mesh_model_info_p, mesh_msg_send_stat_t, uint32_t access_opcode)` | `mesh_node.h` |
| `model_data_cb_pf` | `int32_t (*)(const mesh_model_info_p, uint32_t type, void *pargs)`，模型事件回调 | `mesh_node.h` |
| `mesh_attn_cb_pf` | `void (*)(uint8_t element_index, uint32_t timer_ms)` | `mesh_node.h` |
| `rpl_cb_t` | `void (*)(uint8_t type, void *pdata)`；`type` 为 `MESH_RPL_TYPE_CHECK_FAIL/ADD_ENTRY`，数据为 `rpl_check_fail_t`/`rpl_add_entry_t` | `mesh_node.h` |
| `iv_index_cb_pf` | `bool (*)(iv_index_cb_type_t, iv_index_cb_data_t)` | `mesh_node.h` |
| `prov_cb_pf` | `bool (*)(prov_cb_type_t, prov_cb_data_t)` | `mesh_provision.h` |
| `pf_fn_cb_t` / `pf_lpn_cb_t` | Friend/LPN 事件回调 | `friendship_fn.h` / `friendship_lpn.h` |
| `hb_data_cb` | Heartbeat 数据回调（`hb_data_type_t`） | `heartbeat.h` |
| `device_info_cb_pf` | `void (*)(bt_addr[6], bt_addr_type, rssi, device_info_t *)` | `mesh_common.h` |
| `mesh_flash_access_cb_t` | `void (*)(flash_params_type_t, void *param, bool store, uint8_t *value, uint8_t value_len)` | `mesh_flash.h` |
| `pf_bearer_other_send_t` | `bool (*)(bearer_pkt_type_t, uint16_t dst, uint8_t *pbuffer, uint16_t len)` | `mesh_bearer.h` |
| `pf_df_cb_t` | `uint16_t (*)(uint8_t type, void *pdata)` | `directed_forwarding.h` |
| `dispatch_preprocess_t` | `int32_t (*)(mesh_msg_p)`，Access 分发预处理 | `mesh_access.h` |

## 12. 常用公共应用 API（`stack/common`）

| 模块 | 关键 API | 头文件 | 条件 |
|---|---|---|---|
| 灯控制器 | `light_controller_init()`、`light_controller_deinit()`、`light_stop()`、`is_light_controller_busy()`、`is_light_busy()` | `light_controller_app.h` | 灯类 Demo |
| Light 模型封装 | `light_lightness_server_models_init()`、`light_ctl_server_models_init()`、`light_hsl_server_models_init()`、`light_ctl_hsl_server_models_init()`、`light_cwrgb_server_models_init()` | `light_*_server_app.h` | 灯类 Demo |
| 灯效果/存储 | `light_prov_link_open/closed/unprov/start/complete()`、`light_dfu_client_start/end/fail()`、`light_dfu_server_start/end/fail()`、`light_set_unprov_effect()`；`light_flash_restore()`、`light_state_store()`、`light_user_data_store()` | `light_effect_app.h`、`light_storage_app.h` | 灯类 Demo |
| 通用/灯客户端 | `generic_client_models_init()`、`light_client_models_init()` | `generic_client_app.h`、`light_client_app.h` | `mesh_provisioner` |
| DataTrans | `datatrans_server_model_init()`、`datatrans_client_model_init()` | `datatrans_server_app.h`、`datatrans_client_app.h` | device/provisioner/Ali |
| Ping/TP | `ping_control_reg()`、`trans_ping_pong_init()`、`tp_control_reg()` | `model/realtek/ping.h`、`inc/mesh_transport.h`、`model/realtek/tp.h` | device/provisioner/light |
| DFU/Blob/RMT | `blob_client_app_init()`、`dfu_updater_models_init()`、`dfu_dist_models_init()`、`dfu_init_models_init()`、`rmt_prov_client_init()` | `blob_client_app.h`、`dfu_*_app.h`、`rmt_prov_client_app.h` | Mesh 1.1 条件 |
| NLC | `als_models_init(element_index)`、`blc_models_init(element_index)`、`bss_models_init(element_index)`、`dic_models_init(element_index)`、`enm_models_init(element_index)`、`ocs_models_init(element_index, ocs_device_property)` | `nlc_models.h` | NLC 应用 |

## 13. 关键数据/状态码速查

- 节点状态：`UNPROV_DEVICE`、`PROV_NODE`（`mesh_node_state_t`，枚举名无 `MESH_` 前缀）。〔源码依据〕
- 角色：`MESH_ROLE_DEVICE`、`MESH_ROLE_PROVISIONER`。〔源码依据〕
- 密钥状态：`MESH_KEY_STATE_INVALID`、`MESH_KEY_STATE_NORMAL1`、`MESH_KEY_STATE_UPDATE1`、`MESH_KEY_STATE_REFRESH1`、`MESH_KEY_STATE_NORMAL2`、`MESH_KEY_STATE_UPDATE2`、`MESH_KEY_STATE_REFRESH2`。〔源码依据〕
- 网络密钥类型：`NET_KEY_TYPE_INVALID`、`NET_KEY_TYPE_MASTER`、`NET_KEY_TYPE_FRND`、`NET_KEY_TYPE_DF`（`MESH_DF` 时）。〔源码依据〕
- 模型通用状态：`MESH_MSG_STAT_SUCCESS`、`INVALID_ADDR`、`INVALID_MODEL`、`INVALID_APP_KEY_INDEX`、`INVALID_NET_KEY_INDEX`、`INSUFFICIENT_RESOURCES`、`KEY_INDEX_ALREADY_STORED`、`INVALID_PUB_PARAMS`、`NOT_SUB_MODEL`、`STORAGE_FAIL`、`FEATURE_NOT_SUPPORTED`、`CANNOT_UPDATE`、`CANNOT_REMOVE`、`CANNOT_BIND`、`TEMP_UNABLE_CHANGE_STATE`、`CANNOT_SET`、`UNSPECIFIED_ERROR`、`INVALID_BINDING`、`INVALID_PATH_ENTRY`、`CANNOT_GET`、`OBSOLETE_INFORMATION`、`INVALID_BEARER`（`mesh_msg_stat_t`）。〔源码依据：`model/generic_types.h`〕
- 模型回调返回值：`MODEL_SUCCESS = 0`、`MODEL_STOP_TRANSITION = 1`。〔源码依据〕

## 14. 使用注意与待确认

1. **头文件中的 `///@cond` 区块**通常为协议栈内部辅助接口（如 `prov_init`、`mesh_node_init`、`mesh_flash_store_all` 等），应用不应直接依赖；本清单附录 A 已排除 `@cond` 区块，但正文中为完整性仍标注了个别内部宏（如 `mesh_flash` 的 store/restore 族）。〔源码依据〕
2. **库内实现接口**（`cfg_server_reg`、`blob_transfer_server_reg`、`rmt_prov_*`、`subnet_bridge_server_reg`、`directed_forwarding_server_reg`、`private_beacon_server_reg` 等）头文件可见、源码不可见；其内部行为与资源占用〔待确认〕。
3. **文档与源码差异**：V1.7 指南中的部分函数原型/示例可能与当前头文件不同（已发现 `fn_init`）；集成时以头文件为准并复核文档。〔文档依据 + 源码依据〕
4. 本清单未列出全部模型消息结构体字段与 `*_get/set/publish` 参数；需要时请直接查阅 `stack/model/*.h` 对应模型头文件（每个头文件包含 opcode、model ID、消息结构、回调类型、Server/Client API）。〔源码依据〕

---

## 附录 A：核心头文件导出函数签名（自动提取）

> 提取规则：解析 `src/app/mesh/stack/inc/*.h` 中非 `///@cond ... ///@endcond` 区块的函数原型；已剔除 `typedef` 与宏定义；多行声明合并为单行。仅用于速查，若与头文件不一致以头文件为准。〔源码依据〕

### A.directed_forwarding.h

```c
directed_control_t df_control_get(uint16_t master_key_index);
uint16_t df_control_set(uint16_t master_key_index, directed_control_t ctl);
path_metric_t df_path_metric_get(uint16_t master_key_index);
uint16_t df_path_metric_set(uint16_t master_key_index, path_metric_t metric);
discovery_table_capabilities_t df_discovery_table_cap_get(uint16_t master_key_index);
uint16_t df_discovery_table_cap_set(uint16_t master_key_index, discovery_table_capabilities_t cap);
uint8_t df_wanted_lanes_get(uint16_t master_key_index);
uint16_t df_wanted_lanes_set(uint16_t master_key_index, uint8_t wanted_lanes);
uint8_t df_two_way_path_get(uint16_t master_key_index);
uint16_t df_two_way_path_set(uint16_t master_key_index, uint8_t two_way_path);
uint8_t df_unicast_echo_interval_get(uint16_t master_key_index);
uint8_t df_multicast_echo_interval_get(uint16_t master_key_index);
uint16_t df_path_echo_interval_set(uint16_t master_key_index, uint8_t unicast_echo_interval, uint8_t multicast_echo_interval);
uint16_t df_table_update_id_get(void);
void df_cb_reg(pf_df_cb_t pf_df_cb);
df_result_t df_path_discovery(uint16_t master_key_index, uint16_t target_addr, uint16_t dependent_node_addr, uint8_t dependent_node_elem_num);
void df_path_dependents_update(uint8_t type, uint16_t endpoint_addr, uint16_t dependent_node_addr, uint8_t dependent_node_elem_num);
void df_path_solicitation(uint16_t master_key_index, uint16_t *paddr_list, uint16_t addr_num);
void df_path_monitor_test_mode_trigger(bool enable);
```

### A.friendship_fn.h

```c
bool fn_init(uint8_t lpn_num, fn_params_t *pfn_params, pf_fn_cb_t pf_fn_cb);
void fn_deinit(void);
void fn_clear(void);
```

### A.friendship_lpn.h

```c
bool lpn_init(uint8_t fn_num, pf_lpn_cb_t pf_lpn_cb);
void lpn_deinit(void);
lpn_req_reason_t lpn_req(uint8_t frnd_index, uint16_t net_key_index, lpn_req_params_t *p_req_params);
bool lpn_clear(uint8_t fn_index);
frnd_offer_t lpn_get_frnd_offer(uint8_t fn_index);
bool lpn_set_frnd_offer(uint8_t fn_index, uint16_t net_key_index, uint16_t fn_addr, frnd_offer_t frnd_offer);
uint16_t lpn_get_counter(uint8_t fn_index);
bool lpn_set_counter(uint8_t fn_index, uint16_t lpn_counter);
bool lpn_poll(uint8_t fn_index, uint32_t poll_interval);
int16_t lpn_get_frnd_idx(uint16_t net_key_index);
void frnd_sub_list_add_rm(uint8_t fn_index, uint16_t addr[], uint8_t addr_num, bool add_rm);
```

### A.heartbeat.h

```c
bool hb_init(hb_data_cb pcb);
void hb_deinit(void);
void hb_timer_start(uint8_t timer);
void hb_timer_stop(uint8_t timer);
bool hb_receive_filter(uint16_t src, uint16_t dst);
bool hb_handle_msg(mesh_msg_p pmesh_msg);
void hb_msg_send(hb_trigger_type_t type);
void hb_handle_timeout(uint8_t timer);
void hb_publication_set(hb_pub_t pub);
hb_pub_t hb_publication_get(void);
void hb_subscription_set(hb_sub_t sub);
void hb_subscription_uncheck_src(bool enable);
hb_sub_t hb_subscription_get(void);
uint8_t hb_log2_greater(uint16_t value);
uint8_t hb_log2_less(uint16_t value);
uint16_t hb_exp2(uint8_t log_value);
```

### A.mesh_access.h

```c
mesh_msg_send_cause_t access_cfg(mesh_msg_p pmesh_msg);
mesh_msg_send_cause_t access_send(mesh_msg_p pmesh_msg);
void access_dispatch(mesh_msg_p pmesh_msg);
void access_set_dispatch_preprocess(dispatch_preprocess_t process);
```

### A.mesh_beacon.h

```c
void beacon_uri_hash_gen(uint8_t uri_data[], uint16_t len);
void beacon_uri_hash_calc(uint8_t uri_data[], uint16_t len, uint8_t uri_hash[4]);
void beacon_snb_send_via_proxy(uint8_t net_key_index);
void beacon_send(void);
void beacon_start(void);
void beacon_stop(void);
void private_beacon_send(void);
void private_beacon_start(void);
void private_beacon_stop(void);
void private_beacon_random_update(void);
void private_beacon_random_timer_update(uint32_t new_interval);
void beacon_prb_send_via_proxy(uint8_t net_key_index);
void beacon_send_via_proxy(uint8_t net_key_index);
void beacon_receive(uint8_t bt_addr[6], uint8_t bt_addr_type, int8_t rssi, uint8_t *pbuffer, uint8_t len);
bool beacon_cfg(beacon_cfg_type_t type, uint8_t *param, uint16_t param_len);
```

### A.mesh_bearer.h

```c
void bearer_other_reg(pf_bearer_other_send_t send);
void bearer_other_receive(bearer_pkt_type_t pkt_type, uint8_t *pbuffer, uint16_t len);
void bearer_loopback_receive(uint8_t *pbuffer, uint16_t len);
void bearer_adv_receive(gap_sched_adv_report_type_t adv_report_type, uint8_t bt_addr[6], uint8_t addr_type, int8_t rssi, uint8_t *pbuffer, uint16_t len);
bool bearer_adv_get(void);
void bearer_adv_set(bool on_off);
bool bearer_support_check(bearer_field_t bearer);
void bearer_send(bearer_pkt_type_t pkt_type, uint8_t *pbuffer, uint16_t data_len);
void bearer_send_mesh_msg(bearer_mesh_pkt_type_t pkt_type, mesh_msg_p pmesh_msg);
void bearer_init(void);
```

### A.mesh_common.h

```c
void device_info_cb_reg(device_info_cb_pf cb);
void mesh_init(void);
void mesh_start(uint8_t event_mesh, uint8_t event_app, void *event_queue, void *app_queue);
void mesh_deinit(void);
void mesh_reboot(mesh_reboot_reason_t reason, uint32_t delay_ms);
bool mesh_inner_msg_send(mesh_inner_msg_t *pmsg);
void mesh_inner_msg_handle(uint8_t event);
void mesh_tick_timer_start(uint32_t tick_ms, tick_timeout_cb tick_cb);
void mesh_tick_timer_stop(void);
bool mesh_tick_timer_is_running(void);
void mesh_model_delay_execution_init(model_delay_execution_timeout_cb delay_cb);
int mesh_version_check(const char *sdk_ver, uint32_t gcid);
```

### A.mesh_flash.h

```c
void mesh_flash_reg_access_cb(mesh_flash_access_cb_t cb);
mesh_node_state_t mesh_flash_restore_node_state(void);
```

### A.mesh_network.h

```c
mesh_msg_send_cause_t net_send(mesh_msg_p pmesh_msg);
uint16_t net_receive(bearer_type_t bearer_type, uint8_t *pbuffer, uint16_t len, int8_t rssi);
```

### A.mesh_node.h

```c
void device_uuid_set(const uint8_t dev_uuid[16]);
mesh_addr_type_t mesh_addr_type_classify(uint16_t addr);
bool unicast_addr_range_contain(bool access, mesh_addr_range_t addr_range1, mesh_addr_range_t addr_range2);
bool unicast_addr_range_overlap(bool access, mesh_addr_range_t addr_range1, mesh_addr_range_t addr_range2);
bool unicast_addr_range_valid(bool access, mesh_addr_range_t addr_range);
mesh_addr_range_t unicast_addr_range_transform(bool access, uint16_t unicast_addr, uint8_t element_num);
bool fixed_group_addr_check_by_model(uint16_t addr, mesh_model_p pmodel);
bool fixed_group_addr_check_by_node(uint16_t addr);
uint16_t vir_addr_get_index(const uint8_t label_uuid[16]);
uint16_t vir_addr_get(uint16_t va_index);
bool vir_addr_available(void);
uint16_t vir_addr_add(const uint8_t label_uuid[16]);
void vir_addr_delete(uint16_t va_index);
void dev_key_set(uint16_t dev_key_index, uint16_t unicast_addr, uint8_t element_num, uint8_t *pdev_key);
void dev_key_get(uint16_t dev_key_index, uint8_t *pdev_key);
int dev_key_get_available_idx(void);
int dev_key_find(uint16_t unicast_addr);
int dev_key_add(uint16_t unicast_addr, uint8_t element_num, uint8_t *pdev_key);
void dev_key_delete(uint16_t dev_key_index);
uint8_t key_state_to_tx_loop(mesh_key_state_t key_state);
uint8_t key_state_to_new_loop(mesh_key_state_t key_state);
uint8_t key_state_to_frnd_key_loop(mesh_key_state_t key_state);
bool key_state_to_key_refresh_flag(mesh_key_state_t key_state);
uint8_t key_state_to_key_refresh_phase(mesh_key_state_t key_state);
uint16_t net_key_valid_num(void);
uint16_t net_key_index_to_global(uint16_t net_key_index);
uint16_t net_key_index_from_global(uint16_t net_key_index_g);
bool net_key_update(uint16_t net_key_index, uint16_t net_key_index_g, const uint8_t net_key[16]);
bool net_key_refresh(uint16_t net_key_index);
uint8_t net_key_refresh_check(uint16_t net_key_index, uint8_t net_key_loop, bool key_refresh_flag);
uint16_t net_key_available(void);
uint16_t net_key_add(uint16_t net_key_index_g, const uint8_t net_key[16]);
void net_key_delete(uint16_t net_key_index);
uint16_t net_key_dump(uint16_t net_key_indexes[]);
bool net_key_primary_subnet_check(void);
bool net_key_is_frnd_key(uint16_t net_key_index);
net_key_type_t net_key_type_get(uint16_t net_key_index);
uint16_t master_key_index_get(uint16_t net_key_index);
bool frnd_key_update(uint16_t frnd_key_index, uint16_t master_key_index, uint8_t p[9]);
uint16_t app_key_index_to_global(uint16_t app_key_index);
uint16_t app_key_index_from_global(uint16_t app_key_index_g);
bool app_key_update(uint16_t app_key_index, uint16_t net_key_index, uint16_t app_key_index_g, const uint8_t app_key[16]);
bool app_key_refresh(uint16_t app_key_index);
uint16_t app_key_add(uint16_t net_key_index, uint16_t app_key_index_g, const uint8_t app_key[16]);
void app_key_delete(uint16_t app_key_index);
uint16_t app_key_dump(uint16_t net_key_index, uint16_t app_key_index_g[]);
void mesh_key_refresh(uint8_t key_refresh, uint16_t net_key_index);
bool compo_data_page0_gen(compo_data_page0_header_p pcompo_data_page0_header);
bool compo_data_page128_gen(compo_data_page0_header_t *pcompo_data_page0_header);
bool compo_data_page128_valid(void);
bool compo_data_page128_to_page0(void);
bool compo_data_page1_gen(void);
bool compo_data_page2_entry_add(mesh_profile_identifier_t identifier, mesh_profile_version_p pversion, uint8_t num_element_offsets, uint8_t *pelement_offset_list, uint16_t add_data_len, uint8_t *padd_data);
void mesh_seq_set(uint32_t seq);
void mesh_seq_clear(void);
uint32_t mesh_seq_use(void);
void gap_sched_support_hw_timer(bool enable);
uint32_t net_random_delay_time_get(void);
uint32_t relay_random_delay_time_get(void);
uint32_t trans_seg_random_delay_time_get(void);
void iv_index_cb_reg(iv_index_cb_pf p_function);
uint32_t iv_index_get(void);
void iv_index_set(uint32_t iv_index);
void iv_index_update(uint32_t iv_index, bool iv_update_flag);
uint32_t iv_index_update_try(uint32_t iv_index, bool iv_update_flag);
void iv_index_transit_to_iv_update(void);
void iv_index_transit_to_normal(void);
void iv_index_handle_timeout(void);
void iv_index_test_mode_set(bool test);
void iv_index_timer_start(void);
void iv_index_timer_stop(void);
void rpl_clear(void);
void rpl_clear_per_loop(uint8_t rpl_loop);
void rpl_set_seq(uint16_t src, uint32_t seq, uint8_t rpl_loop);
void rpl_cb_reg(rpl_cb_t cb);
void attn_timer_set(uint32_t interval_ms, mesh_attn_cb_pf attn_cb);
uint8_t attn_timer_get(uint8_t element_index);
void attn_timer_start(uint8_t element_index, uint8_t second);
void attn_timer_stop(void);
void attn_timer_handle_timeout(void);
void mesh_node_cfg_update(mesh_node_features_t features, mesh_node_cfg_p pnode_cfg);
void mesh_node_cfg_check(mesh_node_features_t features, mesh_node_cfg_p pnode_cfg);
void mesh_node_cfg(mesh_node_features_t features, mesh_node_cfg_p pnode_cfg);
void mesh_node_clear(void);
void mesh_node_clean(void);
void mesh_node_reset(void);
void mesh_node_restore(void);
void mesh_node_uncheck_group_addr(bool enable);
void mesh_node_set_reprov(bool enable);
void mesh_node_set_cccd_not_check(bool enable);
void mesh_node_set_trans_seg_ack_delay(uint16_t delay_min, uint16_t delay_max);
bool mesh_element_create(uint16_t loc);
mesh_element_p mesh_element_get(uint8_t element_index);
mesh_element_p mesh_element_get_by_addr(uint16_t addr);
bool mesh_model_reg(uint8_t element_index, mesh_model_info_p pmodel_info);
void mesh_model_bind_one(mesh_model_info_t *pmodel_info, uint16_t app_key_index, bool bind);
void mesh_model_bind_all(mesh_model_info_t *pmodel_info, bool bind);
void mesh_model_bind(bool bind);
uint16_t mesh_model_bind_dump(mesh_model_info_t *pmodel_info, uint16_t app_key_index_g[], uint16_t max_count);
int mesh_model_get_available_key(mesh_model_info_p pmodel_info);
bool mesh_model_sub(mesh_model_p pmodel, uint16_t addr);
bool mesh_model_unsub(mesh_model_p pmodel, uint16_t addr);
uint8_t mesh_model_sub_all(uint16_t addr);
bool mesh_model_sub_check(mesh_model_p pmodel, uint16_t addr);
uint16_t mesh_model_sub_dump(mesh_model_p pmodel, uint16_t addr[], uint16_t max_count);
uint16_t mesh_model_sub_dump_internal(mesh_model_p pmodel, uint16_t addr[], uint16_t max_count);
void mesh_model_sub_load(mesh_model_p pmodel, uint16_t addr[], uint16_t num);
void mesh_model_sub_clear(mesh_model_p pmodel);
void mesh_model_pub_start(mesh_model_p pmodel);
uint32_t mesh_model_pub_period_get(mesh_model_p pmodel);
void mesh_model_pub_params_set(mesh_model_t *pmodel, mesh_model_pub_params_t pub_params);
mesh_model_pub_params_t mesh_model_pub_params_get(const mesh_model_t *pmodel);
bool mesh_model_pub_check(mesh_model_info_p pmodel_info);
mesh_model_p mesh_model_get(uint8_t element_index, uint8_t model_index);
mesh_model_p mesh_model_get_by_model_id(mesh_element_p pelement, uint32_t model_id);
mesh_model_p mesh_model_get_by_num(uint8_t model_num);
mesh_model_info_p mesh_model_info_get_by_model_id(uint8_t element_index, uint32_t model_id);
uint8_t mesh_model_get_index(mesh_model_p pmodel_in);
uint8_t mesh_model_num(void);
void mesh_model_handle_pub_timeout(mesh_model_p pmodel);
bool mesh_model_sub_check_internal(mesh_model_p pmodel, uint16_t addr);
bool mesh_model_sub_vir_addr_available(mesh_model_p pmodel);
void mesh_msg_cfg(mesh_msg_t *pmsg);
```

### A.mesh_provision.h

```c
bool prov_ctx_set_cnt(uint8_t cnt);
void prov_ctx_set_def(prov_bearer_t bearer);
bool prov_params_get(prov_params_t params, void *pvalue, uint8_t len);
bool prov_params_set(prov_params_t params, void *pvalue, uint8_t len);
bool prov_auth_value_set(uint8_t *pvalue, uint8_t len);
bool prov_auth_value_change(uint8_t *pvalue, uint8_t len);
bool prov_auth_random_set(uint8_t random[]);
prov_auth_value_type_t prov_auth_value_type_get(prov_start_t *pprov_start);
bool prov_disconnect(pb_adv_link_close_reason_t reason);
bool prov_disconnect_by_ctx(prov_ctx_p pprov_ctx, pb_adv_link_close_reason_t reason);
bool prov_send(prov_ctx_p pprov_ctx, uint8_t *pdata, uint16_t len);
```

### A.mesh_service.h

```c
void mesh_service_adv_start(void);
void mesh_service_adv_stop(void);
bool mesh_service_adv_cfg(mesh_service_adv_cfg_type_t type, uint8_t *param, uint16_t param_len);
```

### A.mesh_transport.h

```c
mesh_msg_send_cause_t trans_ping(uint16_t dst, uint8_t ttl, uint16_t net_key_index, uint16_t pong_max_delay);
mesh_msg_send_cause_t trans_pong(uint16_t dst, uint8_t ttl, uint16_t net_key_index, uint8_t hops_forward, uint16_t pong_delay);
void trans_ping_pong_init(pf_ping_cb_t pf_ping_cb, pf_pong_cb_t pf_pong_cb);
```

### A.provision_adv.h

```c
bool pb_adv_link_open(uint8_t ctx_index, uint8_t dev_uuid[16]);
bool pb_adv_link_close(uint8_t ctx_index, pb_adv_link_close_reason_t reason);
```

### A.provision_device.h

```c
bool prov_disconnect_dev(pb_adv_link_close_reason_t reason);
bool prov_auth_random_set_dev(uint8_t random[]);
bool prov_auth_value_change_dev(uint8_t *pvalue, uint8_t len);
bool prov_auth_value_set_dev(uint8_t *pvalue, uint8_t len);
void device_receive(uint8_t *pdata, uint16_t len);
bool prov_send_dev(prov_ctx_p pprov_ctx, uint8_t *pdata, uint16_t len);
void prov_init_dev(void);
```

### A.provision_provisioner.h

```c
bool prov_invite(uint8_t attn_dur);
uint16_t prov_assign(int16_t idx, uint16_t addr);
bool prov_assign_net_key_index(uint16_t assign_net_key_index);
bool prov_reject(void);
bool prov_unprovisioning(void);
bool prov_path_choose(prov_start_p pprov_start);
bool prov_device_public_key_set(uint8_t public_key[64]);
bool prov_auth_random_conf_set(uint8_t random[16], uint8_t conf[16]);
bool prov_disconnect_prov(pb_adv_link_close_reason_t reason);
bool prov_auth_random_set_prov(uint8_t random[]);
bool prov_auth_value_change_prov(uint8_t *pvalue, uint8_t len);
bool prov_auth_value_set_prov(uint8_t *pvalue, uint8_t len);
bool prov_send_prov(prov_ctx_p pprov_ctx, uint8_t *pdata, uint16_t len);
void prov_init_prov(void);
```

### A.proxy_protocol.h

```c
bool proxy_cfg_set_filter_type(uint8_t ctx_id, proxy_cfg_filter_type_t filter_type);
bool proxy_cfg_add_remove_addr(uint8_t ctx_id, bool add_remove, uint16_t addr[], uint16_t count);
bool proxy_cfg_directed_proxy_cap_stat(uint8_t ctx_id, uint16_t net_key_index);
bool proxy_cfg_directed_proxy_control(uint8_t ctx_id, uint8_t use_directed, mesh_addr_range_t *paddr_range);
bool proxy_add_directed_proxy(uint8_t ctx_id, uint16_t net_key_index, uint8_t use_directed, uint16_t unicast_addr, uint8_t elem_num);
directed_proxy_param_p proxy_directed_proxy_get(uint8_t ctx_id, uint16_t net_key_index);
bool proxy_directed_proxy_addr_contain(uint8_t ctx_id, uint16_t net_key_index, uint16_t src_addr);
bool proxy_ctx_directed_proxy_free(uint8_t ctx_id);
```

### A.subnet_bridge.h

```c
bool subnet_bridge_init(uint16_t bridging_table_size);
void subnet_bridge_deinit(void);
uint16_t subnet_bridge_table_get_index(uint16_t net_key_index1, uint16_t net_key_index2, uint16_t addr1, uint16_t addr2);
uint16_t subnet_bridge_get_bridged_net_key_index(uint16_t src, uint16_t dst, uint16_t net_key_index);
uint16_t subnet_bridge_table_add(uint8_t directions, uint16_t net_key_index1_g, uint16_t net_key_index2_g, uint16_t addr1, uint16_t addr2);
bool subnet_bridge_table_set(uint16_t index, uint8_t directions, uint16_t net_key_index1_g, uint16_t net_key_index2_g, uint16_t addr1, uint16_t addr2);
uint16_t subnet_bridge_table_remove(uint16_t net_key_index1, uint16_t net_key_index2, uint16_t addr1, uint16_t addr2);
void subnet_bridge_table_remove_by_index(uint16_t index);
uint16_t subnet_bridge_subnets_count(subnets_filter_t filter, uint16_t net_key_index, uint8_t start_index);
uint16_t subnet_bridge_subnets_list(subnets_filter_t filter, uint16_t net_key_index, uint8_t start_index, bridging_table_t *ptables);
uint16_t subnet_bridge_table_count(uint16_t net_key_index1, uint16_t net_key_index2, uint16_t start_index);
uint16_t subnet_bridge_table_list(uint16_t net_key_index1, uint16_t net_key_index2, uint16_t start_index, bridging_table_t *ptables);
void subnet_bridge_table_clean(void);
void subnet_bridge_table_clear(void);
uint16_t subnet_bridge_net_key_delete(uint16_t net_key_index);
```

> 说明：`provision_device.h`、`provision_provisioner.h`、`provision_adv.h`、`proxy_protocol.h`、`mesh_beacon.h`、`mesh_service.h`、`mesh_network.h`、`mesh_transport.h`、`subnet_bridge.h`、`directed_forwarding.h` 等均在上方按文件列出；`mesh_node.h` 条目最多（123 个），包含大量内部/工具型声明，应用常用 API 已在正文第 3 节筛选说明。
