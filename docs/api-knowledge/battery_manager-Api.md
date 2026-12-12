# battery_manager API实体知识

按API组组织，每组一张五维表：**接口定义、语义与场景、规格与约束、知识关联、代码与符号**。路径相对仓根；涉及的运行机制细节见 [../knowledge/](../knowledge/)（docs/knowledge/ 存在（含 architecture/business-context/coding-standards/glossary/Entity/Technology）），本页聚焦"对外契约"。

> 源码基线：`ad926537f79f156e1439bcc2cbab6ddba763b43d`。API分组与总览见 [api-inventory.md](api-inventory.md)；只摘录本模块**对外承诺**的方法，内部辅助函数不入本页。

## BatterySrvClient（BatterySrvClient）

### 接口定义

| 子维度 | 内容 |
|---|---|
| 头文件与目标库 | `interfaces/inner_api/native/include/battery_srv_client.h`（`batterysrv_client`，产物 libbatterysrv_client.z.so，relative_install_dir=platformsdk，innerapi_tags=[platformsdk, sasdk]） |
| 关键方法 | `int32_t GetCapacity()` — 返回电量百分比（0~100）；`BatteryChargeState GetChargingStatus()` — 充电状态；`BatteryHealthState GetHealthStatus()` — 健康状态；`BatteryPluggedType GetPluggedType()` — 接入电源类型；`int32_t GetVoltage()` — 电压(mV)；`bool GetPresent()` — 电池是否在位；`std::string GetTechnology()` — 电池技术（如 Li-ion）；`int32_t GetBatteryTemperature()` — 温度(0.1℃)；`int32_t GetNowCurrent()` — 当前电流(mA)；`int32_t GetRemainEnergy()` — 剩余能量(mAh)；`int32_t GetTotalEnergy()` — 总能量(mAh)；`BatteryCapacityLevel GetCapacityLevel()` — 电量档位；`int64_t GetRemainingChargeTime()` — 剩余充满时间(ms)；`BatteryError SetBatteryConfig(const std::string& sceneName, const std::string& value)` — 设置充电配置；`BatteryError GetBatteryConfig(const std::string& sceneName, std::string& result)` — 查询充电配置；`BatteryError IsBatteryConfigSupported(const std::string& sceneName, bool& result)` — 查询配置是否支持；`BatteryError HandleNotification(const std::string& ueventName)` — 处理 uevent 通知 |
| 数据类型 | 枚举 `BatteryChargeState`/`BatteryHealthState`/`BatteryPluggedType`/`BatteryCapacityLevel`/`ChargeType`（见 `interfaces/inner_api/native/include/battery_info.h`）；错误码枚举 `BatteryError`（见 `interfaces/inner_api/native/include/battery_srv_errors.h`） |
| 获取方式 | `BatterySrvClient::GetInstance()`（`DelayedRefSingleton` 单例）；内部 `Connect()` 经 `SystemAbilityManagerClient::GetInstance().GetSystemAbilityManager()` 取 samgr，再 `CheckSystemAbility(POWER_MANAGER_BATT_SERVICE_ID)` 得远程对象，`iface_cast<IBatterySrv>` 转 Proxy |

### 语义与场景

| 子维度 | 内容 |
|---|---|
| 接口语义 | 查询类方法为同步阻塞IPC，返回值即查询结果（非"受理"码）：连接失败或IPC失败时返回无效哨兵值（如 `INVALID_BATT_INT_VALUE=-1`、`INVALID_BATT_TEMP_VALUE=100`、`INVALID_REMAINING_CHARGE_TIME_VALUE=-1`、枚举返回 `*_BUTT`/`LEVEL_NONE`）。`SetBatteryConfig`、`GetBatteryConfig`、`IsBatteryConfigSupported` 返回 `BatteryError`，区分"IPC传输结果"与"业务结果"：IPC失败返回 `ERR_CONNECTION_FAIL`，业务结果经 out 参数 `batteryErr` 回传 |
| 典型调用流程 | 单例取客户端 → `Connect()` 加锁检查缓存Proxy/按需新建并注册DeathRecipient → Proxy同步IPC → Stub端校验权限后读 shared_lock 保护的 `batteryInfo_`/调HDI → 同步返回 |
| 前置条件 | BatteryService（SA 3302）已在 powermgr 进程启动并注册；查询类方法无权限要求；`SetBatteryConfig`/`GetBatteryConfig`/`IsBatteryConfigSupported` 要求系统应用（`Permission::IsSystem()`），其中 `SetBatteryConfig` 另需原生权限 `ohos.permission.POWER_OPTIMIZATION` |
| 后置状态 | 查询类只读，无副作用；`SetBatteryConfig` 成功后经HDI写入充电配置（路径定义见 `services/native/profile/battery_config.json` 的 charger 段），失败路径无残留写入（HDI返回非OK即不落盘） |

