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

#include "cli_log.h"

#include <chrono>
#include <cstdint>
#include <iomanip>
#include <sstream>
#include <string>
#include <sys/random.h>
#include <sys/types.h>

namespace OHOS {
namespace PowerMgr {
namespace {
// Process-wide unique sessionId storage; a function-local static object with lazy zero-initialization.
std::string& SessionIdStorage()
{
    static std::string sessionId;
    return sessionId;
}

std::string GenerateCliSessionId()
{
    auto now = std::chrono::system_clock::now();
    auto timestampMs = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
    uint32_t randomValue = 0;
    if (getrandom(&randomValue, sizeof(randomValue), 0) != static_cast<ssize_t>(sizeof(randomValue))) {
        randomValue = static_cast<uint32_t>(timestampMs);
    }
    std::ostringstream sessionId;
    // The timestamp segment uses decimal milliseconds; the random segment uses fixed-width 8-digit hexadecimal.
    sessionId << timestampMs << "-" << std::hex << std::setw(8) << std::setfill('0') << randomValue;
    return sessionId.str();
}
} // namespace

void InitCliSessionId()
{
    // Generated at process start before argument parsing; reused if already generated, so that the maintenance
    // log and the test log can be correlated by the same sessionId.
    if (SessionIdStorage().empty()) {
        SessionIdStorage() = GenerateCliSessionId();
    }
}

const std::string& GetCliSessionId()
{
    return SessionIdStorage();
}
} // namespace PowerMgr
} // namespace OHOS