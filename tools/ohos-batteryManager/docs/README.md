# ohos-batteryManager

## 概述

电池信息查询命令行工具，通过 BatteryService（SA 3302，进程 `powermgr`）查询电池电量与能量信息，用于系统管理、维护排障和电池状态检查。不支持实时电池监控和电池事件订阅。

## 命令格式

```bash
ohos-batteryManager <command> [options]
```

## 约束限制

- 运行环境：OpenHarmony，`minApiLevel: 26`（由描述文件声明，供上层调度/安装侧判断兼容性）。
- 支持设备：手机（phone）、平板（tablet）、PC/二合一（2in1）。
- 前置依赖：BatteryService（SA 3302）必须已启动，可通过 `ps -ef | grep powermgr` 检查。
- 权限约束：
  - `capacity`：无需权限（描述文件 `visibility: public`）。
  - `total-energy`、`remain-energy`：要求调用方为系统身份（描述文件声明 `requirePermissions: ["ohos.permission.cli.BATTERY_INFO"]`、`visibility: private`）。
- 本工具为一次性查询命令，不支持常驻监控或事件订阅。

## 参数说明

| 参数 | 类型 | 必填 | 默认值 | 说明 |
|------|------|------|--------|------|
| `--help` | flag | 否 | 无 | 显示工具或子命令的帮助信息 |
| `--version` | flag | 否 | 无 | 显示工具版本号（与描述文件 `version` 字段一致） |
| `capacity` | 子命令 | 否 | 无 | 查询电池电量百分比（0-100） |
| `total-energy` | 子命令 | 否 | 无 | 查询电池总能量（mAh） |
| `remain-energy` | 子命令 | 否 | 无 | 查询电池剩余能量（mAh） |

各子命令均不接受位置参数或选项参数。

## 错误码

成功时进程退出码为 `0`；下表所有错误场景退出码均为 `1`（本工具无入参，参数类错误归入通用失败）。

| 错误码 | 退出码 | What（发生了什么） | Why（原因） | How（处理建议） |
|--------|--------|--------------------|-------------|-----------------|
| `ERR_NO_COMMAND` | 1 | 未指定子命令 | 执行工具时未传入任何命令 | 使用 `ohos-batteryManager --help` 查看可用命令 |
| `ERR_UNKNOWN_COMMAND` | 1 | 子命令无法识别 | 传入的命令名称不在支持列表中 | 检查命令拼写，使用 `--help` 查看可用命令 |
| `ERR_ARG_INVALID` | 1 | 参数非法 | 子命令不接受任何参数，但传入了多余参数 | 移除多余参数，按 `ohos-batteryManager <command>` 格式执行 |
| `ERR_BATT_SERVICE_UNAVAILABLE` | 1 | 获取电池信息失败 | BatteryService 未运行或返回无效值 | 检查 `powermgr` 进程是否运行；`total-energy`/`remain-energy` 还需确认调用方为系统身份 |
| `ERR_JSON_ALLOC_FAILED` | 1 | 响应构造失败 | 系统内存不足，无法创建 JSON 对象 | 稍后重试；若持续失败，检查系统内存状态 |

## 示例代码

```bash
# 查看工具帮助
ohos-batteryManager --help

# 查看工具版本
ohos-batteryManager --version

# 查看子命令帮助
ohos-batteryManager capacity --help
ohos-batteryManager total-energy --help
ohos-batteryManager remain-energy --help

# 查询电池电量
ohos-batteryManager capacity
# 输出：{"type":"result","status":"success","data":{"capacity":85}}

# 查询电池总能量
ohos-batteryManager total-energy
# 输出：{"type":"result","status":"success","data":{"totalEnergy":4000}}

# 查询电池剩余能量
ohos-batteryManager remain-energy
# 输出：{"type":"result","status":"success","data":{"remainEnergy":3200}}
```

## 输出格式

- **stdout**：JSON 结果，成功与失败响应均输出到 stdout。

成功响应：

```json
{"type":"result","status":"success","data":{"capacity":85}}
```

失败响应：

```json
{"type":"result","status":"failed","errCode":"ERR_BATT_SERVICE_UNAVAILABLE","errMsg":"Failed to get battery capacity. BatterySrvClient returned invalid value.","suggestion":"Check if powermgr process is running: ps -ef | grep powermgr"}
```

## 日志与排障

工具通过系统维测通道 hilog 输出维护日志，用于问题定位与全链路追踪：

- 日志域（domain）：`0xD002921`（`DOMAIN_FRAMEWORK`，已在系统 hilog 域白名单内）
- 日志标签（tag）：`BatteryManagerCli`
- 每次调用生成唯一 `sessionId`，贯穿本次调用的全部日志，可按会话聚合检索。
- 日志格式：`[sessionId=...][version][event] message`（工具名由 tag 体现；时间戳与日志级别由 hilog 自身统一添加，日志正文不再重复输出）
- 关键节点：`start`（调用开始）、`validated`（参数校验结果）、`finish`（执行结束，含 `status` 与 `durationMs`）；失败时以 `ERROR` 级别输出 `error` 事件，携带 `errCode` 与 `errMsg`。

日志示例：

```text
[sessionId=1766632200000-1a2b3c4d][1.0.0][start] invoked with command=capacity
[sessionId=1766632200000-1a2b3c4d][1.0.0][validated] params ok, capacity
[sessionId=1766632200000-1a2b3c4d][1.0.0][finish] status=success durationMs=12
```

失败场景额外输出：

```text
[sessionId=1766632201000-5e6f7a8b][1.0.0][error] errCode=ERR_BATT_SERVICE_UNAVAILABLE, errMsg=...
[sessionId=1766632201000-5e6f7a8b][1.0.0][finish] status=failed durationMs=3 errCode=ERR_BATT_SERVICE_UNAVAILABLE
```

查看日志：

```bash
hilog -T BatteryManagerCli
```

## 编译

```bash
# 在产品配置或 gn args 中打开 feature flag
battery_manager_feature_support_battery_cli=true

# 编译
./build.sh --product-name rk3568 \
    --build-target //base/powermgr/battery_manager/tools/ohos-batteryManager:ohos-batteryManager \
    --ccache

# 安装路径
/system/bin/cli_tool/executable/ohos-batteryManager
```