### 规格与约束

| 子维度 | 内容 |
|---|---|
| 权限与授权 | 查询类（Get*）：无；`SetBatteryConfig`：系统应用 + `ohos.permission.POWER_OPTIMIZATION`（原生权限，`Permission::IsNativePermissionGranted`），不满足返回 `ERR_SYSTEM_API_DENIED`；`GetBatteryConfig`/`IsBatteryConfigSupported`：系统应用，不满足返回 `ERR_SYSTEM_API_DENIED`。权限校验在服务端 `services/native/src/battery_service.cpp` 的 `*Inner` 方法中 |
| 错误码 | `interfaces/inner_api/native/include/battery_srv_errors.h`：`ERR_OK=0`、`ERR_FAILURE=1`（HDI调用失败等）、`ERR_PERMISSION_DENIED=201`、`ERR_SYSTEM_API_DENIED=202`、`ERR_PARAM_INVALID=401`、`ERR_CONNECTION_FAIL=5100101`（Proxy连接/IPC失败）、`ERR_HANDLE_NOTIFICATION_FAIL=5100102`（通知处理失败）。易混点：`ERR_SYSTEM_API_DENIED`(202) 是系统应用拦截，非权限配置失败(201) |
| 线程与并发 | 客户端 `BatterySrvClient` 为 `DelayedRefSingleton`，`Connect()`/`ResetProxy()` 由 `std::mutex mutex_` 保护，线程安全；DeathRecipient 回调 `OnRemoteDied` 在IPC binder线程触发 `ResetProxy`。服务端 `BatteryService` 用 `std::shared_mutex mutex_` 保护 `batteryInfo_` 读写（查询走 `shared_lock`） |
| 容量与配额 | 无显式数量上限或频率限制；IPC 为同步阻塞，无超时配置（依赖 binder 默认超时） |
| 稳定性等级 | innerapi（platformsdk/sasdk），自由演进但需保持头文件对外可用；详见 [api-conventions.md](api-conventions.md) |

### 知识关联

| 子维度 | 内容 |
|---|---|
| 上游依赖 | samgr（SA注册与查询，`POWER_MANAGER_BATT_SERVICE_ID=3302`）；HDI 电池接口 `drivers_interface_battery` V2_0（`IBatteryInterface`，服务端订阅 uevent 回调）；`Permission`（来自 power_manager `power_permission`） |
| 下游影响 | 查询结果驱动NAPI/CAPI/CJ三层对外API；`SetBatteryConfig` 写入HDI充电配置影响充电行为；电量/温度变化经 `BatteryNotify` 发布公共事件（`usual.event.BATTERY_CHANGED` 等）与HiSysEvent |
| 平级关联 | `BatteryInfo`数据模型组提供枚举与常量；`IBatterySrv`组提供IPC契约；本组是其C++消费封装 |

### 代码与符号

| 子维度 | 内容 |
|---|---|
| 接口定义 | `interfaces/inner_api/native/include/battery_srv_client.h` |
| 实现入口 | `frameworks/native/src/battery_srv_client.cpp`（`BatterySrvClient::Connect`、各 `Get*`/`Set*` 方法） |
| IPC接口码/协议 | 经 `IBatterySrv` Proxy（IDL生成），见 IBatterySrv 组 |
| 测试参考 | `test/unittest/src/interface_test/battery_client_test.cpp`（`BatteryClientTest`，mock proxy用法范例）；`test/systemtest/src/battery_sttest.cpp`（端到端 `GetInstance().GetCapacity()` 等真实调用范例）；`test/systemtest/src/battery_event_system_test.cpp` |

## BatteryInfo数据模型（BatteryInfo及枚举）

### 接口定义

