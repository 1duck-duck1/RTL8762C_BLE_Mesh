# RTL8762C BLE Mesh SDK 调研报告（阶段一）

- **任务**：Mesh 调研与架构设计 — 阶段一：SDK 调研
- **仓库**：`RTL8762C_BLE_Mesh`
- **实际 SDK 根目录**：`sdk/bee2_mesh_sdk_v1.1.5/`（仓库经目录重构；历史文档位于 `docs/mesh_docs/`）
- **调研日期**：2026-12-27
- **调研方式**：静态阅读源码、头文件、工程文件、Flash/RAM 配置及 PDF 文档；**未修改任何代码，未编译，未烧录，未上板**
- **关联交付物**：
  - [API 清单](computer:///workspace/RTL8762C_BLE_Mesh-woemru4l/docs/mesh-research/02-API清单.md)
  - [已有功能清单](computer:///workspace/RTL8762C_BLE_Mesh-woemru4l/docs/mesh-research/03-已有功能清单.md)

## 0. 结论摘要

1. **SDK 不是 2019 版本，也不是仅支持 Mesh 1.0。** 当前仓库为 **Bee2 Mesh SDK V1.1.5（2025-03-14）**，Mesh 协议栈版本 **0.9.5.1341（构建时间 2025-03-14）**；`lib/v1_1/mesh_config.h` 中 `MESH_1_1_SUPPORT = 1`，并同时提供 `v1_0`、`v1_1` 两套协议版本目录，**8 个 Keil 工程全部链接 `v1_1` 库**。〔源码依据〕
2. **仓库根目录/历史目录中的 Mesh 文档是 2019 年旧版。** `docs/mesh_docs/RTL8762C Mesh SDK User Guide CN.pdf` 首页为 **V1.0.3（2019/1/29）**；`docs/mesh_docs/Mesh OTA Application Note CN.pdf` 为 **V0.0.4（2019/1/29）**。SDK 自带 `sdk/bee2_mesh_sdk_v1.1.5/doc/mesh/RTL87x2x Mesh SDK User Guide CN.pdf` 为 **V1.7（2024/01/27）**，已增加 Mesh 1.1 说明；OTA 应用笔记为 **V1.1（2024/01/25）**。**后续架构设计必须以 SDK 自带 V1.7 文档与当前源码为准。**〔文档依据 + 源码依据〕
3. **文档仍落后于源码，存在已证实的差异。** 例如文档列出 4 个 Demo 工程，源码/工程实际有 8 个 Keil 工程；文档中 `fn_init(uint8_t lpn_num, uint8_t queue_size, pf_fn_cb_t pf_fn_cb)` 与头文件实际声明 `fn_init(uint8_t lpn_num, fn_params_t *pfn_params, pf_fn_cb_t pf_fn_cb)` 不一致。〔文档依据 + 源码依据〕
4. **Mesh 核心协议栈以二进制库交付，应用/模型层源码开放。** `mesh_init`、`mesh_start`、`prov_init`、`access_send`、`cfg_server_reg` 等核心函数在 `src/` 中无实现，仅存在于 `v1_1/mdk/mesh_dev.lib`、`mesh_prov.lib`、`mesh.lib` 及对应 GCC `.a`；模型（`stack/model`）、公共应用（`stack/common`）、Profile 等为 C 源码。〔源码依据〕
5. **8 个 Demo 工程中，只有 `mesh_device` 和 `mesh_provisioner` 在应用层打开 Mesh 1.1 能力（`F_BT_MESH_1_1_SUPPORT=1`）**；`mesh_light` 及 5 个 Ali 工程均把 `F_BT_MESH_1_1_SUPPORT` 设为 0。即便在 `mesh_device` 中，`MBT/DFU/DF` 应用开关也为 0，仅 `EPA/PRB/RPR/SBR` 为 1；`mesh_provisioner` 仅 `EPA` 为 1。〔源码依据〕
6. **资源预算为 Flash 512 KB、IRAM 128 KB（112 KB 数据 RAM + 16 KB Patch RAM）**；App 代码上限 200 KB，FTL 32 KB（逻辑约 14 KB，BT 栈占用约 3 KB 前部）。Mesh 节点资源由 `mesh_node_cfg()` 按配置数量分配（如 device `dev_key_num=2`、provisioner `dev_key_num=35`），实际 RAM/Flash 占用**未实测**。〔源码依据 + 待确认〕

## 1. 调研范围、方法与证据等级

### 1.1 范围

- SDK 主体：`sdk/bee2_mesh_sdk_v1.1.5/` 下 `src/`、`inc/`、`board/evb/`、`bin/`、`doc/`、`tool/`。
- 重点：`src/app/mesh/stack/`、`src/app/mesh/{device,light,provisioner,ali_*,group_rcu,group}/`、`board/evb/` 8 个 Keil 工程。
- 历史资料：`docs/mesh_docs/`（仅用于识别过时前提，不作为当前结论依据）。

### 1.2 证据等级标注

本文所有结论使用以下标签：

| 标签 | 含义 |
|---|---|
| 〔文档依据〕 | 来自 SDK 自带 PDF/CHM/发布说明，且已注明文档版本 |
| 〔源码依据〕 | 来自当前仓库 C/H/uvprojx/scatter/Makefile/配置文件的静态阅读 |
| 〔待确认〕 | 静态资料不足、依赖二进制库内部实现、或需编译/运行/硬件验证 |

### 1.3 验证限制（必须向后续阶段说明）

- 当前 Linux 环境未发现 Keil MDK/ARMCC，也未发现 `arm-none-eabi-gcc`；**未执行编译**，因此没有 `.map`、`.axf`、`.bin` 产物可用于精确代码/数据体积统计。〔待确认〕
- 没有目标硬件与烧录/调试工具，**未做上板、RF、功耗、配网、Mesh 通信实测**。
- 核心协议栈为二进制库，`mesh_init()` 内部行为、资源池精确分配算法、RPL/NMC/传输缓存的实际堆占用无法从源码确认，只能依据头文件注释、配置宏与发布说明推断，相关处均标为〔待确认〕。
- 本文所有“支持/不支持”均为静态功能存在性判断，不等同于“测试通过”。

## 2. 版本核实与过时前提更正

### 2.1 版本证据链

| 项目 | 结论 | 证据 | 等级 |
|---|---|---|---|
| SDK 发布版本 | V1.1.5，日期 20250314 | `sdk/bee2_mesh_sdk_v1.1.5/src/app/mesh/stack/chips/rtl87x2c/lib/Release Notes.txt` | 〔文档依据〕 |
| Mesh 协议栈版本 | 0.9.5.1341，GCID `0x78f38f2a`，构建时间 `Fri Mar 14 10:52:14 2025` | `src/app/mesh/stack/common/version_sdk.h`；二进制库内亦含字符串 `0.9.5.1341` | 〔源码依据〕 |
| Mesh 1.1 开关 | `MESH_1_1_SUPPORT 1`；`MESH_EPA/PRB/MBT/DFU/RPR/SBR/DF` 均展开为 1 | `src/app/mesh/stack/chips/rtl87x2c/lib/v1_1/mesh_config.h` | 〔源码依据〕 |
| 协议版本目录 | 同时存在 `lib/v1_0` 与 `lib/v1_1`（各含 `mdk`、`gcc`）；`v1_0` 的 `MESH_1_1_SUPPORT=0` | `src/app/mesh/stack/chips/rtl87x2c/lib/` | 〔源码依据〕 |
| 工程链接版本 | 8 个 `.uvprojx` 的库路径均为 `lib\v1_1`；device/light/Ali 用 `mesh_dev.lib`，provisioner 用 `mesh_prov.lib`；3 个 GCC Makefile 均链接 `v1_1/gcc/mesh_dev.a` | `board/evb/**/*.uvprojx`、`board/evb/*/gcc/Makefile` | 〔源码依据〕 |
| Mesh 1.1 特性引入时间 | V1.1.0（20240207）：directed forwarding、blob transfer client、EPA、NLC models、mesh 1.1 target、协议版本目录 | Release Notes | 〔文档依据〕 |
| 更早的 1.1 相关特性 | V1.0.3（20220519）：subnet bridge、remote provision、private beacon、firmware update、flash access callback、multi proxy client 等 | Release Notes | 〔文档依据〕 |

### 2.2 文档版本对照（旧文档 vs SDK 当前文档）

| 文档 | 位置 | 版本/日期 | 结论 |
|---|---|---|---|
| RTL8762C Mesh SDK User Guide CN | `docs/mesh_docs/` | **V1.0.3，2019/1/29** | 过时，仅历史参考〔文档依据〕 |
| Mesh OTA Application Note CN | `docs/mesh_docs/` | **V0.0.4，2019/1/29** | 过时，仅历史参考〔文档依据〕 |
| RTL87x2x Mesh SDK User Guide CN/EN | `sdk/bee2_mesh_sdk_v1.1.5/doc/mesh/` | **V1.7，2024/01/27**，修订记录含“增加 Mesh1.1 feature 的功能说明” | 当前有效文档〔文档依据〕 |
| Mesh OTA Application Note CN/EN | 同上 | **V1.1，2024/01/25**，修订说明含 Mesh 1.1 | 当前有效文档〔文档依据〕 |
| Generic On Off / Light Lightness / Mesh Gap / Mesh Message Send Application Note | 同上 | V1.1（2024/01/26~29） | 当前有效文档〔文档依据〕 |
| Bee2_SDK_Mesh.chm | `sdk/bee2_mesh_sdk_v1.1.5/doc/mesh/` | 未在本次静态调研中解析 | 可作为 API 检索补充〔待确认〕 |

> 说明：任务指引中的根目录 `mesh/` 在本工作区已被重构为 `docs/mesh_docs/`（旧版 2019 文档）与 `docs/datasheets/` 等；SDK 目录名为 `sdk/bee2_mesh_sdk_v1.1.5/`。下文路径均以仓库根为基准。

### 2.3 已发现的文档/源码不一致（以源码为准）

1. **Demo 数量**：V1.7 指南第 5 章写“目前共有四个 Demo 工程：mesh_provisioner、mesh_device、mesh_light 和 mesh_ali_light”；仓库 `board/evb/` 实际有 8 个 Keil 工程，另有 `ali_ctl_light/ali_fan_light/ali_power_strip/ali_single_fire_switch`。〔文档依据 + 源码依据〕
2. **`fn_init` 签名**：V1.7 指南示例为 `bool fn_init(uint8_t lpn_num, uint8_t queue_size, pf_fn_cb_t pf_fn_cb)`；当前头文件为 `bool fn_init(uint8_t lpn_num, fn_params_t *pfn_params, pf_fn_cb_t pf_fn_cb)`。〔文档依据 + 源码依据〕
3. **旧文档仍含 2019 的工程/工具/目录描述**（如 `sdk/board/evb/...`、旧版 `mesh/lib`），与当前目录结构不一致。〔文档依据〕
4. **`flash_map.h` 文件内注释示例**仍为 256 KB（无 bank switch）与 1 MB（支持 bank switch）样例，但实际宏为 512 KB 布局；需注意不要被注释示例误导。〔源码依据〕
5. **`mem_config.h` 注释与宏不一致**：注释写“app global + ram code: 35K；Heap ON: 30K”，实际 `APP_GLOBAL_SIZE = 30*1024`、`HEAP_DATA_ON_SIZE = 65*1024 - APP_GLOBAL_SIZE = 35*1024`。〔源码依据〕

## 3. SDK 目录结构与关键路径

### 3.1 顶层结构

```text
sdk/bee2_mesh_sdk_v1.1.5/
├── board/evb/                    # 8 个 Keil 工程（3 个另有 GCC Makefile）
├── bin/                          # 公共预编译库与 default_bin 示例镜像
├── doc/                          # 通用 SDK 文档 + doc/mesh Mesh 文档与 CHM
├── inc/                          # BLE 协议栈/OS/外设/平台公共头文件
├── src/
│   ├── app/mesh/                 # Mesh SDK 主体
│   │   ├── stack/                # Mesh 协议栈头文件、模型、公共应用、Profile、芯片库
│   │   ├── device/               # mesh_device Demo
│   │   ├── light/                # mesh_light Demo
│   │   ├── provisioner/          # mesh_provisioner Demo
│   │   ├── ali_*/                # 5 个 Ali Demo
│   │   ├── group/                # Realtek 私有 Group 协议（TX/RX）
│   │   └── group_rcu/            # Group RCU 源码（无构建工程）
│   ├── app/...                   # 其他 BLE 应用/Profile（见 inc）
│   ├── mcu/                      # RTL8762C 外设/启动/系统
│   └── flash/                    # silent_dfu_flash 等
└── tool/                         # 版本生成、Flash 算法、打包/镜像处理工具
```

### 3.2 Mesh 关键路径

| 路径 | 内容 | 关键发现 | 等级 |
|---|---|---|---|
| `src/app/mesh/stack/inc/` | 核心协议栈 API 头文件（22 个） | 入口聚合头 `mesh_api.h`；包含 `mesh_node.h`、`mesh_provision.h`、`mesh_access.h`、`mesh_bearer.h`、`mesh_flash.h`、`configuration.h`、`directed_forwarding.h`、`subnet_bridge.h` 等 | 〔源码依据〕 |
| `src/app/mesh/stack/model/` | SIG/厂商模型源码与头文件 | 75 个 `.c`（含 `realtek/`、`ali/`），覆盖 Generic、Light、Scene、Scheduler、Time、Sensor、Health、DFU/Blob、DF/SBR/PRB/RPR 等 | 〔源码依据〕 |
| `src/app/mesh/stack/common/` | 公共应用封装与工具 | `mesh_sdk.c`、`light_*_app.c`、`generic_client_app.c`、`dfu_*_app.c`、`blob_client_app.c`、`rmt_prov_client_app.c`、`nlc_models.c`、`mp_cmd_parse.c` 等 | 〔源码依据〕 |
| `src/app/mesh/stack/profile/` | Mesh GATT Profile | `datatrans_*`、`ais_client`；Provision/Proxy 服务在 BLE SDK/库侧 | 〔源码依据〕 |
| `src/app/mesh/stack/module/fast_prov/` | Realtek Fast Provision | 私有快速配网源码，`FAST_PROV_ENABLE=0`（所有 8 个 Demo 默认关闭） | 〔源码依据〕 |
| `src/app/mesh/stack/gap/` | GAP Scheduler | Mesh 广播/扫描调度器接口 `gap_scheduler.h`；`gap_sched_cfg()` 在 `mesh_init()` 前调用 | 〔源码依据〕 |
| `src/app/mesh/stack/chips/rtl87x2c/lib/v1_0/` | Mesh 1.0 协议库与配置 | `mdk/{mesh,mesh_dev,mesh_prov}.lib`、`gcc/*.a`、`mesh_config.h` | 〔源码依据〕 |
| `src/app/mesh/stack/chips/rtl87x2c/lib/v1_1/` | Mesh 1.1 协议库与配置 | 当前所有工程使用；`mesh_config.h` 打开 `MESH_1_1_SUPPORT` | 〔源码依据〕 |
| `src/app/mesh/stack/chips/rtl87x2c/src/` | 芯片相关应用/Profile | `ota_server/client.c`、`dfu_server/client.c`、`ais_server.c`、`light_cwrgb_app.c`、`reset_watch_dog_timer.c` | 〔源码依据〕 |
| `src/app/mesh/stack/cmd/` | 串口 CLI 命令实现 | `mesh_cmd.c`、`client_cmd.c`、`test_cmd.c`；含 1.1 命令条件编译 | 〔源码依据〕 |
| `board/evb/*/` | 工程/板级配置 | `flash_map.h`、`mem_config.h`、`ftl_map.h`（provisioner 无）、`board.h`、`app.sct`、`mp.ini`、`otp_config.h` | 〔源码依据〕 |
| `doc/mesh/` | 当前 Mesh 文档 | V1.7 指南、V1.1 OTA 笔记、5 份模型/消息/GAP 应用笔记、CHM | 〔文档依据〕 |

### 3.3 源码与二进制库边界

- **二进制库**：`v1_1/mdk/mesh.lib`、`mesh_dev.lib`、`mesh_prov.lib`；`v1_1/gcc/mesh.a`、`mesh_dev.a`、`mesh_prov.a`（以及 `bin/` 下 `bee2_sdk.lib`、`gap_bt5.lib`、`gap_utils.lib`、`ROM.lib` 等）。
- **证据**：
  - `mesh_init`、`mesh_start`、`prov_init`、`access_send`、`cfg_server_reg`、`cfg_server_receive`、`blob_transfer_server_init` 等在 `src/app/mesh/**/*.c` 中搜索不到函数定义。〔源码依据〕
  - 在 `mesh_dev.lib` 二进制内容中可检出上述符号名（如 `mesh_init`、`cfg_server_reg`、`access_send`、`prov_init`、`blob_transfer_server_init`）。〔源码依据〕
- **源码开放范围**：核心 API 头文件、SIG/厂商模型（部分服务端模型仅库内实现，如 Configuration Server、Blob Transfer Server、Remote Provisioning Server/Client、Subnet Bridge Server、Directed Forwarding Server、Private Beacon Server）、公共应用封装、GATT Profile、芯片适配层、Demo 应用。
- **注意**：`stack/model` 中源码存在不代表默认已编译进某个 Demo 工程；每个 `.uvprojx` 只挑选部分模型 `.c` 文件参与编译。〔源码依据〕

### 3.4 构建系统与工具链现状

- Keil 工程：MDK5，`pCCUsed` 为 `V5.06 update 7 (build 960)`，输出名 `app`；`before_build_special.bat` 会调用 `tool/version_generation/GitGenerateVersion.sh` 重写 `inc/platform/version.h`。〔源码依据〕
- GCC：仅 `mesh_device`、`mesh_light`、`mesh_provisioner` 提供 `gcc/Makefile` 与 `app.ld`；Makefile 引用 `bin/rom_symbol_gcc.axf`，但 `bin/` 中**不存在**该文件，存在链接失败风险。〔源码依据 + 待确认〕
- 当前环境无 ARMCC/arm-none-eabi 工具链，未尝试构建。〔待确认〕
- `bin/default_bin/disable_bank_switch/` 是 256 KB 布局示例（`FLASH_SIZE=0x40000`，`BANK0_APP_SIZE=92 KB`），与 EVB 工程 512 KB/200 KB 布局不一致；不能直接当 Mesh EVB 镜像使用。〔源码依据〕

## 4. Demo 工程与源码梳理

### 4.1 8 个 Keil 工程总表

| # | 工程目录 | 工程文件 | Keil TargetName | 宏定义 | 角色 | Mesh 库 | 预包含 | 源文件数 | 1.1 开关 |
|---|---|---|---|---|---|---|---|---|---|
| 1 | `board/evb/mesh_device` | `mdk/mesh_device.uvprojx` | `mesh_device` | `MESH_DEVICE` | Device | `mesh_dev.lib` | `app_flags.h` | 39 | 开（EPA/PRB/RPR/SBR） |
| 2 | `board/evb/mesh_light` | `mdk/mesh_light.uvprojx` | `mesh_light` | `MESH_DEVICE` | Device | `mesh_dev.lib` | `app_flags.h` + `app_mesh_flags.h` | 56 | 关 |
| 3 | `board/evb/mesh_provisioner` | `mdk/mesh_provisioner.uvprojx` | `mesh_provisioner` | `MESH_PROVISIONER` | Provisioner | `mesh_prov.lib` | `app_flags.h` | 64 | 开（仅 EPA） |
| 4 | `board/evb/mesh_ali_light` | `mesh_ali_light.uvprojx` | `mesh_ali_light` | `MESH_DEVICE` | Device | `mesh_dev.lib` | `app_flags.h` + `app_mesh_flags.h` | 62 | 关 |
| 5 | `board/evb/mesh_ali_ctl_light` | `mesh_ali_ctl_light.uvprojx` | `mesh_ali_fan_light`（**与工程名不一致**） | `MESH_DEVICE` | Device | `mesh_dev.lib` | 同上 | 64 | 关 |
| 6 | `board/evb/mesh_ali_fan_light` | `mesh_ali_fan_light.uvprojx` | `mesh_ali_fan_light` | `MESH_DEVICE` | Device | `mesh_dev.lib` | 同上 | 63 | 关 |
| 7 | `board/evb/mesh_ali_power_strip` | `mesh_ali_power_strip.uvprojx` | `mesh_ali_strip`（**与工程名不一致**） | `MESH_DEVICE` | Device | `mesh_dev.lib` | 同上 | 58 | 关 |
| 8 | `board/evb/mesh_ali_single_fire_switch` | `single_fire_switch.uvprojx` | `single_fire_switch` | `MESH_DEVICE` | Device | `mesh_dev.lib` | 同上 | 36 | 关 |

> 表内源文件数、TargetName、宏、预包含、库均来自 `.uvprojx` 静态解析。〔源码依据〕  
> 公共库：所有工程还链接 `ROM.lib`、`bee2_sdk.lib`；除 `mesh_device` 链接 `gap_bt5.lib` 外，其余链接 `gap_utils.lib`。〔源码依据〕

### 4.2 各 Demo 功能与模型注册

#### 4.2.1 `mesh_device`
- 特征：`role=MESH_ROLE_DEVICE`，`relay=1`、`proxy=1`、`prov=1`、`udb=1`、`snb=1`、`bg_scan=1`、`flash=1`、`flash_rpl=1`、`fn=0`、`lpn=0`；1.1 打开时 `.prb=1`、`.private_proxy=1`、`.sbr=1`（`.df` 因应用开关为 0 不生效）。〔源码依据〕
- 资源：`dev_key_num=2`、`net_key_num=6`、`master_key_num=3`、`app_key_num=3`、`vir_addr_num=3`、`rpl_num=20`、`sub_addr_num=10`、`proxy_num=1`、`bridging_table_size=5`。〔源码依据〕
- 元素/模型：1 个 Element；注册 Health Server、Ping Control、Transport Ping/Pong、TP Control、DataTrans Server；`compo_data_page0_gen` 后 `mesh_init()`；注册 `device_info_cb`、`hb_cb`、`rpl_cb`。〔源码依据〕
- 1.1 条件块：`F_BT_MESH_1_1_MBT_SUPPORT=0`、`DFU=0`、`DF=0`，故 `blob_transfer_server_reg`、`blob_client_app_init`、`dfu_updater_models_init`、`df_cb_reg` 不参与编译。〔源码依据〕
- CLI：`app_task.c` 启动 `user_cmd_init("MeshDevice")`，命令实现分布于 `stack/cmd/mesh_cmd.c`、`device/device_cmd.c`、`stack/cmd/test_cmd.c`。〔源码依据〕
- 串口：`P3_0/P3_1`（`device/app_task.c` 的 `uart_init()` 中 `data_uart_init(P3_0, P3_1, app_send_uart_msg)`）；DLPS 默认 `ENABLE_DLPS=0`。〔源码依据〕

#### 4.2.2 `mesh_light`
- 特征：Device；`relay/proxy/prov/udb/snb/bg_scan/flash/flash_rpl=1`，`fn/lpn=0`；1.1 应用开关全关。〔源码依据〕
- 资源：`dev_key_num=1`、`net_key_num=3`、`app_key_num=3`、`vir_addr_num=3`、`rpl_num=20`、`sub_addr_num=10`、`proxy_num=1`。〔源码依据〕
- 模型：`light_init(LIGHT_TYPE)`，`LIGHT_TYPE` 默认 `LIGHT_CWRGB`，注册 Light Lightness / CTL / HSL / CTL+HSL 服务端及 Realtek 私有 `light_cwrgb` 服务端；另注册 Health Server、Ping/TP；`light_flash_restore()` 后再 `mesh_init()`。〔源码依据〕
- 私有 Group 协议：`GROUP_LIGHT_SUPPORTED=1`，工程包含 `group/group_receiver.c` 与 `light/group_light_app.c`，用于灯组接收/同步；`group_transmitter.c` 不在该工程中。〔源码依据〕
- 无 CLI（`app_task.c` 不调用 `user_cmd_init`）；`main.c` 中 `#if DLPS_EN` 相关代码存在，但 `DLPS_EN` 未在 `mesh_light` 工程任何头文件/宏中定义，按 C 预处理器规则按 0 处理（默认关闭 DLPS）。〔源码依据〕

#### 4.2.3 `mesh_provisioner`
- 特征：`role=MESH_ROLE_PROVISIONER`，`relay=1`、`proxy=1`、`lpn=2`、`prov=1`、`udb=0`、`snb=1`、`bg_scan=1`、`flash=1`、`flash_rpl=1`、`fn=0`。〔源码依据〕
- 资源：`dev_key_num=35`、`net_key_num=10`、`master_key_num=5`、`app_key_num=3`、`vir_addr_num=3`、`rpl_num=0`、`sub_addr_num=0`、`proxy_num=1`。〔源码依据〕
- 元素/模型：2 个 Element；`cfg_client_reg()`、Ping/TP、`generic_client_models_init()`、`light_client_models_init()`、DataTrans Client；`mesh_init()` 后设置 `mesh_node.node_state=PROV_NODE`，添加两套 NetKey/AppKey 并 `mesh_model_bind_all_key()`。〔源码依据〕
- 1.1 开关：仅 `F_BT_MESH_1_1_SUPPORT=1`、`F_BT_MESH_1_1_EPA_SUPPORT=1`；`PRB/MBT/DFU/RPR/SBR/DF` 均为 0，因此 `private_beacon_client_reg`、`directed_forwarding_client_reg`、`rmt_prov_client_init`、`subnet_bridge_client_reg`、`blob/dfu` 初始化代码不编译。〔源码依据〕
- CLI：`provisioner_cmd.c` 包含配网/配置/远程配网/Fast Prov 命令（后两者受条件编译控制）；GATT 侧注册 `prov_client`、`proxy_client`、`datatrans_client`（Fast Prov 客户端默认不注册）。〔源码依据〕

#### 4.2.4 Ali 系列工程
共同点：
- 均为 Device，`relay=1`、`proxy=1`、`prov=1`、`udb=1`、`snb=1`、`bg_scan=1`、`flash=1`、`flash_rpl=0`；`rpl_num=100`、`sub_addr_num=10`、`proxy_num=1`；`MESH_1_1_SUPPORT=0`。〔源码依据〕
- 配网能力：`PROV_CAP_STATIC_OOB`（Static OOB），算法 `PROV_CAP_ALGO_FIPS_P256_ELLIPTIC_CURVE`。各 Ali App 在 `PROV_CB_TYPE_AUTH_DATA` 中计算 `SHA256("<8位product_id>,<12位BD_ADDR>,<32位secret>")`，取前 16 字节调用 `prov_auth_value_set(auth_data, 16)`；secret/product_id 来自 `user_data_read_ali_secret_key()`/`user_data_read_ali_product_id()` 或 `ALI_SECRET_KEY`/`ALI_PRODUCT_ID` 默认值。〔源码依据：`ali_*/light_app.c` 或 `main_app.c`/`switch_app.c`、`light_config.h`〕
- 周期参数：`udb_interval=1`（switch 为 20）、`prov_interval=10`、`proxy_interval=10`、`identity_interval=20`（单位 100 ms）。〔源码依据〕
- 使用 Ali 私有模型 `MESH_MODEL_ALI_VENDOR_SERVER`（Model ID `0x000001A8`）；Ali 灯类工程（`ali_light/ali_ctl_light/ali_fan_light/ali_strip`）`MESH_ALI_CERTIFICATION=0`（`single_fire_switch` 无该配置头）。〔源码依据〕

差异：

| 工程 | 元素数 | 模型/业务 | 其他 |
|---|---|---|---|
| `mesh_ali_light` | 1 | `light_init(LIGHT_CWRGB)` + `ali_server_models_init(0)`；Health Server | 与 `mesh_light` 类似，但用 Ali vendor model 替代 Group 协议；`app_task.c` 事件队列含 `FAST_PROV_MSG_NUM` 条件项〔源码依据〕 |
| `mesh_ali_ctl_light` | 2 | 调用 `ali_ctl_light_app.c` 内自定义 `light_ctl_server_models_init(0)`（色温灯）；工程显式将公共 `light_ctl_server_app.c`、`light_hsl_server_app.c`、`light_cwrgb_server_app.c`、`light_ctl_hsl_server_app.c` 的 `IncludeInBuild` 置 0，避免重复定义 | `fn=1`；`app_key_num=5`；工程名与 TargetName 不一致〔源码依据〕 |
| `mesh_ali_fan_light` | 2 | `light_init(LIGHT_CWRGB)` + `fan_server_models_init(1)`（风扇模型在 Element 1） | `fn=1`；`app_key_num=3`〔源码依据〕 |
| `mesh_ali_power_strip` | 1 | `strip_server_models_init(0)`（排插模型）；`light_init` 被注释 | `fn=1`；工程仍编译了 Light CTL/HSL/Lightness 等模型 `.c`，但未注册〔源码依据 + 待确认〕 |
| `mesh_ali_single_fire_switch` | 1 | `switch_server_models_init()`（开关模型）；`health_server`；注释掉 DFU/Ping/TP | `fn=0`；`DLPS_EN=1`（8 个工程中唯一默认开启 DLPS 的）；工程排除了 `generic_default_transition_time_server.c`；工程文件名 `single_fire_switch.uvprojx`〔源码依据〕 |

### 4.3 `group_rcu` 与 Group 协议

- `src/app/mesh/group_rcu/` 含 15 个文件（`main.c`、`app_task.c`、`rcu_app.c`、`key_module/`、`led_module/`、`bat_module/`、`rcu_swtimer.c` 等），**没有任何 `.uvprojx`/Makefile 构建工程**。〔源码依据〕
- `main.c` 的 `mesh_stack_init()` 只调用 `gap_sched_cfg()` 与 `mesh_init()`；源码中**未发现** `mesh_node_cfg()`、`mesh_element_create()`、模型注册、`device_uuid_set()`、`prov_params_set()`、`compo_data_page0_gen()`，也**未找到 `prov_cb` 函数定义**（仅在 `rcu_app.h` 有声明）。`rcu_app.c` 在 GAP 就绪后调用 `group_transmitter_init()`。〔源码依据〕
- 结论：`group_rcu` 很可能是旧版遗留/未完成源码，当前无法直接按标准流程编译成可配网节点；若后续需要 RCU，需补齐节点配置、模型注册、配网回调与工程文件。〔待确认〕
- Group 协议为 Realtek 私有广播组控/同步协议（`src/app/mesh/group/group.h`：`GROUP_MSG_TYPE_CFG/CTL/SYNC`，发送 3 次，支持 relay/sync）；发布说明 V0.9.3 提到“Group protocol support relay and sync”，V0.9.7 提到“Fix group rcu hardfault issue”。〔源码依据 + 文档依据〕

## 5. Mesh 协议栈初始化流程

> 以下调用顺序来自 Demo 源码；`mesh_init()` / `mesh_start()` 内部实现位于二进制库，内部细节标〔待确认〕。

### 5.1 启动总流程（以 `mesh_device` 为例）

1. `main()`：`srand(random_seed_value)` → `board_init()` → `driver_init()` → `le_gap_init(APP_MAX_LINKS)` → `gap_lib_init()` → `app_le_gap_init()` → `app_le_profile_init()` → `mesh_stack_init()` → `pwr_mgr_init()` → `task_init()` → `os_sched_start()`。〔源码依据：`src/app/mesh/device/main.c`〕
2. `app_task_init()` 创建名为 `"app"` 的任务：`APP_TASK_STACK_SIZE = 256 * 10`（`os_task.h` 说明单位为字节，即 2560 字节），优先级 1。〔源码依据：`device/app_task.c`、`inc/os/os_task.h`〕
3. `app_main_task()`：
   - 创建 IO 队列（32 项 × `sizeof(T_IO_MSG)`）与事件队列（`0x20 + 0x20 + MESH_INNER_MSG_NUM` = 80 项 × `uint8_t`）；
   - `gap_start_bt_stack(evt_queue, io_queue, MAX_NUMBER_OF_GAP_MESSAGE)`；
   - `mesh_start(EVENT_MESH=0x80, EVENT_IO_TO_APP, evt_queue, io_queue)`；
   - `uart_init()`、`user_cmd_init("MeshDevice")`；
   - 死循环接收事件：`EVENT_IO_TO_APP` → `app_handle_io_msg()`；`EVENT_MESH` → `mesh_inner_msg_handle(event)`；其他 → `gap_handle_msg(event)`。〔源码依据：`device/app_task.c`〕

### 5.2 `mesh_stack_init()` 典型步骤（`mesh_device`）

| 步骤 | 调用 | 作用 | 证据 |
|---|---|---|---|
| 1 | 日志级别配置 | 关闭 BLE 低层 TRACE/INFO，配置 Mesh 日志级别 | `device/main.c` |
| 2 | `mesh_sdk_version()` | 打印 SDK 版本并调用 `mesh_version_check(VERSION_BUILD_STR, VERSION_GCID)` 校验 SDK 与库兼容性 | `stack/common/mesh_sdk.c` |
| 3 | `plt_srand(platform_random(0xffffffff))` | 为协议栈提供随机种子 | `device/main.c` |
| 4 | `gap_sched_params_set(GAP_SCHED_PARAMS_DEVICE_NAME/APPEARANCE)` | 设置设备名（`"Mesh Device"`）与外观 | `device/main.c` |
| 5 | `gap_get_param(GAP_PARAM_BD_ADDR, bt_addr)` + `device_uuid_set(dev_uuid)` | 以 BD_ADDR 构造 16 字节 Device UUID | `device/main.c` |
| 6 | `prov_params_set(PROV_PARAMS_CALLBACK_FUN, prov_cb, sizeof(prov_cb))` | 注册配网回调 | `device/main.c` |
| 7 | `mesh_node_cfg(features, &node_cfg)` | 写入节点角色/特性/资源上限并分配资源 | `device/main.c`、`mesh_node.h` |
| 8 | `mesh_element_create(GATT_NS_DESC_UNKNOWN)` | 创建 Element 0 | `device/main.c` |
| 9 | 模型注册（Health、Ping、TP、DataTrans 等） | 向 Element 注册模型 | `device/main.c` |
| 10 | `compo_data_page0_gen(&header)` | 生成 Composition Data Page 0 | `device/main.c` |
| 11 | `mesh_init()` | 初始化协议栈（内部：节点状态/密钥/Flash 恢复/承载/服务/配网等，具体顺序库内实现） | `device/main.c`；内部〔待确认〕 |
| 12 | `device_info_cb_reg()`、`hb_init()`、`rpl_cb_reg()`（及条件 `df_cb_reg()`） | 注册邻居信息、Heartbeat、RPL、DF 回调 | `device/main.c` |

### 5.3 其他 Demo 的差异

- `mesh_provisioner`：在 `mesh_init()` **之后**设置 `mesh_node.node_state = PROV_NODE`、`mesh_node.unicast_addr = bt_addr[0] % 99 + 1`，调用 `net_key_add(0, ...)`、`app_key_add(...)`、`mesh_model_bind_all_key()`，再注册 `device_info_cb/hb_init`。〔源码依据：`provisioner/main.c`〕
- `mesh_light`：先 `light_flash_restore()`，再 `mesh_init()`；若恢复失败且 `NODE_DEFAULT_CONFIG` 打开则进入测试配置分支；`mesh_init()` 前设置 `LIGHT_TYPE` 对应模型；开启 `GROUP_LIGHT_SUPPORTED` 时在启动/断开/配网事件中驱动 `group_light_init/sync`。〔源码依据：`light/main.c`、`light/light_app.c`〕
- Ali 工程：`mesh_init()` 前调用 `light_flash_restore()` / `switch_flash_restore()`；Ali 工程在 `mesh_node_cfg` 后额外设置 `net_trans_count=5`、`relay_retrans_count=5`、`trans_retrans_count=7` 及 `beacon_cfg`/`mesh_service_adv_cfg` 重传参数（`ali_light` 中可见）；`ali_ctl_light/ali_fan_light/ali_strip` 在 `mesh_init()` 后调用 `fn_init(&fn_params)`。〔源码依据〕
- `group_rcu`：只调用 `gap_sched_cfg()` + `mesh_init()`，无节点配置与模型注册（见 4.3）。〔源码依据〕

### 5.4 初始化流程相关的关键观察

- **`mesh_node_cfg()` 必须在 `mesh_init()` 之前、`mesh_element_create()` 之前调用**（Demo 均如此；头文件说明其负责分配资源）。〔源码依据〕
- **`mesh_flash_restore_node_state()` 要求在所有模型注册之后调用**（`mesh_flash.h` 注释明确 `!!!Attention`），可在 `mesh_init()` 前提前获取节点状态。〔源码依据〕
- **`mesh_start()` 必须在 BLE GAP 栈启动之后调用**，并传入事件队列与应用队列；Mesh 内部事件通过 `EVENT_MESH` 回到应用任务处理。〔源码依据〕
- **`mesh_init()` 是否会自动注册 Configuration Server、Subnet Bridge Server、Private Beacon Server 等库内模型**：源码中 `cfg_server_reg()` 注释写明“It is invoked by the stack itself”；但 `subnet_bridge_server_reg()` / `private_beacon_server_reg()` 未在 Demo 中显式调用，是否由库按特性自动注册无法从源码确认。〔源码依据 + 待确认〕

## 6. Provisioning、Configuration、Model 功能支持情况

### 6.1 Provisioning（配网）

| 能力 | 支持情况 | 证据 | 等级 |
|---|---|---|---|
| Device / Provisioner 双角色 | 支持；分别由 `mesh_dev.lib` / `mesh_prov.lib` 与 `MESH_ROLE_DEVICE` / `MESH_ROLE_PROVISIONER` 体现 | `mesh_node.h`、`provisioner/main.c`、工程库 | 〔源码依据〕 |
| PB-ADV | 支持（`MESH_PB_ADV=1`、`provision_adv.h`、`pb_adv_link_open` 等） | `v1_1/mesh_config.h`、`provisioner_app.c` | 〔源码依据〕 |
| PB-GATT | 支持（`MESH_BEARER_GATT=1`、`MESH_DEVICE_PROV_PROXY_CTX_CNT=1`、`prov_client_add`/`proxy_client_add`） | `mesh_config.h`、`provisioner/main.c` | 〔源码依据〕 |
| 配网承载并行数 | Device `MESH_DEVICE_PROV_CTX_CNT=1`；Provisioner `MESH_PROVER_PROV_CTX_CNT=2`（PB-GATT 上下文分别为 1/2） | `v1_1/mesh_config.h` | 〔源码依据〕 |
| OOB 能力 | 支持 No OOB、Static OOB、Output OOB、Input OOB 能力字段与流程；`mesh_device`/`mesh_light` 为 No OOB；Ali 工程为 Static OOB 并实现 SHA256 派生 16 字节认证值；Provisioner 回调中 Static OOB 输入示例被注释（默认 No OOB） | `mesh_provision.h`、各 `main.c`、Ali `light_app.c`、`provisioner_app.c` | 〔源码依据〕 |
| EPA（Enhanced Provisioning Authentication） | 协议库与头文件支持（`MESH_EPA`、`PROV_CAP_ALGO_BTM_ECDH_P256_HMAC_SHA256_AES_CCM`）；`mesh_device` 与 `mesh_provisioner` 打开；Ali/light 关闭 | `mesh_provision.h`、`device/app_mesh_flags.h`、`provisioner/app_mesh_flags.h` | 〔源码依据〕 |
| Remote Provisioning (RPR) | 协议库支持（`MESH_RPR`、`remote_provisioning.h`、`rmt_prov_*` API）；`mesh_device` 应用开关为 1 但源码未显式注册 `rmt_prov_server_reg`；`mesh_provisioner` 应用开关为 0，客户端命令不编译 | `mesh_config.h`、`remote_provisioning.h`、`device/main.c`、`provisioner/app_mesh_flags.h` | 〔源码依据 + 待确认〕 |
| Fast Provision（Realtek 私有） | 源码存在（`stack/module/fast_prov/`、`profile/fast_prov_*`）；所有 8 个 Demo `FAST_PROV_ENABLE=0` | `mem_config.h`、`fast_prov.h` | 〔源码依据〕 |
| Unprovisioning（PB-GATT 取消配网） | 头文件含 `UNPROV_CMD`，但 `MESH_UNPROVISIONING_SUPPORT=0`，默认关闭 | `v1_1/mesh_config.h`、`mesh_provision.h` | 〔源码依据〕 |
| 配网示例数据 | `MESH_PROVISIONING_SAMPLE_DATA=0`，默认关闭 | `v1_1/mesh_config.h` | 〔源码依据〕 |
| 配网超时参数 | PB Generic 30 s、PB-ADV Link Idle 80 s、PB-ADV Retry 200 ms、配网协议超时 60 s | `v1_1/mesh_config.h` | 〔源码依据〕 |
| 配网静态密钥 | `mesh_config.h` 内置 `MESH_DEVICE_PUBLIC_KEY/PRIVATE_KEY/RANDOM`、`MESH_PROVISIONER_*`、NetKey/AppKey 等测试密钥 | `v1_1/mesh_config.h` | 〔源码依据〕（量产安全风险见第 8 节） |

配网回调 `prov_cb_type_t` 覆盖：PB-ADV 链路状态、UNPROV、START、PATH_CHOOSE、PUBLIC_KEY、AUTH_DATA、RANDOM、COMPLETE、FAIL、PROV；失败类型覆盖承载丢失/超时/空闲、流程超时/异常。〔源码依据：`mesh_provision.h`〕

### 6.2 Configuration（配置模型）

- **Configuration Server**：在二进制库内实现；`configuration.h` 声明 `cfg_server_reg()`、`cfg_server_receive()`、`cfg_server_resp_with_seg_msg()`、`cfg_server_set_net_trans()`，并提供全局 `mesh_model_info_t cfg_server`，允许应用挂接 `model_receive` 做“peek”。〔源码依据〕
- **Configuration Client**：源码 `stack/model/configuration_client.c`，由 `mesh_provisioner` 注册（`cfg_client_reg()`）。〔源码依据〕
- **支持的消息**（`configuration.h` 中 opcode 定义，覆盖 Mesh 1.0/1.1 配置模型）：AppKey Add/Update/Delete/Get/List/Status、Composition Data Get/Status、Beacon Get/Set/Status、Default TTL Get/Set/Status、Friend Get/Set/Status、Proxy Get/Set/Status、Key Refresh Phase Get/Set/Status、Model Pub Get/Set/Status/VA Set、Model Sub Add/Delete/Delete All/Overwrite/Status/VA Add/VA Delete/VA Overwrite、Net Trans Get/Set/Status、Relay Get/Set/Status、SIG/Vendor Model Sub Get/List、LPN PollTimeout Get/Status、Heartbeat Pub/Sub Get/Set/Status、Model App Bind/Unbind/Get/Status、NetKey Add/Delete/Get/List/Status/Update、Node Identity Get/Set/Status、Node Reset/Status、SIG/Vendor Model App Get/List。〔源码依据〕
- **配置模型使用 AppKey 的非规范行为**：`MESH_CONFIGURATION_MODEL_USE_APP_KEY=1`，注释明确 “violate the spec to use app key”；并需同时设置 `mesh_node.features.cfg_model_use_app_key`。〔源码依据〕
- **Key Refresh / IV Update / RPL / Heartbeat / Friendship** 等状态与配置能力在头文件与库中均有接口；实际互操作性需实测。〔源码依据 + 待确认〕

### 6.3 Model 支持概览

- 模型头文件共定义 **79 个 Model ID**（SIG + Realtek/Ali 厂商模型），覆盖：
  - Generic：OnOff、Level、Default Transition Time、Power OnOff、Power Level、Battery、Location、Admin/Manufacturer/User/Client Property、Property Client；
  - Lighting：Light Lightness、Light CTL、Light HSL、Light XYL、Light LC、Light CWRGB（Realtek 私有）；
  - 时间/场景：Time、Scene、Scheduler；
  - Sensor / Health；
  - Mesh 1.1 / OTA：Blob Transfer、Firmware Update、Firmware Distribution、Remote Provisioning、Private Beacon、Subnet Bridge、Directed Forwarding；
  - Realtek 私有：Ping Control、TP Control、DataTrans、Switch、Light CWRGB；
  - Ali 私有：Ali Vendor Server/Client；
  - NLC：ALS/BLC/BSS/DIC/ENM/OCS（`stack/common/nlc_models.c`，基于 Sensor/Scene/Generic Level/Light LC/Lightness/CTL/HSL 组合）。
- **源码完整性差异**：
  - 有源码：绝大多数 SIG 模型服务端/客户端、Ali/Realtek 私有模型、NLC 封装、Configuration Client、Private Beacon Client、Subnet Bridge Client、Directed Forwarding Client、Blob Transfer Client、Firmware Distribution Client、Firmware Update Server/Client。
  - 仅库内实现（`stack/model` 无对应 `.c`）：Configuration Server、Blob Transfer Server、Firmware Distribution Server、Remote Provisioning Server/Client、Subnet Bridge Server、Directed Forwarding Server、Private Beacon Server。〔源码依据 + 待确认（通过符号与文件缺失判断）〕
- 每个 Demo 实际注册的模型仅为子集，详见 [已有功能清单](computer:///workspace/RTL8762C_BLE_Mesh-woemru4l/docs/mesh-research/03-已有功能清单.md)。〔源码依据〕

## 7. Flash、RAM 与协议栈资源限制

### 7.1 Flash 布局（8 个 EVB 工程一致）

来源：`board/evb/*/flash_map.h`（8 个文件 MD5 相同 `596751a5e974d41f06cf4e052436715a`）。〔源码依据〕

| 区域 | 起始地址 | 大小 | 说明 |
|---|---:|---:|---|
| Flash 总量 | `0x00800000` | 512 KB | `FLASH_SIZE=0x80000` |
| Reserved | `0x00800000` | 4 KB | |
| OEM CFG | `0x00801000` | 4 KB | |
| OTA Bank0 | `0x00802000` | 248 KB | 仅 Bank0，`OTA_BANK1_SIZE=0`（不支持 bank 切换） |
| ├ OTA Header | `0x00802000` | 4 KB | |
| ├ ROM Patch | `0x00803000` | 40 KB | |
| ├ Secure Boot (FSBL) | `0x0080D000` | 4 KB | |
| └ App | `0x0080E000` | 200 KB | `BANK0_APP_ADDR/SIZE`；链接脚本以 `BANK0_APP_SIZE` 限制 |
| FTL | `0x00840000` | 32 KB | 共享持久化区 |
| OTA TMP | `0x00848000` | 200 KB | OTA 临时区；结束地址 `0x0087A000` |
| 已分配合计 | — | 488 KB | Reserved/OEM 8 KB + Bank0 248 KB + FTL 32 KB + OTA TMP 200 KB |
| 末尾未分配 | `0x0087A000` | 24 KB | 至 Flash 末尾 `0x00880000`，`flash_map.h` 中未定义对应区段〔源码依据〕 |

> 注：`flash_map.h` 顶部注释中的 256 KB/1 MB 示例与宏定义不一致；`bin/default_bin/disable_bank_switch/flash_map.h` 是 256 KB 布局（Bank0 140 KB、App 92 KB、FTL 16 KB、OTA TMP 92 KB），与 EVB 512 KB 布局不匹配。`flash_map.h` 注释要求与 `flash map.ini` 一起由 `FlashMapGenerateTool` 生成，但仓库未提供该工具。〔源码依据 + 待确认〕

### 7.2 FTL 布局

来源：`board/evb/{mesh_device,mesh_light,ali_*}/ftl_map.h`（7 个工程；`mesh_provisioner` 无该文件）。〔源码依据〕

- FTL 物理 32 KB；逻辑容量约 `(32K - 4K)/2 = 14 KB`；BT 栈默认占用前部约 3 KB；`ftl_save/ftl_load` 的 offset 从 0 开始（已扣除 BT 栈占用），可用约 11 KB。〔源码依据：`ftl_map.h` 注释〕
- Mesh 栈：`FTL_MAP_MESH_STACK_OFFSET=0`，`SIZE=1800`（`mesh_node.flash_offset/flash_size` 默认 0/1800）。〔源码依据〕
- Dimmable Light：offset `1900`，size `100`（1800~1900 留 100 字节间隙）。〔源码依据〕
- Mesh DFU Updater：offset `2000`，size `sizeof(dfu_updater_nvm_info_t)`；该类型仅在 `F_BT_MESH_1_1_DFU_SUPPORT=1` 且 `DFU_UPDATER_SUPPORT_POWER_OFF_GO_ON=1` 时于 `dfu_updater_app.c` 中定义（头文件默认 `DFU_UPDATER_SUPPORT_POWER_OFF_GO_ON=0`），默认 Demo 未启用 DFU 1.1，实际占用为 0/不可用。〔源码依据〕
- 注意：`mesh_provisioner` 没有 `ftl_map.h`，但其 `mesh_node.flash_size` 仍使用 `mesh_config.h` 默认 1800 与 `mesh_node.flash_offset` 默认值（头文件注释），需在集成时确认。〔源码依据 + 待确认〕

### 7.3 RAM 布局

来源：`board/evb/*/mem_config.h`、`board/evb/*/mdk/app.sct`、`board/evb/*/gcc/app.ld`、`board/evb/*/*.uvprojx`。〔源码依据〕

- 芯片 IRAM：`0x20000000`，大小 `0x20000`（128 KB）；数据 RAM 112 KB + Patch RAM 16 KB（`mem_config.h` 注释）。
- 数据 RAM 预算：
  - 保留给 ROM/Patch：31 KB（固定），起始 `0x20000000`；
  - App 全局变量 + RAM code：`APP_GLOBAL_SIZE = 30 KB`，起始 `0x00207C00`（`0x200000 + 31*1024`）；
  - Heap：`HEAP_DATA_ON_SIZE = 65 KB - 30 KB = 35 KB`，紧随 App 全局区；
  - `UNINIT_RAM`：`0x00217F00`，长度 256 B（GCC `app.ld`）；
  - `SHARE_CACHE_RAM_SIZE = 0`（`CACHE_DATA_ON` 在 `0x0021C000`，长度 0）；
  - Patch RAM：16 KB（固定，注释）。
- `app.sct` 通过 `ScatterAssert` 检查 `RAM_DATA_ON + OVERLAY_A/B/C <= APP_GLOBAL_SIZE`；`app.ld` 使用 `APP_DATA_ON`/`HEAP_DATA_ON`/`UNINIT_RAM`/`CACHE_DATA_ON` 分段。〔源码依据〕
- 注释与宏不一致（见 2.3）：注释 35K App + 30K Heap，实际 30K App + 35K Heap；后续调整 `APP_GLOBAL_SIZE` 时需保证 `APP_GLOBAL_SIZE + HEAP_DATA_ON_SIZE = 65 KB`。〔源码依据〕

### 7.4 任务、队列与协议栈缓存

| 项目 | 配置值 | 位置 | 等级 |
|---|---|---|---|
| App 任务栈 | `256 * 10` = 2560 字节（按 `os_task.h` 注释单位为字节） | `device/app_task.c` 等 | 〔源码依据〕 |
| App 任务优先级 | 1 | 同上 | 〔源码依据〕 |
| IO 队列 | 32 项 × `sizeof(T_IO_MSG)` | 同上 | 〔源码依据〕 |
| 事件队列 | `32 + 32 + MESH_INNER_MSG_NUM(16)` = 80 项 × 1 字节（light 在开启 Fast Prov 时另加 `FAST_PROV_MSG_NUM`） | 同上 | 〔源码依据〕 |
| Mesh 内部消息数 | `MESH_INNER_MSG_NUM=16` | `v1_1/mesh_config.h` | 〔源码依据〕 |
| 网络层重复包缓存 | `MESH_NET_MSG_CACHE_SIZE=30` | 同上 | 〔源码依据〕 |
| 传输层分片缓存 | `MESH_TRANS_SEG_MSG_CACHE_SIZE=20` | 同上 | 〔源码依据〕 |
| 传输发送队列 / 接收上下文 | `MESH_TRANS_TX_QUEUE_SIZE=3` / `MESH_TRANS_RX_CTX_COUNT=2` | 同上 | 〔源码依据〕 |
| 传输分片信用 | `MESH_TRANS_TX_SEG_CREDIT=3` | 同上 | 〔源码依据〕 |
| 代理 SAR 缓冲 | `MESH_PROXY_SAR_BUFFER_LEN=65` 字节，超时 20 s | 同上 | 〔源码依据〕 |
| 配网上下文 | Device 1 / Provisioner 2（PB-ADV）；Proxy 配网上下文 1 / 2 | 同上 | 〔源码依据〕 |
| 友谊订阅列表 | `MESH_FRIENDSHIP_SUB_LIST_SIZE=10` | 同上 | 〔源码依据〕 |
| Directed Forwarding 路径 | `MESH_DF_NODE_PATHS=20`、`DF_RELAY_PATHS=20`、`DF_PROXY_PATHS=20`、`DF_DEPENDENT_ADDR_SIZE=10`、`DF_NON_FIXED_PATH_SIZE=30`；Device `df_fixed_path_size=5` | 同上、`device/main.c` | 〔源码依据〕 |
| Remote Provisioning | `MESH_RMT_PRO_SERVER_UNPRO_DEVICE_NUM=3` | 同上 | 〔源码依据〕 |
| 序列号步进 | `MESH_SEQ_NUM_STEP=100`；TTL 默认 7、最大 0x7F | 同上 | 〔源码依据〕 |
| NLC 模型资源建议 | 注释要求：NetKey ≥2、AppKey ≥3、RPL ≥32（BLC 要求 RPL ≥255、sub addr ≥32）、每链路 proxy filter ≥8、NMC ≥64 | `stack/common/nlc_models.c` 顶部注释 | 〔源码依据（注释）〕 |

### 7.5 节点资源上限（`mesh_node_cfg_t`，Demo 配置对比）

| 参数 | mesh_device | mesh_light | mesh_provisioner | ali_light | ali_ctl_light | ali_fan_light | ali_power_strip | single_fire_switch |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `dev_key_num` | 2 | 1 | 35 | 1 | 1 | 1 | 1 | 1 |
| `net_key_num` | 6 | 3 | 10 | 3 | 3 | 3 | 3 | 3 |
| `master_key_num` | 3 | —（未显式设置） | 5 | — | — | — | — | — |
| `app_key_num` | 3 | 3 | 3 | 3 | 5 | 3 | 3 | 3 |
| `vir_addr_num` | 3 | 3 | 3 | 3 | 3 | 3 | 3 | 3 |
| `rpl_num` | 20 | 20 | 0 | 100 | 100 | 100 | 100 | 100 |
| `sub_addr_num` | 10 | 10 | 0 | 10 | 10 | 10 | 10 | 10 |
| `proxy_num` | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 |
| `bridging_table_size` | 5（SBR 开） | — | 5（条件未开） | — | — | — | — | — |
| `df_fixed_path_size` | 5（DF 关） | — | 5（DF 关） | — | — | — | — | — |

> 未显式设置的字段按 C 结构体初始化规则为 0，由协议栈决定默认值（例如 `master_key_num` 为 0 时内部如何处理，库内实现〔待确认〕）。〔源码依据 + 待确认〕

### 7.6 资源限制小结

- **Flash**：应用可用 200 KB；当前 8 个 Demo 未编译、无 map，无法给出代码体积余量；模型全量编译与 DFU/OTA 叠加时需要重新评估。〔待确认〕
- **RAM**：App 全局区 30 KB + Heap 35 KB；Mesh 协议栈与模型运行时内存从 Heap 分配（发布说明 V1.1.5 提到默认改用 `os_mem_zalloc`），节点资源表、NMC/TSMC 缓存、传输队列、配网上下文均计入 Heap；实际峰值未测。〔源码依据 + 待确认〕
- **协议栈硬限制**：单代理服务器（`proxy_num` 仅支持 1，头文件注释）、单节点单 Mesh 实例、`MESH_INNER_MSG_NUM=16`、传输层最多 2 个并发重组上下文/3 个发送队列、PB-ADV 设备 1 个/配网器 2 个上下文等。若后续架构需要多链路/多配网并发，必须优先评估这些上限。〔源码依据〕
- **NLC 与 DF 的资源要求较高**（RPL 255、路径表 20×3 等），当前 Demo 未启用，后续引入前需做内存预算与实测。〔源码依据 + 待确认〕

## 8. 风险、缺失资料与待确认项

### 8.1 已确认风险/缺口（源码依据）

1. **核心协议栈闭源二进制**：无法审计内部实现；SDK 与库版本兼容依赖 `mesh_version_check()`；升级库需同步头文件与版本。
2. **工程 TargetName 与工程名不一致**：`mesh_ali_ctl_light.uvprojx` 的 TargetName 为 `mesh_ali_fan_light`；`mesh_ali_power_strip.uvprojx` 为 `mesh_ali_strip`；`mesh_ali_single_fire_switch` 工程文件为 `single_fire_switch.uvprojx`。自动化构建/下载脚本若按工程名匹配会出错。
3. **`group_rcu` 无工程且初始化不完整**：缺 `mesh_node_cfg`、模型注册、`prov_cb` 定义等，不能直接作为可运行节点。
4. **`default_bin` 与 EVB Flash 布局不一致**：`bin/default_bin/disable_bank_switch` 为 256 KB/App 92 KB 布局，而 EVB 为 512 KB/App 200 KB；烧录/合并镜像时必须使用与 EVB 匹配的 `flash_map.h` / `flash map.ini`，且仓库缺 `FlashMapGenerateTool`。
5. **GCC 构建缺 `bin/rom_symbol_gcc.axf`**：3 个 GCC Makefile 均引用该文件，仓库中不存在；GCC 构建大概率无法直接完成。
6. **构建脚本会改写版本头**：`before_build_special.bat` 调用 `GitGenerateVersion.sh` 覆盖 `inc/platform/version.h`，需注意 CI/版本管理影响。
7. **Demo 内置固定测试密钥**：`mesh_config.h` 内含固定 Device/Provisioner 公私钥、随机数、NetKey/AppKey、UUID、IV Index、单播地址等，仅适合评测，不可直接用于量产安全方案。
8. **默认 Demo 未开启 Mesh 1.1 OTA/DFU/MBT/DF**：虽然库支持，但 8 个工程的应用层开关均为 0（`mesh_device` 的 MBT/DFU/DF=0，`mesh_provisioner` 除 EPA 外全 0），需要修改 `app_mesh_flags.h` 并重新验证。
9. **Ali 工程包含未注册模型源码**：如 `mesh_ali_power_strip` 工程仍编译 Light CTL/HSL/Lightness 等模型，增加代码体积但未注册；是否影响链接/体积需编译确认。
10. **`mesh_config.h` 中 `MESH_DEVICE_PROV_CTX_CNT` 等为编译期宏**：`MESH_PARAM_CONFIGURABLE=0`，若需运行时配置需重新评估库支持（头文件有 `#if MESH_PARAM_CONFIGURABLE` 分支但默认关闭）。

### 8.2 待确认项（需后续编译/运行/硬件验证）

- 8 个工程在 Keil MDK5 + ARMCC V5.06 下的实际编译结果、Flash 占用、RAM 占用与 Heap 余量。
- `mesh_init()` 内部自动注册哪些库内模型（Configuration Server / Subnet Bridge Server / Private Beacon Server / RMT Prov Server），以及 `mesh_node_cfg` 字段缺省时的实际行为。
- `mesh_device` 打开 `F_BT_MESH_1_1_RPR_SUPPORT=1` 但未调用 `rmt_prov_server_reg()` 时，Remote Provisioning Server 是否可用。
- Ali 工程 Static OOB 的量产密钥管理：`user_data_read_ali_secret_key()`/`ALI_SECRET_KEY` 的来源、存储安全性与产线注入方式。
- `mesh_light` 中 `DLPS_EN` 未定义（按 0 处理）时的默认行为及功耗影响；`single_fire_switch` 开启 `DLPS_EN=1` 后的实际功耗与稳定性；Ali light/ctl/fan/strip 的 `LIGHT_DLPS_EN=0` 配置是否满足产品低功耗要求。
- 各 Demo 的 `mesh_node` 未显式字段（如 `master_key_num=0`、`dependent_addr_size=0`）在库内的默认值与资源分配。
- 旧版 2019 文档中与当前实现不同的 API（如 `fn_init`）是否仍有调用方遗留。

### 8.3 资料缺失记录

- 仓库未提供 `FlashMapGenerateTool`、`MPTool`、`PackTool`、`SWDTool`（`tool/` 下仅见版本生成、Flash 算法、打包辅助脚本/可执行文件等）。
- `bin/rom_symbol_gcc.axf` 缺失。
- `doc/readme/` 为空目录。
- 未发现现有 `.map`/`.axf`/构建日志；无法基于已有产物做体积分析。
- CHM（`doc/mesh/Bee2_SDK_Mesh.chm`）未解析；本报告 API 以头文件源码为准。

## 9. 对后续阶段的输入建议

1. **以 `sdk/bee2_mesh_sdk_v1.1.5/` 为唯一代码基线，以 `doc/mesh/` V1.7/V1.1 文档为文档基线**；废弃基于 2019 文档的“仅 Mesh 1.0”前提。
2. 架构设计前先确定**目标角色与 1.1 特性组合**：Device vs Provisioner、是否启用 EPA/PRB/RPR/SBR/DF/MBT/DFU；据此评估 `mesh_dev.lib`/`mesh_prov.lib` 与 `app_mesh_flags.h`、资源表、Flash 布局。
3. 若需要网关/多节点配网，优先评估 `mesh_provisioner`（35 个 DevKey、2 个配网上下文、CLI/GATT 客户端）；若需要灯控，评估 `mesh_light` 或 Ali 灯工程，并明确是否保留私有 Group 协议。
4. 若需要 Mesh OTA/DFU，需在应用层打开 `F_BT_MESH_1_1_MBT_SUPPORT`/`DFU_SUPPORT`，并评估 200 KB App 空间、FTL 的 DFU updater 分区以及 OTA TMP 200 KB 的约束；具体流程参考 `doc/mesh/Mesh OTA Application Note`（V1.1）。
5. 在进入详细设计前，建议安排一次**可编译环境验证**（Keil 或补齐 GCC 依赖）与**最小上板验证**（device + provisioner 配网、配置、模型收发），用 `.map` 与实测数据替换本报告中的资源估算与〔待确认〕项。
6. 对 `group_rcu` 不要直接作为交付基础；若产品需要 RCU，需先补齐工程与初始化流程，或重新基于 `mesh_device`/`mesh_provisioner` 框架设计。

## 附录 A：主要证据文件索引

| 主题 | 路径 |
|---|---|
| 发布说明 | `sdk/bee2_mesh_sdk_v1.1.5/src/app/mesh/stack/chips/rtl87x2c/lib/Release Notes.txt` |
| SDK 版本头 | `sdk/bee2_mesh_sdk_v1.1.5/src/app/mesh/stack/common/version_sdk.h` |
| Mesh 1.1 配置 | `sdk/bee2_mesh_sdk_v1.1.5/src/app/mesh/stack/chips/rtl87x2c/lib/v1_1/mesh_config.h` |
| Mesh 1.0 配置 | `sdk/bee2_mesh_sdk_v1.1.5/src/app/mesh/stack/chips/rtl87x2c/lib/v1_0/mesh_config.h` |
| 核心 API 入口 | `sdk/bee2_mesh_sdk_v1.1.5/src/app/mesh/stack/inc/mesh_api.h` |
| 节点/模型管理 | `sdk/bee2_mesh_sdk_v1.1.5/src/app/mesh/stack/inc/mesh_node.h` |
| 配网 | `sdk/bee2_mesh_sdk_v1.1.5/src/app/mesh/stack/inc/mesh_provision.h` |
| 配置模型 | `sdk/bee2_mesh_sdk_v1.1.5/src/app/mesh/stack/model/configuration.h` |
| 访问层 | `sdk/bee2_mesh_sdk_v1.1.5/src/app/mesh/stack/inc/mesh_access.h` |
| Flash 存储 | `sdk/bee2_mesh_sdk_v1.1.5/src/app/mesh/stack/inc/mesh_flash.h` |
| 设备初始化 | `sdk/bee2_mesh_sdk_v1.1.5/src/app/mesh/device/main.c` |
| 设备任务/队列 | `sdk/bee2_mesh_sdk_v1.1.5/src/app/mesh/device/app_task.c` |
| 配网器初始化 | `sdk/bee2_mesh_sdk_v1.1.5/src/app/mesh/provisioner/main.c` |
| 灯初始化 | `sdk/bee2_mesh_sdk_v1.1.5/src/app/mesh/light/main.c` |
| Flash 布局 | `sdk/bee2_mesh_sdk_v1.1.5/board/evb/mesh_device/flash_map.h` |
| RAM 布局 | `sdk/bee2_mesh_sdk_v1.1.5/board/evb/mesh_device/mem_config.h`、`mdk/app.sct`、`gcc/app.ld` |
| FTL 布局 | `sdk/bee2_mesh_sdk_v1.1.5/board/evb/mesh_device/ftl_map.h` |
| 当前 Mesh 指南 | `sdk/bee2_mesh_sdk_v1.1.5/doc/mesh/RTL87x2x Mesh SDK User Guide CN.pdf`（V1.7，2024/01/27） |
| 旧版 Mesh 指南 | `docs/mesh_docs/RTL8762C Mesh SDK User Guide CN.pdf`（2019/1/29） |
| 工程文件 | `sdk/bee2_mesh_sdk_v1.1.5/board/evb/**/*.uvprojx` |
| 模型源码 | `sdk/bee2_mesh_sdk_v1.1.5/src/app/mesh/stack/model/` |
| 公共应用 | `sdk/bee2_mesh_sdk_v1.1.5/src/app/mesh/stack/common/` |
| Group 协议/RCU | `sdk/bee2_mesh_sdk_v1.1.5/src/app/mesh/group/`、`group_rcu/` |
