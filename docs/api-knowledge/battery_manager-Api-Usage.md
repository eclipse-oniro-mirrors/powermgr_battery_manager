# battery_manager API场景用法

面向SDD需求开发的场景知识：**需求场景 → API组合 → 用法骨架 → 约束检查点**。每节回答"要做X需求，用哪些API、怎么组合、坑在哪"。场景选取标准：SDD需求开发中反复出现的调用模式（消费方接入、状态查询、充电配置、事件订阅等）。

> 源码基线：`ad926537f79f156e1439bcc2cbab6ddba763b43d`。单API契约见 [API实体知识](battery_manager-Api.md)；新增API规范见 [api-conventions.md](api-conventions.md)。

## 场景：系统服务查询电池状态信息

| 子维度 | 内容 |
|---|---|
| 需求描述 | 系统服务或框架需读取当前电量、充电状态、接入类型、温度等以驱动自身策略（如低电量降频、热管理联动）。设计时需先确定：调用方身份（系统服务进程内C++）、权限（查询类无）、同步/异步边界（同步阻塞IPC） |
| 涉及API | [BatterySrvClient](battery_manager-Api.md)：`GetInstance()`、`GetCapacity()`、`GetChargingStatus()`、`GetPluggedType()`、`GetBatteryTemperature()`、`GetCapacityLevel()`；[BatteryInfo数据模型](battery_manager-Api.md)：`BatteryChargeState`/`BatteryPluggedType`/`BatteryCapacityLevel` 枚举、`INVALID_BATT_INT_VALUE` 等哨兵常量 |
| 用法骨架 | 取单例 → 调查询方法 → 校验哨兵值判定是否IPC失败 → 按枚举分支处理 |
| 约束检查点 | ①返回 `-1`（`INVALID_BATT_INT_VALUE`）或 `*_BUTT` 枚举表示IPC/服务未就绪，不可当真实电量处理；②温度单位 0.1℃（如 350 = 35.0℃）；③电量档位 `LEVEL_NONE` 既可能是真"未知"也可能是IPC失败回退，需结合 `GetCapacity` 交叉判断；④同步阻塞，勿在UI线程/ binder 线程长时间持锁调用 |
| 常见错误 | 表现：服务未启动时读到 `-1` 当真实电量 → 根因：未校验哨兵值 → 正确做法：先判 `GetCapacity() >= 0` 再用；表现：枚举拿到 `*_BUTT` 直接 switch 命中 default → 根因：未把 `*_BUTT` 当异常态 → 正确做法：显式处理 BUTT 分支为"未知/失败" |

```cpp
#include "battery_srv_client.h"
#include "battery_info.h"

using namespace OHOS::PowerMgr;

void QueryBatteryState()
{
    BatterySrvClient& client = BatterySrvClient::GetInstance(); // DelayedRefSingleton 单例

    int32_t capacity = client.GetCapacity();               // 0~100，失败返回 INVALID_BATT_INT_VALUE(-1)
    if (capacity < 0) {
        // IPC 失败或服务未就绪，不可当真实电量
        return;
    }

    BatteryChargeState chargeState = client.GetChargingStatus();   // 失败返回 CHARGE_STATE_BUTT
    BatteryPluggedType pluggedType = client.GetPluggedType();      // 失败返回 PLUGGED_TYPE_BUTT
    int32_t temperature = client.GetBatteryTemperature();          // 0.1℃，失败返回 INVALID_BATT_TEMP_VALUE(100)
    BatteryCapacityLevel level = client.GetCapacityLevel();        // 失败返回 LEVEL_NONE

    if (chargeState == BatteryChargeState::CHARGE_STATE_BUTT ||
        pluggedType == BatteryPluggedType::PLUGGED_TYPE_BUTT) {
        return; // 服务未就绪
    }

    bool charging = (chargeState == BatteryChargeState::CHARGE_STATE_ENABLE);
    // 按 capacity / level / pluggedType 驱动策略...
}
```

> 用法佐证：`test/systemtest/src/battery_sttest.cpp`（`BatterySrvClient::GetInstance().GetCapacity()`/`GetChargingStatus()` 端到端调用）、`test/systemtest/src/battery_event_system_test.cpp`（结合事件验证查询值）。