| 子维度 | 内容 |
|---|---|
| 头文件与目标库 | `interfaces/inner_api/native/include/battery_info.h`（随 `batterysrv_client` 库发布，列入 `bundle.json` inner_kits 头文件清单） |
| 关键方法 | `BatteryInfo` 类：getter/setter 对（`GetCapacity`/`SetCapacity`、`GetVoltage`/`SetVoltage`、`GetTemperature`/`SetTemperature`、`GetHealthState`/`SetHealthState`、`GetPluggedType`/`SetPluggedType`、`GetChargeState`/`SetChargeState`、`GetNowCurrent`/`SetNowCurrent`、`GetTotalEnergy`/`SetTotalEnergy`、`GetRemainEnergy`/`SetRemainEnergy`、`GetTechnology`/`SetTechnology`、`GetChargeType`/`SetChargeType`、`IsPresent`/`SetPresent`、`GetUevent`/`SetUevent` 等）；`operator==`/`operator!=` 全字段比较 |
| 数据类型 | 枚举 `BatteryChargeState`（NONE/ENABLE/DISABLE/FULL/BUTT）；`BatteryHealthState`（UNKNOWN/GOOD/OVERHEAT/OVERVOLTAGE/COLD/DEAD/BUTT）；`BatteryPluggedType`（NONE/AC/USB/WIRELESS/BUTT）；`BatteryCapacityLevel`（NONE/FULL/HIGH/NORMAL/LOW/WARNING/CRITICAL/SHUTDOWN/RESERVED）；`ChargeType`（NONE/WIRED_NORMAL/WIRED_QUICK/WIRED_SUPER_QUICK/WIRELESS_NORMAL/WIRELESS_QUICK/WIRELESS_SUPER_QUICK）。无效哨兵常量：`INVALID_BATT_INT_VALUE=-1`、`INVALID_BATT_TEMP_VALUE=100`、`INVALID_BATT_LEVEL_VALUE=-1`、`INVALID_REMAINING_CHARGE_TIME_VALUE=-1`、`INVALID_STRING_VALUE="Invalid"`、`INVALID_BATT_BOOL_VALUE=true` |
| 获取方式 | `BatteryInfo` 为值对象，直接构造/拷贝；枚举与常量为命名空间 `OHOS::PowerMgr` 内全局可见。公共事件键常量 `COMMON_EVENT_KEY_*`（如 `"soc"`、`"chargeState"`、`"healthState"`、`"pluggedType"` 等）与事件码枚举 `COMMON_EVENT_CODE_*`（0~12）为 `BatteryInfo` 的静态成员 |

### 语义与场景

| 子维度 | 内容 |
|---|---|
| 接口语义 | 纯数据模型，无IPC/无副作用；作为 BatteryService 内部状态载体与跨层（inner_api/NAPI/CAPI）共享的类型契约。`COMMON_EVENT_KEY_*` 字符串定义公共事件 `want` 参数键名，供事件发布方（`BatteryNotify`）与消费方（应用侧 `CommonEventBatteryChangedKey`）对齐 |
| 典型调用流程 | 服务端HDI回调更新 `BatteryInfo` 各字段 → 比较前后 `BatteryInfo`（`operator!=`）判定变化 → 变化时 `BatteryNotify::PublishEvents` 按 `COMMON_EVENT_KEY_*` 填充事件参数发布 |
| 前置条件 | 无（编译期类型与常量定义） |
| 后置状态 | 无（值对象，修改实例不影响全局状态） |

### 规格与约束

| 子维度 | 内容 |
|---|---|
| 权限与授权 | 无（数据类型定义） |
| 错误码 | 无（不含错误码）；无效值哨兵用于上层在IPC失败时返回可识别的"无效"值 |
| 线程与并发 | `BatteryInfo` 实例非线程安全（普通值对象）；服务端 `batteryInfo_` 的并发访问由 `BatteryService::mutex_`（shared_mutex）保护 |
| 容量与配额 | 无 |
| 稳定性等级 | innerapi（随 `batterysrv_client` 发布）；枚举值追加不得重排已有值（NAPI/CAPI 层依赖枚举数值稳定性） |

### 知识关联

| 子维度 | 内容 |
|---|---|
| 上游依赖 | 无（基础数据契约） |
| 下游影响 | NAPI 层 `@ohos.batteryInfo` 的枚举（`BatteryPluggedType`/`BatteryChargeState`/`BatteryHealthState`/`BatteryCapacityLevel`）与 `CommonEventBatteryChangedKey`/`CommonEventBatteryChangedCode` 直接映射本头文件的枚举与常量；CAPI `ohbattery_info.h` 的 `BatteryInfo_BatteryPluggedType` 与本枚举数值一致 |
| 平级关联 | `BatterySrvClient` 组的方法返回值类型依赖本组枚举；`BatteryHookMgr` 的 `PublishEventContext` 引用 `BatteryPluggedType` |

### 代码与符号

| 子维度 | 内容 |
|---|---|
| 接口定义 | `interfaces/inner_api/native/include/battery_info.h` |
| 实现入口 | 同头文件（inline 实现，无独立.cpp）；服务端填充见 `services/native/src/battery_service.cpp`（`ConvertingEvent`/`HandleBatteryInfo` 等） |
| IPC接口码/协议 | 无（纯数据类型；经 `BatteryInfo` 序列化由IDL生成代码处理，本头不定义序列化） |
| 测试参考 | `test/unittest/src/interface_test/battery_info_test.cpp`（`BatteryInfoTest`，枚举与字段用法范例）；`test/unittest/src/interface_test/battery_client_test.cpp`（构造 `BatteryInfo` 设置各字段） |

