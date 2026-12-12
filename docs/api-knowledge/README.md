# battery_manager API知识库

面向SDD需求开发的API知识导航，回答四类问题：本模块**提供哪些API**、每个API的**契约与约束**、典型需求场景**如何组合API**、新增/修改API要遵守**什么规范**。模块内部实现机制见兄弟目录 [knowledge/](../knowledge/)（docs/knowledge/ 存在（含 architecture/business-context/coding-standards/glossary/Entity/Technology），内部实现机制详见该目录）——两者互补：knowledge解释"内部怎么实现"，本目录解释"API怎么用、怎么改"。

> 源码基线：`ad926537f79f156e1439bcc2cbab6ddba763b43d` | 生成日期：2026-12-01 | 代码路径均相对仓根解析
> 文档与源码冲突时以源码为准，并应同步更新本目录文档。

## 按问题路由

| 问题 | 先读 |
|---|---|
| 本模块对外有哪些API面？各面的消费者与稳定性？ | [API清单](api-inventory.md) |
| 某个API的签名、语义、错误码、线程与权限约束？ | [API实体知识](battery_manager-Api.md) |
| 一类需求场景应组合哪些API？用法骨架是什么？ | [API场景用法](battery_manager-Api-Usage.md) |
| 新增/修改API的命名、错误码、兼容性与评审要求？ | [API设计与变更约束](api-conventions.md) |

## API面速览

本模块覆盖 5 类 API 面、7 个 API 组：

- **A1 Inner API（C++）**：BatterySrvClient（电池信息查询客户端）、BatteryInfo数据模型（枚举与常量）、BatteryHookMgr（事件钩子扩展）
- **A2 SA IPC**：IBatterySrv（SA 3302 / powermgr 进程，IDL契约）
- **A4 NDK / CAPI**：OH_BatteryInfo（@since 13，BasicServicesKit）
- **A5 NAPI / ArkTS**：@ohos.batteryInfo / @ohos.systemBattery / @ohos.charger（d.ts跨仓 interface/sdk_c）+ CJ FFI
- **A8 配置声明**：sa_profile、battery_config.json、batterymgr.gni 特性开关、batterymgr.yaml HiSysEvent

## 与其他知识的关系

| 依赖 | 说明 |
|---|---|
| docs/knowledge/ | docs/knowledge/ 存在（含 architecture/business-context/coding-standards/glossary/Entity/Technology），术语/架构/机制知识见该目录 |
| AGENTS.md | AGENTS.md 存在（含知识路由），作为代码修改路由入口；本目录为其 API 知识补充 |
| bundle.json | API面的事实来源之一（inner_kits 声明 `battery_info.h`/`battery_srv_client.h`/`battery_hookmgr.h`）；清单以 interfaces 实际目录为准，声明与目录不一致时在 [api-inventory.md](api-inventory.md) 注明差异 |
| samgr system_ability_definition.h | SA ID 3302（`POWER_MANAGER_BATT_SERVICE_ID`）的跨仓定义来源 |
| interface/sdk_c | @ohos.* d.ts 与 NDK d.ts 的跨仓声明本体；本仓只登记kit归属，不展开 |

## 维护规则

- **变更同步**：新增/修改/删除API（头文件、IDL、d.ts、IPC接口码、配置格式）的代码合入时，同步更新对应条目；[API清单](api-inventory.md)每个大版本后复查一次。
- **基线更新**：整目录重新生成时刷新源码基线与生成日期。
- **禁止编造**：所有条目必须落到真实代码路径；无法定位来源的写"待核实"并说明原因，不得臆测。