## 场景：系统应用配置充电参数

| 子维度 | 内容 |
|---|---|
| 需求描述 | 系统应用需查询/设置充电配置（如限流、限压、充电开关等 sceneName），或查询某配置项是否被设备支持。设计时需先确定：调用方身份（系统应用）、权限（`setBatteryConfig` 需 `ohos.permission.POWER_OPTIMIZATION`）、同步边界（同步返回 `BatteryError`） |
| 涉及API | [BatterySrvClient](battery_manager-Api.md)：`SetBatteryConfig(sceneName,value)`、`GetBatteryConfig(sceneName,result)`、`IsBatteryConfigSupported(sceneName,result)`；[IBatterySrv](battery_manager-Api.md)：IPC契约；[battery_srv_errors.h](battery_manager-Api.md)：`BatteryError` 错误码 |
| 用法骨架 | 先 `IsBatteryConfigSupported` 探测支持性 → 支持则 `SetBatteryConfig` 写入 → 用 `GetBatteryConfig` 回读校验 → 每步判 `BatteryError` |
| 约束检查点 | ①`SetBatteryConfig` 需系统应用且持 `ohos.permission.POWER_OPTIMIZATION`，否则返回 `ERR_SYSTEM_API_DENIED=202`；②`GetBatteryConfig`/`IsBatteryConfigSupported` 需系统应用，否则 `202`；③IPC连接失败返回 `ERR_CONNECTION_FAIL=5100101`（非权限问题）；④HDI执行失败返回 `ERR_FAILURE=1`；⑤ArkTS侧参数类型不符在NAPI层 throw `ERR_PARAM_INVALID=401`（不经IPC） |
| 常见错误 | 表现：返回 202 但以为是权限配置问题 → 根因：202 是"系统应用"校验拦截（`Permission::IsSystem`），非 `ERR_PERMISSION_DENIED=201` → 正确做法：确认调用方为系统应用进程；表现：`SetBatteryConfig` 返回 OK 但实际没生效 → 根因：HDI侧 sceneName 不存在或写路径失败 → 正确做法：先 `IsBatteryConfigSupported` 探测，set 后 `GetBatteryConfig` 回读校验 |

```cpp
#include "battery_srv_client.h"
#include "battery_srv_errors.h"

using namespace OHOS::PowerMgr;

void ConfigureCharging(const std::string& sceneName, const std::string& value)
{
    BatterySrvClient& client = BatterySrvClient::GetInstance();

    // 1. 探测配置项是否被设备支持（需系统应用）
    bool supported = false;
    BatteryError code = client.IsBatteryConfigSupported(sceneName, supported);
    if (code != BatteryError::ERR_OK) {
        // 5100101=连接失败；202=非系统应用
        return;
    }
    if (!supported) {
        return; // 设备不支持该 sceneName
    }

    // 2. 设置充电配置（需系统应用 + ohos.permission.POWER_OPTIMIZATION）
    code = client.SetBatteryConfig(sceneName, value);
    if (code != BatteryError::ERR_OK) {
        // 202=系统应用或权限拦截；1=HDI失败；5100101=连接失败
        return;
    }

    // 3. 回读校验（需系统应用）
    std::string result;
    code = client.GetBatteryConfig(sceneName, result);
    if (code == BatteryError::ERR_OK) {
        // 校验 result == value ...
    }
}
```

> 用法佐证：`frameworks/napi/src/battery_info.cpp`（`SetBatteryConfig`/`GetBatteryConfig`/`IsBatteryConfigSupported` NAPI层参数校验与 throw 范例）、`test/fuzztest/setbatteryconfig_fuzzer/`、`test/fuzztest/getbatteryconfig_fuzzer/`、`test/fuzztest/isbatteryconfigsupported_fuzzer/`（fuzz测试覆盖异常参数）。

## 场景：应用订阅电池变化公共事件