## IBatterySrv（电池服务SA IPC契约）

### 接口定义

| 子维度 | 内容 |
|---|---|
| 头文件与目标库 | IDL源：`services/zidl/IBatterySrv.idl`（接口 `OHOS.PowerMgr.IBatterySrv`）；生成头 `ibattery_srv.h` 位于构建目录 `${target_gen_dir}`（非源码树）。Stub库：`batteryservice`（libbatteryservice.z.so）；Proxy：`batterysrv_proxy`（source_set，链接入 `batterysrv_client`） |
| 关键方法 | IDL声明18个方法（均 void 返回、out 参数回传结果，含 `HandleNotification`）：`GetCapacity`（`[ipccode 0]`）、`GetChargingStatus`、`GetHealthStatus`、`GetPluggedType`、`GetVoltage`、`GetPresent`、`GetBatteryTemperature`、`GetTechnology`、`GetCapacityLevel`、`GetRemainingChargeTime`、`GetTotalEnergy`、`GetCurrentAverage`、`GetNowCurrent`、`GetRemainEnergy`、`SetBatteryConfig`（in sceneName, in value, out batteryErr）、`GetBatteryConfig`（in sceneName, out getResult, out batteryErr）、`IsBatteryConfigSupported`（in featureName, out isResult, out batteryErr）、`HandleNotification`（in ueventName, out batteryErr） |
| 数据类型 | 基本类型（int/unsigned int/boolean/String/long）；`batteryErr` 为 `int32_t` 映射 `BatteryError` 枚举值 |
| 获取方式 | 客户端：samgr `CheckSystemAbility(3302)` → `iface_cast<IBatterySrv>`；服务端：`BatteryService` 继承 `BatterySrvStub`，由 safwk `SystemAbility` 框架在 powermgr 进程内实例化 |

### 语义与场景

| 子维度 | 内容 |
|---|---|
| 接口语义 | 所有方法为同步IPC：Proxy封包 → Stub分发 → 返回。IDL方法返回 void，实际结果经 out 参数回传；Stub实现返回 `int32_t`（ERR_OK=0 成功，非0为IPC层错误）。`SetBatteryConfig`、`GetBatteryConfig`、`IsBatteryConfigSupported` 的业务结果（权限拦截/HDI失败）经 `batteryErr` out 参数回传，IPC层仍返回 ERR_OK |
| 典型调用流程 | Proxy `SendRequest(code, data, reply)` → Stub `OnRemoteRequest` 按 code 分发到对应 `*Inner` → 权限校验 → shared_lock 读 `batteryInfo_` 或调 HDI → 写 reply out 参数 → 返回 |
| 前置条件 | SA 3302 已注册并就绪（`sa_profile/3302.json` 声明 run-on-create=true）；HDI `libbattery_proxy_2.0.z.so` 已加载（`min_hdi_proxy_version` 声明） |
| 后置状态 | 查询只读；`SetBatteryConfig` 经HDI落盘充电配置；Stub端 `BatteryXCollie` 对配置类方法做耗时看门（`BatteryService::SetBatteryConfig` 等） |

### 规格与约束

| 子维度 | 内容 |
|---|---|
| 权限与授权 | 权限校验在 Stub 实现层（`BatteryService::*Inner`）：`SetBatteryConfig` 需系统应用+`ohos.permission.POWER_OPTIMIZATION`；`GetBatteryConfig`/`IsBatteryConfigSupported` 需系统应用；查询类无权限。IPC入口无独立 token 校验（依赖 `Permission` 类的 AccessToken 校验） |
| 错误码 | IPC层返回 `int32_t`（ERR_OK/IPC错误）；业务层经 `batteryErr` 回传 `BatteryError`（见 `interfaces/inner_api/native/include/battery_srv_errors.h`） |
| 线程与并发 | Stub 在 binder 线程池分发；`BatteryService::mutex_`（shared_mutex）保护 `batteryInfo_`；配置类方法加 `BatteryXCollie` 看门 |
| 容量与配额 | 无显式上限 |
| 稳定性等级 | IPC码冻结：IDL接口码禁删改重排，新方法只追加（保持声明顺序自增或显式 `[ipccode N]`） |

### 知识关联

| 子维度 | 内容 |
|---|---|
| 上游依赖 | samgr（SA注册）、safwk（`SystemAbility` 框架承载 `BatteryService`）、HDI `drivers_interface_battery` V2_0 |
| 下游影响 | `BatterySrvClient` 封装本接口供C++消费；NAPI/CAPI/CJ 经 `BatterySrvClient` 间接消费 |
| 平级关联 | `BatterySrvClient` 是本IPC契约的C++客户端封装；`BatteryInfo`数据模型定义其out参数的枚举语义 |

