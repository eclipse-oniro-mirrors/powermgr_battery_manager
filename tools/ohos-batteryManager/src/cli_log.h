/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef CLI_LOG_H
#define CLI_LOG_H

#include <string>

#include "hilog/log.h"

// CLI 工具元信息，供日志宏与工具代码直接使用
inline constexpr const char* CLI_TOOL_NAME = "ohos-batteryManager";
inline constexpr const char* CLI_TOOL_VERSION = "1.0.0";

namespace OHOS {
namespace PowerMgr {

#ifdef CLI_HILOGE
#undef CLI_HILOGE
#endif

#ifdef CLI_HILOGW
#undef CLI_HILOGW
#endif

#ifdef CLI_HILOGI
#undef CLI_HILOGI
#endif

#ifdef CLI_HILOGD
#undef CLI_HILOGD
#endif

inline constexpr unsigned int CLI_DOMAIN_ID = 0xD002921;
inline constexpr const char* CLI_TAG = "batteryManagerCli";

// sessionId 贯穿单次调用，用于聚合检索；每次 HandleCommand 进入时重新生成
void InitCliSessionId();
const std::string& GetCliSessionId();

#define CLI_HILOGE(fmt, ...)                                                       \
    ((void)HILOG_IMPL(LOG_CORE, LOG_ERROR, OHOS::PowerMgr::CLI_DOMAIN_ID,             \
        OHOS::PowerMgr::CLI_TAG, "[sessionId=%{public}s][%{public}s]" fmt, \
        OHOS::PowerMgr::GetCliSessionId().c_str(), CLI_TOOL_VERSION, ##__VA_ARGS__))
#define CLI_HILOGW(fmt, ...)                                                       \
    ((void)HILOG_IMPL(LOG_CORE, LOG_WARN, OHOS::PowerMgr::CLI_DOMAIN_ID,             \
        OHOS::PowerMgr::CLI_TAG, "[sessionId=%{public}s][%{public}s]" fmt, \
        OHOS::PowerMgr::GetCliSessionId().c_str(), CLI_TOOL_VERSION, ##__VA_ARGS__))
#define CLI_HILOGI(fmt, ...)                                                       \
    ((void)HILOG_IMPL(LOG_CORE, LOG_INFO, OHOS::PowerMgr::CLI_DOMAIN_ID,             \
        OHOS::PowerMgr::CLI_TAG, "[sessionId=%{public}s][%{public}s]" fmt, \
        OHOS::PowerMgr::GetCliSessionId().c_str(), CLI_TOOL_VERSION, ##__VA_ARGS__))
#define CLI_HILOGD(fmt, ...)                                                       \
    ((void)HILOG_IMPL(LOG_CORE, LOG_DEBUG, OHOS::PowerMgr::CLI_DOMAIN_ID,             \
        OHOS::PowerMgr::CLI_TAG, "[sessionId=%{public}s][%{public}s]" fmt, \
        OHOS::PowerMgr::GetCliSessionId().c_str(), CLI_TOOL_VERSION, ##__VA_ARGS__))
} // namespace PowerMgr
} // namespace OHOS

#endif // CLI_LOG_H