| 子维度 | 内容 |
|---|---|
| 需求描述 | 应用需在电量/充电状态/接入类型变化时收到通知并解析变化字段。设计时需先确定：调用方身份（任意应用，公共事件订阅无特殊权限）、同步边界（事件异步回调）、字段解析契约（`COMMON_EVENT_KEY_*` 字符串键） |
| 涉及API | [BatteryInfo数据模型](battery_manager-Api.md)：`COMMON_EVENT_KEY_CAPACITY`/`COMMON_EVENT_KEY_CHARGE_STATE`/`COMMON_EVENT_KEY_PLUGGED_TYPE` 等常量、`COMMON_EVENT_BATTERY_CHANGED_INNER`；[OH_BatteryInfo](battery_manager-Api.md)：NDK侧 `COMMON_EVENT_KEY_*` 常量（@since 13）；[NAPI ArkTS API](battery_manager-Api.md)：`CommonEventBatteryChangedKey`/`CommonEventBatteryChangedCode` 枚举；服务端 [BatteryConfig与配置声明](battery_manager-Api.md)：`battery_config.json` 的 `boot_actions.sendcommonevent` 定义开机事件 |
| 用法骨架 | 订阅 `usual.event.BATTERY_CHANGED`（等公共事件）→ 回调中从 `want` 参数按 `COMMON_EVENT_KEY_*` 取变化字段 → 按枚举数值解释 |
| 约束检查点 | ①事件参数键名以 `COMMON_EVENT_KEY_*` 常量为准（如 `"soc"`、`"chargeState"`、`"pluggedType"`），勿硬编码字符串以免漂移；②枚举字段为数值（uint32_t），需与 `BatteryChargeState`/`BatteryPluggedType` 枚举数值对齐；③`COMMON_EVENT_BATTERY_CHANGED_INNER` 为 battery_manager 与 thermal_manager 间内部事件，非对外公共事件；④开机事件（`usual.event.BATTERY_CHANGED`）受 `battery_config.json` 的 `boot_actions` scene_config 条件控制 |
| 常见错误 | 表现：订阅到事件但取不到字段 → 根因：键名拼写与 `COMMON_EVENT_KEY_*` 不一致 → 正确做法：直接引用头文件常量而非手写字符串；表现：枚举值解释错 → 根因：把 `CHARGE_STATE_BUTT` 当有效状态 → 正确做法：BUTT 为哨兵，应按"未知"处理 |

```cpp
#include "battery_info.h"
// 应用侧通过 @ohos.batteryInfo 的 CommonEventBatteryChangedKey 或 NDK 头常量获取键名
// 以下为字段契约示例（键名来源：interfaces/inner_api/native/include/battery_info.h）
//
// BatteryInfo::COMMON_EVENT_KEY_CAPACITY       = "soc"
// BatteryInfo::COMMON_EVENT_KEY_CHARGE_STATE   = "chargeState"
// BatteryInfo::COMMON_EVENT_KEY_HEALTH_STATE   = "healthState"
// BatteryInfo::COMMON_EVENT_KEY_PLUGGED_TYPE   = "pluggedType"
// BatteryInfo::COMMON_EVENT_KEY_VOLTAGE        = "voltage"
// BatteryInfo::COMMON_EVENT_KEY_TEMPERATURE    = "temperature"
// BatteryInfo::COMMON_EVENT_KEY_PRESENT        = "present"
// BatteryInfo::COMMON_EVENT_KEY_CAPACITY_LEVEL = "capacityLevel"

// ArkTS 侧用法骨架（d.ts 跨仓 interface/sdk_c，本仓仅提供键名契约）：
// import batteryInfo from '@ohos.batteryInfo';
// const keys = batteryInfo.CommonEventBatteryChangedKey; // { EXTRA_SOC: "soc", ... }
// 订阅 usual.event.BATTERY_CHANGED，回调中按 keys.EXTRA_SOC 等 from want.parameters 取值
```

> 用法佐证：`interfaces/inner_api/native/include/battery_info.h`（`COMMON_EVENT_KEY_*` 与 `COMMON_EVENT_CODE_*` 定义）、`frameworks/napi/src/battery_info.cpp`（`CreateEventBatteryChangedKey`/`CreateEventBatteryChangedCode` 导出枚举）、`services/native/src/battery_notify.cpp`（`PublishEvents`/`PublishChangedEvent` 发布侧填充键值对）、`test/unittest/src/battery_event_test.cpp`（事件发布与字段填充测试）。