### 代码与符号

| 子维度 | 内容 |
|---|---|
| 接口定义 | `services/zidl/IBatterySrv.idl` |
| 实现入口 | Stub：`services/native/src/battery_service.cpp`（`BatteryService`，声明见 `services/native/include/battery_service.h`）；Proxy：IDL生成（`batterysrv_proxy` source_set，构建产物） |
| IPC接口码/协议 | IDL `[ipccode 0]` 起始，由 `idl_gen_interface` 生成接口码枚举（构建目录 `${target_gen_dir}`）；BUILD配置见 `services/zidl/BUILD.gn`（log_domainid=0xD002922, log_tag=BatterySvc） |
| 测试参考 | `test/unittest/src/battery_srv_stub_test.cpp`（Stub分发）；`test/unittest/src/battery_srv_proxy_mock_test.cpp`（Proxy IPC mock，含 parcel 读写出错/发送失败等异常路径） |

## OH_BatteryInfo（NDK公共C API）

### 接口定义

| 子维度 | 内容 |
|---|---|
| 头文件与目标库 | `interfaces/kits/c/ohbattery_info.h`（`ohbattery_info`，产物 libohbattery_info.so，relative_install_dir=ndk）；@kit BasicServicesKit，@syscap SystemCapability.PowerManager.BatteryManager.Core，@since 13，@version 1.0 |
| 关键方法 | `int32_t OH_BatteryInfo_GetCapacity(void)` — 返回电量（0~100）；`BatteryInfo_BatteryPluggedType OH_BatteryInfo_GetPluggedType(void)` — 返回接入电源类型 |
| 数据类型 | `BatteryInfo_BatteryPluggedType` 枚举（PLUGGED_TYPE_NONE/AC/USB/WIRELESS/BUTT）；公共事件键字符串常量 `COMMON_EVENT_KEY_CAPACITY="soc"`、`COMMON_EVENT_KEY_CHARGE_STATE="chargeState"`、`COMMON_EVENT_KEY_PLUGGED_TYPE="pluggedType"` |
| 获取方式 | 直接调用（extern "C" 全局函数），无需获取实例；内部经 `BatterySrvClient::GetInstance()` 取数 |

### 语义与场景

| 子维度 | 内容 |
|---|---|
| 接口语义 | 同步查询，返回值即结果；无错误码返回（连接失败时 `GetCapacity` 返回 `INVALID_BATT_INT_VALUE=-1`，`GetPluggedType` 未知类型返回 `PLUGGED_TYPE_BUTT`） |
| 典型调用流程 | 应用C侧直接调用 → `BatterySrvClient::GetInstance().GetCapacity()/GetPluggedType()` → 同步IPC → 返回 |
| 前置条件 | 链接 libohbattery_info.so；BatteryService（SA 3302）就绪；无权限要求（公共API） |
| 后置状态 | 只读，无副作用 |

### 规格与约束

| 子维度 | 内容 |
|---|---|
| 权限与授权 | 无（公共API，@since 13） |
| 错误码 | 无错误码返回；失败以哨兵值体现（-1 / PLUGGED_TYPE_BUTT） |
| 线程与并发 | 线程安全（委托线程安全的 `BatterySrvClient` 单例） |
| 容量与配额 | 无 |
| 稳定性等级 | API评审冻结（NDK公共API，@since 13，禁破坏性变更） |

### 知识关联

| 子维度 | 内容 |
|---|---|
| 上游依赖 | `BatterySrvClient`（inner_api）；samgr（SA查询） |
| 下游影响 | 三方/系统应用C侧电池信息查询入口 |
| 平级关联 | NAPI `@ohos.batteryInfo` 的 `batterySOC`/`pluggedType` 为本C API的ArkTS等价；`BatteryInfo_BatteryPluggedType` 与 `BatteryPluggedType`(C++) 数值一致 |

### 代码与符号

| 子维度 | 内容 |
|---|---|
| 接口定义 | `interfaces/kits/c/ohbattery_info.h` |
| 实现入口 | `frameworks/capi/battery_info/ohbattery_info.cpp`（`OH_BatteryInfo_GetCapacity`、`OH_BatteryInfo_GetPluggedType`，switch 映射枚举） |
| IPC接口码/协议 | 无（经 `BatterySrvClient` 间接IPC） |
| 测试参考 | `test/apitest/capi/ohbattery_info_test.cpp`（`OhBatteryInfoTest`，`OH_BatteryInfo_GetCapacity_001`/`OH_BatteryInfo_GetPluggedType_001` 标准用法范例） |

## NAPI ArkTS API（@ohos.batteryInfo等）

### 接口定义

