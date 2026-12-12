# battery_manager API设计与变更约束

新增或修改本模块API前必读。本页是**API层面的模块铁律**；通用编码约束见 [../knowledge/coding-standards.md]（docs/knowledge/ 存在（含 architecture/business-context/coding-standards/glossary/Entity/Technology）），不重复。

> 源码基线：`ad926537f79f156e1439bcc2cbab6ddba763b43d`。本页规则必须从当前代码/构建配置中核实得出；社区通用规范仅在与本仓实际一致时引用。

## 命名与风格

- **NDK（A4）**：对外C函数前缀 `OH_BatteryInfo_`，枚举/类型前缀 `BatteryInfo_`（如 `BatteryInfo_BatteryPluggedType`）；头文件 `interfaces/kits/c/ohbattery_info.h`，库 `libohbattery_info.so`，安装至 ndk 目录。`@since`/`@syscap`/`@kit` 注解必须随方法声明。
- **Inner API（A1）**：客户端类 `BatterySrvClient`（`DelayedRefSingleton`），数据模型类 `BatteryInfo`，枚举 `BatteryChargeState`/`BatteryHealthState`/`BatteryPluggedType`/`BatteryCapacityLevel`/`ChargeType`；头文件置于 `interfaces/inner_api/native/include/`，列人 `bundle.json` 的 `inner_kits` 头文件清单才算对外承诺（当前声明 `battery_info.h`、`battery_srv_client.h`）。未列入 inner_kits 的同目录头（如 `napi_utils.h`）不得视为对外API。
- **NAPI（A5）**：NAPI模块 `nm_modname` 为 `batteryInfo`/`battery`/`charger`，对应 @ohos.batteryInfo/@ohos.systemBattery/@ohos.charger；.so 安装至 module 目录；d.ts声明跨仓 interface/sdk_c，新增方法须同步 d.ts。
- **SA IPC（A2）**：IDL接口名 `OHOS.PowerMgr.IBatterySrv`，方法命名 `Get*`/`Set*`/`Is*Supported`；IDL文件 `services/zidl/IBatterySrv.idl`。
- **Hook（A1）**：钩子阶段枚举 `BatteryHookStage`，获取函数 `GetBatteryHookMgr`；头文件 `utils/hookmgr/include/battery_hookmgr.h`。

## 错误码

- **定义头**：`interfaces/inner_api/native/include/battery_srv_errors.h`，枚举 `BatteryError : int32_t`。
- **取值**：`ERR_OK=0`、`ERR_FAILURE=1`、`ERR_PERMISSION_DENIED=201`、`ERR_SYSTEM_API_DENIED=202`、`ERR_PARAM_INVALID=401`、`ERR_CONNECTION_FAIL=5100101`、`ERR_HANDLE_NOTIFICATION_FAIL=5100102`。
- **新增规则**：追加不复用；值域与公共错误码对齐（201/202/401 为系统公共错误码语义，5100101 为本模块业务错误码 `5100101` 段）。新增错误码须同步 NAPI 层 throw 映射（`frameworks/napi/src/napi_error.cpp`）。
- **易混区分**：`ERR_SYSTEM_API_DENIED=202`（系统应用校验拦截，`Permission::IsSystem` 不通过）≠ `ERR_PERMISSION_DENIED=201`（权限令牌校验失败）；`ERR_CONNECTION_FAIL=5100101`（IPC连接/传输失败）≠ `ERR_FAILURE=1`（业务/HDI执行失败）。

## 权限与安全

- **系统API边界**：`SetBatteryConfig`/`GetBatteryConfig`/`IsBatteryConfigSupported` 为系统API，服务端 `services/native/src/battery_service.cpp` 的 `*Inner` 方法以 `Permission::IsSystem()` 校验系统应用身份，不通过返回 `ERR_SYSTEM_API_DENIED=202`。查询类（Get*）为公共API，无权限要求。
- **权限声明**：`SetBatteryConfig` 另需原生权限 `ohos.permission.POWER_OPTIMIZATION`（`Permission::IsNativePermissionGranted` 校验，见 `services/native/src/battery_service.cpp` 第694行）。权限校验类 `Permission` 来自 power_manager（`power_manager:power_permission`）。
- **参数校验**：NAPI层在 `frameworks/napi/src/battery_info.cpp` 校验 argc 与参数类型（`NapiUtils::CheckValueType`），不符 throw `ERR_PARAM_INVALID=401`，不经IPC。
- **敏感信息约束**：日志使用 `BATTERY_HILOG*` 宏，`%{public}` 标注可明文字段；`BATTERY_USER_VERSION` 宏下 dump 隐藏 mock 类子命令（`-u`/`-r`/`--capacity`/`--uevent` 仅非 user 版本可见，见 `services/native/src/battery_dump.cpp` 第39~44行）。

## 兼容性与版本

