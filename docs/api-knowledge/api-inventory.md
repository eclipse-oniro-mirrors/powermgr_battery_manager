# battery_manager API清单

本模块全部对外API面的盘点。覆盖 A1 Inner API、A2 SA IPC、A4 NDK/CAPI、A5 NAPI/ArkTS、A8 配置声明共 5 类 API 面、7 个 API 组。

> 源码基线：`ad926537f79f156e1439bcc2cbab6ddba763b43d`。每组的契约详情见 [API实体知识](battery_manager-Api.md)；本页只回答"有什么、给谁用、多稳定"。

## API分类总览

| API类别 | 覆盖内容（目录/头文件） | 主要消费者 | 稳定性 | 详细条目 |
|---|---|---|---|---|
| A1 Inner API（C++） | `interfaces/inner_api/native/include/`（battery_srv_client.h、battery_info.h、battery_srv_errors.h）、`utils/hookmgr/include/battery_hookmgr.h` | 系统服务、框架、NAPI/CAPI适配层 | 自由演进（innerapi_tags: platformsdk、sasdk） | BatterySrvClient、BatteryInfo数据模型、BatteryHookMgr |
| A2 SA IPC接口 | `services/zidl/IBatterySrv.idl`、`sa_profile/3302.json` | 跨进程调用方（BatterySrvClient、其他系统服务） | IPC码冻结（IDL接口码禁删改重排，新码追加） | IBatterySrv |
| A4 NDK / CAPI | `interfaces/kits/c/ohbattery_info.h` | 三方应用/系统应用（C侧） | API评审冻结（@since 13） | OH_BatteryInfo |
| A5 NAPI / ArkTS | `frameworks/napi/`（batteryinfo、battery、charger三个.so）、`frameworks/cj/`（CJ FFI） | 三方应用/系统应用（ArkTS）、Cangjie应用 | API评审冻结（d.ts本体跨仓 interface/sdk_c） | NAPI ArkTS API |
| A8 配置声明格式 | `sa_profile/3302.json`、`services/native/profile/battery_config.json`、`batterymgr.gni`、`bundle.json`、`batterymgr.yaml` | 配置编写者、构建系统、SA管理、DFX | 自由演进（配置格式仓内可变）；syscap/feature变更需跨配置同步 | BatteryConfig与配置声明 |

## 各API面明细

### 1. Inner API（C++ inner_api）

| 头文件 | 库（BUILD.gn目标） | 接口组/类 | 用途一句话 | 条目 |
|---|---|---|---|---|
| `interfaces/inner_api/native/include/battery_srv_client.h` | `batterysrv_client`（libbatterysrv_client.z.so） | `BatterySrvClient` | 电池信息查询与充电配置的C++客户端单例 | BatterySrvClient |
| `interfaces/inner_api/native/include/battery_info.h` | `batterysrv_client`（同上，作为公共头随库发布） | `BatteryInfo`及枚举 | 电池信息数据模型、状态枚举与公共事件键常量 | BatteryInfo数据模型 |
| `utils/hookmgr/include/battery_hookmgr.h` | `battery_hookmgr`（libbattery_hookmgr.z.so） | `BatteryHookMgr` | 电池uevent/事件发布阶段的钩子扩展点 | BatteryHookMgr |

> 说明：`interfaces/inner_api/native/include/battery_srv_errors.h` 为错误码定义头（随 `batterysrv_client` 发布），不单列为API组，其内容见 [BatterySrvClient](battery_manager-Api.md) 的"错误码"维度。同目录 `napi_utils.h` 未在 `bundle.json` 的 `inner_kits` 头文件清单中声明，属NAPI层内部辅助，不入本清单。

### 2. SA IPC接口

| IDL文件 | SA ID / 进程 | Stub实现（服务端） | 客户端形态 | 条目 |
|---|---|---|---|---|
| `services/zidl/IBatterySrv.idl` | 3302 / powermgr | `services/native/src/battery_service.cpp`（`BatteryService` 继承 `BatterySrvStub`，库 `batteryservice`） | IDL生成Proxy（`batterysrv_proxy`）+ `BatterySrvClient` 封装 | IBatterySrv |

> 接口码由IDL工具 `idl_gen_interface` 从 `IBatterySrv.idl` 生成，首个方法 `GetCapacity` 标注 `[ipccode 0]`，其余方法按声明顺序自增。生成产物位于构建目录 `${target_gen_dir}`（非源码树内文件）。

### 3. NDK / 公共API

| 头文件 | Kit归属 | syscap | 开放级别 | 条目 |
|---|---|---|---|---|
| `interfaces/kits/c/ohbattery_info.h` | BasicServicesKit | SystemCapability.PowerManager.BatteryManager.Core | 公共API（@since 13） | OH_BatteryInfo |

> 实现库 `ohbattery_info`（libohbattery_info.so，安装至 ndk 目录），内部委托 `BatterySrvClient`。

### 4. NAPI / ArkTS