| 子维度 | 内容 |
|---|---|
| 头文件与目标库 | NAPI实现：`frameworks/napi/`（三个 ohos_shared_library：`batteryinfo`、`battery`、`charger`，安装至 module 目录）。CJ FFI：`frameworks/cj/`（`cj_battery_info_ffi`，innerapi_tags=[platformsdk]）。d.ts声明本体跨仓 interface/sdk_c，本仓只登记kit归属 |
| 关键方法 | @ohos.batteryInfo（nm_modname=`batteryInfo`）：getter `batterySOC`/`chargingStatus`/`healthStatus`/`pluggedType`/`voltage`/`technology`/`batteryTemperature`/`isBatteryPresent`/`batteryCapacityLevel`/`estimatedRemainingChargeTime`/`nowCurrent`/`remainingEnergy`/`totalEnergy`；function `setBatteryConfig(sceneName,value)`/`getBatteryConfig(sceneName)`/`isBatteryConfigSupported(sceneName)`；枚举 `BatteryPluggedType`/`BatteryChargeState`/`BatteryHealthState`/`BatteryCapacityLevel`/`CommonEventBatteryChangedKey`/`CommonEventBatteryChangedCode`。@ohos.systemBattery（nm_modname=`battery`）：`SystemBattery`（回调式 `getBatteryStats`）。@ohos.charger（nm_modname=`charger`）：`ChargeType` 枚举。CJ FFI：`FfiBatteryInfoBatterySOC`/`FfiBatteryInfoGetChargingState`/`FfiBatteryInfoGetHealthState`/`FfiBatteryInfoGetPluggedType`/`FfiBatteryInfoGetVoltage`/`FfiBatteryInfoGetBatteryNowCurrent`/`FfiBatteryInfoGetTechnology`/`FfiBatteryInfoGetBatteryTemperature`/`FfiBatteryInfoGetBatteryPresent`/`FfiBatteryInfoGetCapacityLevel`（见 `frameworks/cj/include/battery_info_ffi.h`） |
| 数据类型 | 枚举数值与 `battery_info.h` 的 C++ 枚举一一对应；`CommonEventBatteryChangedKey` 字符串映射 `BatteryInfo::COMMON_EVENT_KEY_*` |
| 获取方式 | ArkTS 侧 `import batteryInfo from '@ohos.batteryInfo'` 等（由 NAPI 框架加载 .so）；CJ 侧经 FFI 导出函数调用 |

### 语义与场景

| 子维度 | 内容 |
|---|---|
| 接口语义 | getter 为同步返回查询值；`setBatteryConfig` 等同步返回 `BatteryError` 数值并附带 `throw`（参数非法 throw `ERR_PARAM_INVALID=401`，业务失败 throw 对应码）。`SystemBattery.getBatteryStats` 为异步回调式（success/fail/complete） |
| 典型调用流程 | ArkTS import → 直接读 getter（内部 `BatterySrvClient::GetInstance()` 同步IPC）→ 返回；function 类先校验参数类型（`NapiUtils::CheckValueType`）→ 调 client → 失败 `NapiError::ThrowError` |
| 前置条件 | @ohos.batteryInfo 查询类无权限（公共API）；`setBatteryConfig` 等为系统API（系统应用+`ohos.permission.POWER_OPTIMIZATION`，由服务端校验） |
| 后置状态 | 查询只读；`setBatteryConfig` 写入HDI充电配置 |

### 规格与约束

| 子维度 | 内容 |
|---|---|
| 权限与授权 | 查询类无；`setBatteryConfig`/`getBatteryConfig`/`isBatteryConfigSupported` 为系统API（服务端 `Permission::IsSystem` 校验，`setBatteryConfig` 另需 `ohos.permission.POWER_OPTIMIZATION`） |
| 错误码 | 参数校验在NAPI层（`frameworks/napi/src/battery_info.cpp`）：argc/类型不符 throw `ERR_PARAM_INVALID=401`；业务错误 throw 服务端回传的 `BatteryError` 码（201/202/5100101 等） |
| 线程与并发 | `thread_local static BatterySrvClient& g_battClient`（每线程引用单例）；`SystemBattery` 用 `napi_async_work` 异步执行 |
| 容量与配额 | 无 |
| 稳定性等级 | API评审冻结（d.ts跨仓 interface/sdk_c，@since 标注，禁破坏性变更） |

### 知识关联

| 子维度 | 内容 |
|---|---|
| 上游依赖 | `BatterySrvClient`（inner_api）；`NapiUtils`/`NapiError`（NAPI辅助） |
| 下游影响 | 应用层电池信息查询与充电配置的主要入口 |
| 平级关联 | `OH_BatteryInfo`（NDK）为本面的C侧等价（覆盖电量+接入类型子集）；CJ FFI 为 Cangjie 语言等价 |