- **IPC与序列化**：A2 IDL接口码冻结——`services/zidl/IBatterySrv.idl` 中方法声明顺序即接口码顺序（首个 `[ipccode 0]`，其余自增），禁删改重排已有方法，新增方法只追加到末尾；序列化结构（out参数类型）变更需两侧 Proxy/Stub 同步（IDL重新生成）。
- **枚举与ID**：`BatteryChargeState`/`BatteryHealthState`/`BatteryPluggedType`/`BatteryCapacityLevel`/`ChargeType` 枚举值被 NAPI/CAPI/CJ 三层映射依赖，禁重排已有值，新增值追加到 `*_BUTT`/`LEVEL_RESERVED` 之前；SA ID `POWER_MANAGER_BATT_SERVICE_ID=3302` 与 samgr `system_ability_definition.h` 跨仓同步。
- **HDI版本化**：本仓消费 `drivers_interface_battery` V2_0（`IBatteryInterface`），`sa_profile/3302.json` 声明 `min_hidi_proxy_version: ["libbattery_proxy_2.0.z.so"]`；HDI大版本升级需同步本声明与 `services/native/src/battery_service.cpp` 的 include（跨仓头 v2_0/ibattery_interface.h、v2_0/types.h）。
- **NDK/公共API**：`ohbattery_info.h` @since 13，禁破坏性变更；新增方法须标 `@since` 与 `@syscap`，走公共API评审。NAPI @ohos.* d.ts 同理，d.ts本体跨仓 interface/sdk_c。

## syscap与产品适配

- **syscap声明**：`bundle.json` 声明 `SystemCapability.PowerManager.BatteryManager.Core`；`ohbattery_info.h` 与 d.ts 的 `@syscap` 必须与此一致。新增对外API须评估是否需新增 syscap。
- **适配范围**：`adapted_system_type: ["standard"]`（仅标准系统）。
- **特性开关**：`batterymgr.gni` 的 `declare_args` 定义7个编译期开关：`battery_manager_feature_enable_charger`、`_enable_charging_sound`、`_enable_wireless_charge`、`_set_low_capacity_threshold`、`_support_notification`、`_support_notification_string`、`_support_battery_cli`；开关在 `services/BUILD.gn` 转为 `BATTERY_MANAGER_*` defines 控制条件编译（如 `BATTERY_MANAGER_ENABLE_CHARGING_SOUND`、`BATTERY_MANAGER_SET_LOW_CAPACITY_THRESHOLD`、`BATTERY_SUPPORT_NOTIFICATION`）。新增特性开关须同步 `batterymgr.gni`、`bundle.json` features 与产品配置。

## DFX要求

- **HiSysEvent**：`batterymgr.yaml` 定义 domain `BATTERY` 下3个事件：`CHANGED`（电量/充电类型/电压/健康/温度，STATISTIC/MINOR）、`ADJUST`（deltaSoc/GasGuage日志）、`SLEEP_CURRENT`（睡眠电流）。新增API若涉及电池状态变化须评估是否新增事件字段，并在 `batterymgr.yaml` 声明（`bundle.json` 的 `hisysevent_config` 指向本文件）。
- **HiLog**：IDL生成代码 log_tag=`BatterySvc`、log_domainid=`0xD002922`（见 `services/zidl/BUILD.gn`）；业务日志用 `BATTERY_HILOG*` 宏与模块 feature tag（如 `FEATURE_BATT_INFO`、`COMP_FWK`）。
- **hicollie**：`BatteryXCollie`（`utils/native/src/battery_xcollie.cpp`）对 `SetBatteryConfig`/`GetBatteryConfig`/`IsBatteryConfigSupported` 做耗时看门，新增耗时IPC方法应加 XCollie。
- **dump**：`hidumper -s 3302` 支持 `-h`(help)/`-i`(info) 子命令；非 user 版本另支持 `-u`(mock拔出)/`-r`(reset)/`--capacity <n>`(mock电量)/`--uevent <s>`(mock uevent)。dump实现见 `services/native/src/battery_dump.cpp`。

## 变更检查清单

### 新增API

- [ ] 声明位置符合"命名与风格"规则；错误码已在 `interfaces/inner_api/native/include/battery_srv_errors.h` 追加
- [ ] 权限/syscap/适配范围已评估并声明（系统API标注、`ohos.permission.*`、`bundle.json` syscap/features）
- [ ] IDL新增方法追加到 `services/zidl/IBatterySrv.idl` 末尾（禁插队/重排），Proxy/Stub 重新生成
- [ ] 枚举新增值追加到 `*_BUTT`/`LEVEL_RESERVED` 之前；NAPI/CAPI/CJ 三层映射已同步
- [ ] NDK/NAPI 新增方法已标 `@since`/`@syscap` 并同步跨仓 d.ts（interface/sdk_c）
- [ ] 单测/fuzz已新增（标注测试目标名，如 `test/unittest/src/interface_test/`、`test/fuzztest/`）
- [ ] [api-inventory.md](api-inventory.md) 与 [battery_manager-Api.md](battery_manager-Api.md) 已同步新条目

### 修改API

- [ ] 签名/语义/返回值变化的影响域已核对（消费者视图中的已知消费方：NAPI/CAPI/CJ适配层、power_manager等系统服务）
- [ ] 兼容性评估完成（IDL码禁重排、枚举值禁重排、NDK/NAPI @since 兼容性）
- [ ] 序列化/协议变更的两侧（Proxy/Stub）已同步（IDL重新生成）
- [ ] 相关知识条目已更新到新语义

### 删除/废弃API

- [ ] 消费方已确认（NAPI/CAPI/CJ 适配层无引用或已迁移）；deprecated标注与替代说明已给出
- [ ] IDL方法删除需评估接口码空位影响（建议废弃保留而非删除，避免码段错位）
- [ ] [api-inventory.md](api-inventory.md) 稳定性边界声明未违反（IPC码冻结面禁删）