| 模块（.so） | Kit归属 | nm_modname | 对应@ohos.* d.ts | 条目 |
|---|---|---|---|---|
| `frameworks/napi/`（batteryinfo） | BasicServicesKit | `batteryInfo` | @ohos.batteryInfo（d.ts跨仓 interface/sdk_c） | NAPI ArkTS API |
| `frameworks/napi/`（battery） | BasicServicesKit | `battery` | @ohos.systemBattery（d.ts跨仓 interface/sdk_c） | NAPI ArkTS API |
| `frameworks/napi/`（charger） | BasicServicesKit | `charger` | @ohos.charger（d.ts跨仓 interface/sdk_c） | NAPI ArkTS API |
| `frameworks/cj/`（cj_battery_info_ffi） | — | — | Cangjie FFI（FFI_EXPORT函数，innerapi_tags: platformsdk） | NAPI ArkTS API |

> d.ts声明本体在跨仓 interface/sdk_c，本仓只登记kit归属与NAPI实现侧；不展开跨仓d.ts内容。三个NAPI .so与CJ FFI均委托 `BatterySrvClient` 取数。

### 5. 配置声明格式

| 格式 | 典型文件位置 | 声明对象 | 解析方 | 条目 |
|---|---|---|---|---|
| JSON（SA profile） | `sa_profile/3302.json` | SA 3302注册信息（进程、libpath、按需加载、dump_level、min_hdi_proxy_version） | samgr / safwk | BatteryConfig与配置声明 |
| JSON（电池配置） | `services/native/profile/battery_config.json` | 灯效、开机事件、温度阈值、电量档位、充电路径、无线充电开关 | `BatteryConfig`（`services/native/src/battery_config.cpp`） | BatteryConfig与配置声明 |
| JSON（充电动画） | `charger/sa_profile/animation.json` | 充电动画UI组件布局 | charger动画模块 | BatteryConfig与配置声明 |
| cfg（init服务） | `charger/resources/init.charger.cfg` | charger进程init服务声明 | init | BatteryConfig与配置声明 |
| gni（特性开关） | `batterymgr.gni` | 7个 `battery_manager_feature_*` 编译期特性开关（含 `support_battery_cli`） | 构建系统（GN） | BatteryConfig与配置声明 |
| JSON（部件声明） | `bundle.json` | syscap、features、adapted_system_type、inner_kits、依赖 | 构建系统、SDK | BatteryConfig与配置声明 |
| yaml（HiSysEvent） | `batterymgr.yaml` | domain BATTERY 下 CHANGED/ADJUST/SLEEP_CURRENT 事件定义 | HiSysEvent | BatteryConfig与配置声明 |

## 消费者视图

| API面 | 已知主要消费方 | 跨仓同步点（如有） |
|---|---|---|
| A1 BatterySrvClient | 本仓NAPI/CAPI/CJ适配层；power_manager、thermal_manager等系统服务 | SA ID 3302（`POWER_MANAGER_BATT_SERVICE_ID`，定义在samgr `system_ability_definition.h`） |
| A2 IBatterySrv | BatterySrvClient（Proxy侧）、BatteryService（Stub侧） | IDL接口码（新增方法需追加 `[ipccode]` 或保持声明顺序自增，禁删改重排） |
| A4 OH_BatteryInfo | 三方应用/系统应用（C侧） | syscap SystemCapability.PowerManager.BatteryManager.Core；d.ts跨仓 interface/sdk_c |
| A5 NAPI ArkTS | 三方应用/系统应用（ArkTS侧）、Cangjie应用 | @ohos.batteryInfo/@ohos.systemBattery/@ohos.charger 的d.ts跨仓 interface/sdk_c |
| A8 配置声明 | 配置编写者、构建系统、samgr、init、HiSysEvent | battery_config.json可经 config_policy 覆盖；feature开关变更需同步 `batterymgr.gni` 与产品配置 |

## 稳定性与变更边界

- **自由演进**：A1 Inner API（`batterysrv_client`、`battery_hookmgr`）标记为 innerapi（platformsdk/sasdk），仓内可随版本演进，但作为 inner_kits 对外发布需保持头文件可用性。A8 配置格式（battery_config.json、sa_profile、gni）仓内可变。
- **需跨仓同步**：SA ID 3302 与 samgr `system_ability_definition.h` 的 `POWER_MANAGER_BATT_SERVICE_ID` 枚举同步；NDK/NAPI 的 d.ts 声明本体在跨仓 interface/sdk_c，新增/修改对外方法需同步 d.ts；HDI 电池接口 `drivers_interface_battery`（V2_0）为上游数据来源，`min_hidi_proxy_version` 在 sa_profile 中声明。
- **版本化/评审冻结**：A4 NDK（`ohbattery_info.h`，@since 13）与 A5 NAPI（@ohos.* d.ts）走系统API/公共API评审，变更受 @since 与兼容性约束；A2 IDL接口码冻结，禁删改重排、新码追加。