### 代码与符号

| 子维度 | 内容 |
|---|---|
| 接口定义 | NAPI：`frameworks/napi/src/battery_info.cpp`（BatteryInit 导出表）、`frameworks/napi/src/system_battery.cpp`、`frameworks/napi/src/charger.cpp`；CJ FFI：`frameworks/cj/include/battery_info_ffi.h` |
| 实现入口 | 同上 .cpp 文件；NAPI头 `frameworks/napi/include/system_battery.h`；辅助 `frameworks/napi/include/napi_error.h`、`interfaces/inner_api/native/include/napi_utils.h` |
| IPC接口码/协议 | 无（经 `BatterySrvClient` 间接IPC） |
| 测试参考 | `frameworks/ets/taihe/batteryInfo/test/unittest/`（taihe绑定单测）；`test/apitest/cj/`（CJ FFI API测试） |

## BatteryHookMgr（电池事件钩子管理器）

### 接口定义

| 子维度 | 内容 |
|---|---|
| 头文件与目标库 | `utils/hookmgr/include/battery_hookmgr.h`（`battery_hookmgr`，libbattery_hookmgr.z.so，列入 `bundle.json` inner_kits 头文件清单：`battery_hookmgr.h`） |
| 关键方法 | `HOOK_MGR* GetBatteryHookMgr()` — 获取电池专用钩子管理器实例（基于 init 的 `hookmgr`/`modulemgr` 框架） |
| 数据类型 | `enum class BatteryHookStage`：`BATTERY_UEVENT_CHECK=0`（uevent检查阶段）、`BATTERY_PUBLISH_EVENT`（事件发布阶段）、`BATTERY_HOOK_STAGE_MAX=1000`（上限哨兵）；`struct UeventCheckInfo`（UeventName/checkResult）；`struct PublishEventContext`（pluggedType/lastPluggedType/wirelessChargerEnable） |
| 获取方式 | `GetBatteryHookMgr()` 全局函数返回 `HOOK_MGR*` |

### 语义与场景

| 子维度 | 内容 |
|---|---|
| 接口语义 | 提供电池事件处理流程的扩展点：在 uevent 检查与事件发布两个阶段挂载自定义 hook，供设备/厂商扩展电池事件处理逻辑（如自定义 uevent 过滤、发布前干预） |
| 典型调用流程 | BatteryService 处理 uevent → `GetBatteryHookMgr()` → 在 `BATTERY_UEVENT_CHECK` 阶段执行 hook（`UeventCheckInfo` 携带事件名与检查结果）→ 在 `BATTERY_PUBLISH_EVENT` 阶段执行 hook（`PublishEventContext` 携带接入类型变化上下文）→ 继续/中止默认流程 |
| 前置条件 | init 的 `hookmgr`/`modulemgr` 框架已初始化；hook 模块已注册到 `GetBatteryHookMgr()` 返回的实例 |
| 后置状态 | hook 返回值影响后续默认流程（如 `UeventCheckInfo.checkResult` 决定是否处理该 uevent） |

### 规格与约束

| 子维度 | 内容 |
|---|---|
| 权限与授权 | 无（进程内扩展机制，非IPC） |
| 错误码 | 无（hook 执行结果经 context 字段回传） |
| 线程与并发 | 待核实（hookmgr 框架的线程模型未在本仓头文件中声明，依赖 init hookmgr 框架实现） |
| 容量与配额 | `BATTERY_HOOK_STAGE_MAX=1000` 为阶段枚举上限哨兵 |
| 稳定性等级 | innerapi（platformsdk，随 inner_kits 发布）；hook 阶段枚举追加不得重排 |

### 知识关联

| 子维度 | 内容 |
|---|---|
| 上游依赖 | init 的 `hookmgr`/`modulemgr` 框架（`<hookmgr.h>`、`<modulemgr.h>`） |
| 下游影响 | BatteryService 的 uevent 检查与事件发布流程可被 hook 拦截/扩展 |
| 平级关联 | 无（本仓唯一的扩展机制） |

### 代码与符号

| 子维度 | 内容 |
|---|---|
| 接口定义 | `utils/hookmgr/include/battery_hookmgr.h` |
| 实现入口 | `utils/hookmgr/src/battery_hookmgr.cpp`（`GetBatteryHookMgr`） |
| IPC接口码/协议 | 无（进程内 hook 机制） |
| 测试参考 | `test/unittest/src/battery_hookmgr_test.cpp`（`battery_hookmgr_test` 单测目标） |

## BatteryConfig与配置声明（配置声明格式）

### 接口定义

| 子维度 | 内容 |
|---|---|
| 头文件与目标库 | 配置类：`services/native/include/battery_config.h`（`BatteryConfig` 单例，随 `batteryservice` 库）。声明文件：`sa_profile/3302.json`、`services/native/profile/battery_config.json`、`batterymgr.gni`、`bundle.json`、`batterymgr.yaml`、`charger/sa_profile/animation.json`、`charger/resources/init.charger.cfg` |
| 关键方法 | `BatteryConfig::GetInstance()` 单例；`bool ParseConfig()` 解析 `battery_config.json`；`bool IsExist(key)`/`int32_t GetInt(key,defVal)` 按键取值；`GetLightConf()`/`GetWirelessChargerConf()`/`GetCommonEventConf()`/`GetPopupConf()`/`GetNotificationConf()` 取结构化配置 |
| 数据类型 | `LightConf`（beginSoc/endSoc/rgb）、`CommonEventConf`（eventName/uevent/sceneConfig*）、`PopupConf`（name/action）、`NotificationConf`（name/icon/title/text/bannerFlags/inProgress/unRemovable/firstButton/secondButton） |
| 获取方式 | `BatteryConfig::GetInstance()`（`NoCopyable` 单例，`std::mutex` 保护） |

### 语义与场景

| 子维度 | 内容 |
|---|---|
| 接口语义 | `battery_config.json` 定义电池运行时行为参数（灯效阈值、温度阈值、电量档位阈值、充电路径、无线充电开关、开机事件）。`sa_profile/3302.json` 声明 SA 3302 的注册信息供 samgr/safwk 加载。`batterymgr.gni` 的 `battery_manager_feature_*` 为编译期特性开关。`batterymgr.yaml` 定义 HiSysEvent 事件 schema |
| 典型调用流程 | BatteryService `Init()` → `BatteryConfig::GetInstance().ParseConfig()` 读取 `battery_config.json`（可经 config_policy 覆盖）→ 运行时按 key 取阈值/路径/开关 → 驱动灯效/温度处理/电量档位/充电配置 |
| 前置条件 | `battery_config.json` 部署到设备 profile 目录；`HAS_BATTERY_CONFIG_POLICY_PART` 宏控制是否启用 config_policy 覆盖 |
| 后置状态 | 配置解析结果缓存于 `BatteryConfig` 成员；运行时只读 |

### 规格与约束

| 子维度 | 内容 |
|---|---|
| 权限与授权 | 无（进程内配置解析） |
| 错误码 | `ParseConfig()` 返回 bool（成功/失败）；`GetInt` 未命中返回 defVal |
| 线程与并发 | `BatteryConfig` 单例 `std::mutex mutex_` 保护；解析后只读访问 |
| 容量与配额 | `battery_config.json` 的 soc 档位：shutdown=1/critical=5/warning=10/low=20/normal=90/high=99/full=100；温度阈值 high=680(68.0℃)/low=-500(-50.0℃) |
| 稳定性等级 | 自由演进（配置格式仓内可变）；特性开关变更需同步 `batterymgr.gni` 与产品配置；syscap 变更需同步 `bundle.json` 与 interface/sdk_c |

### 知识关联

| 子维度 | 内容 |
|---|---|
| 上游依赖 | config_policy（`configpolicy_util`，可选覆盖）、cJSON（解析）、samgr/safwk（SA profile加载）、init（charger cfg） |
| 下游影响 | 驱动 BatteryService 灯效/温度/电量档位/充电行为；HiSysEvent 事件 schema 供 hiview 采集；特性开关控制编译产物（如 `BATTERY_MANAGER_ENABLE_CHARGING_SOUND`/`BATTERY_MANAGER_SET_LOW_CAPACITY_THRESHOLD` 等 defines） |
| 平级关联 | `BatterySrvClient` 的 `SetBatteryConfig`、`GetBatteryConfig` 操作的"充电配置"是 HDI 侧运行时配置（路径定义见 `services/native/profile/battery_config.json` 的 charger 段），与本组的静态配置文件不同 |

### 代码与符号

| 子维度 | 内容 |
|---|---|
| 接口定义 | `services/native/include/battery_config.h`；配置文件 `services/native/profile/battery_config.json`、`sa_profile/3302.json`、`batterymgr.gni`、`bundle.json`、`batterymgr.yaml` |
| 实现入口 | `services/native/src/battery_config.cpp`（`BatteryConfig::ParseConfig`/`ParseLightConf`/`ParseCommonEventConf` 等） |
| IPC接口码/协议 | 无（进程内配置） |
| 测试参考 | `test/unittest/src/scenario_test/battery_config_test.cpp`（`test_battery_config`）、`test/unittest/src/battery_config_mock_test.cpp`（`test_mock_battery_config`，配置解析与覆盖范例） |
