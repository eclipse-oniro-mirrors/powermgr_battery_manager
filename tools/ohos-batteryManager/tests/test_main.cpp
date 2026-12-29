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

#include <gtest/gtest.h>
#include <cstdio>
#include <cstring>
#include <string>
#include <sstream>
#include <regex>

#include "battery_info.h"
#include "battery_srv_client.h"
#include "battery_srv_errors.h"
#include "cli_handler.h"
#include "cli_log.h"
#include "cJSON.h"

using namespace testing::ext;

namespace {
int32_t g_capacityRet = 0;
int32_t g_totalEnergyRet = 0;
int32_t g_remainEnergyRet = 0;
constexpr int32_t MOCK_CAPACITY = 85;
constexpr int32_t MOCK_TOTAL_ENERGY = 4000;
constexpr int32_t MOCK_REMAIN_ENERGY = 3200;

/**
 * @brief Emit a DFX test log (DFX 8.3) via CLI_HILOGI, sharing the maintenance
 * log's sessionId. The JSON is passed as a "%{public}s" argument so hilog does
 * not interpret its braces as format specs.
 */
void EmitTestLog(const std::string& input, int exitCode, int expectedExitCode)
{
    std::string output = "exitCode=" + std::to_string(exitCode);
    std::string expected = "exitCode=" + std::to_string(expectedExitCode);
    std::string assertion = (exitCode == expectedExitCode) ? "pass" : "fail";

    cJSON* root = cJSON_CreateObject();
    if (root == nullptr) {
        return;
    }
    cJSON_AddStringToObject(root, "sessionID", OHOS::PowerMgr::GetCliSessionId().c_str());
    cJSON_AddStringToObject(root, "input", input.c_str());
    cJSON_AddStringToObject(root, "output", output.c_str());
    cJSON_AddStringToObject(root, "expected", expected.c_str());
    cJSON_AddStringToObject(root, "assertion", assertion.c_str());

    char* jsonStr = cJSON_PrintUnformatted(root);
    if (jsonStr != nullptr) {
        CLI_HILOGI("%{public}s", jsonStr);
        cJSON_free(jsonStr);
    }
    cJSON_Delete(root);
}

std::string MakeTestInput(int argc, char* argv[])
{
    std::string input;
    for (int i = 0; i < argc; ++i) {
        if (!input.empty()) {
            input += " ";
        }
        input += argv[i];
    }
    return input;
}
}

namespace OHOS::PowerMgr {
int32_t BatterySrvClient::GetCapacity()
{
    return g_capacityRet;
}

int32_t BatterySrvClient::GetTotalEnergy()
{
    return g_totalEnergyRet;
}

int32_t BatterySrvClient::GetRemainEnergy()
{
    return g_remainEnergyRet;
}
}

class BatteryManagerCliTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp();
    void TearDown();
};

void BatteryManagerCliTest::SetUpTestCase() {}
void BatteryManagerCliTest::TearDownTestCase() {}
void BatteryManagerCliTest::SetUp()
{
    g_capacityRet = MOCK_CAPACITY;
    g_totalEnergyRet = MOCK_TOTAL_ENERGY;
    g_remainEnergyRet = MOCK_REMAIN_ENERGY;
}
void BatteryManagerCliTest::TearDown() {}

/**
 * @tc.name: BatteryManagerCliTest_001
 * @tc.desc: Test no arguments returns error (argc < 2 path)
 */
HWTEST_F(BatteryManagerCliTest, BatteryManagerCliTest_001, TestSize.Level1)
{
    char prog[] = "ohos-batteryManager";
    char* argv[] = { prog };
    int ret = HandleCommand(1, argv);
    EmitTestLog(MakeTestInput(1, argv), ret, 1);
    EXPECT_EQ(ret, 1);
}

/**
 * @tc.name: BatteryManagerCliTest_002
 * @tc.desc: Test unknown command returns error
 */
HWTEST_F(BatteryManagerCliTest, BatteryManagerCliTest_002, TestSize.Level1)
{
    char prog[] = "ohos-batteryManager";
    char cmd[] = "unknown-cmd";
    char* argv[] = { prog, cmd };
    int ret = HandleCommand(2, argv);
    EmitTestLog(MakeTestInput(2, argv), ret, 1);
    EXPECT_EQ(ret, 1);
}

/**
 * @tc.name: BatteryManagerCliTest_003
 * @tc.desc: Test "help" is treated as unknown command (no help subcommand)
 */
HWTEST_F(BatteryManagerCliTest, BatteryManagerCliTest_003, TestSize.Level1)
{
    char prog[] = "ohos-batteryManager";
    char cmd[] = "help";
    char* argv[] = { prog, cmd };
    int ret = HandleCommand(2, argv);
    EmitTestLog(MakeTestInput(2, argv), ret, 1);
    EXPECT_EQ(ret, 1);
}

/**
 * @tc.name: BatteryManagerCliTest_004
 * @tc.desc: Test capacity command returns success with valid value
 */
HWTEST_F(BatteryManagerCliTest, BatteryManagerCliTest_004, TestSize.Level1)
{
    char prog[] = "ohos-batteryManager";
    char cmd[] = "capacity";
    char* argv[] = { prog, cmd };
    int ret = HandleCommand(2, argv);
    EmitTestLog(MakeTestInput(2, argv), ret, 0);
    EXPECT_EQ(ret, 0);
}

/**
 * @tc.name: BatteryManagerCliTest_005
 * @tc.desc: Test capacity command with extra arguments returns error
 */
HWTEST_F(BatteryManagerCliTest, BatteryManagerCliTest_005, TestSize.Level1)
{
    char prog[] = "ohos-batteryManager";
    char cmd[] = "capacity";
    char extra[] = "extra_arg";
    char* argv[] = { prog, cmd, extra };
    int ret = HandleCommand(3, argv);
    EmitTestLog(MakeTestInput(3, argv), ret, 1);
    EXPECT_EQ(ret, 1);
}

/**
 * @tc.name: BatteryManagerCliTest_006
 * @tc.desc: Test capacity command fails when service returns INVALID_BATT_INT_VALUE
 */
HWTEST_F(BatteryManagerCliTest, BatteryManagerCliTest_006, TestSize.Level1)
{
    g_capacityRet = OHOS::PowerMgr::INVALID_BATT_INT_VALUE;
    char prog[] = "ohos-batteryManager";
    char cmd[] = "capacity";
    char* argv[] = { prog, cmd };
    int ret = HandleCommand(2, argv);
    EmitTestLog(MakeTestInput(2, argv) + " (invalid-service-value)", ret, 1);
    EXPECT_EQ(ret, 1);
}

/**
 * @tc.name: BatteryManagerCliTest_007
 * @tc.desc: Test total-energy command returns success with valid value
 */
HWTEST_F(BatteryManagerCliTest, BatteryManagerCliTest_007, TestSize.Level1)
{
    char prog[] = "ohos-batteryManager";
    char cmd[] = "total-energy";
    char* argv[] = { prog, cmd };
    int ret = HandleCommand(2, argv);
    EmitTestLog(MakeTestInput(2, argv), ret, 0);
    EXPECT_EQ(ret, 0);
}

/**
 * @tc.name: BatteryManagerCliTest_008
 * @tc.desc: Test total-energy command with extra arguments returns error
 */
HWTEST_F(BatteryManagerCliTest, BatteryManagerCliTest_008, TestSize.Level1)
{
    char prog[] = "ohos-batteryManager";
    char cmd[] = "total-energy";
    char extra[] = "extra_arg";
    char* argv[] = { prog, cmd, extra };
    int ret = HandleCommand(3, argv);
    EmitTestLog(MakeTestInput(3, argv), ret, 1);
    EXPECT_EQ(ret, 1);
}

/**
 * @tc.name: BatteryManagerCliTest_009
 * @tc.desc: Test total-energy command fails when service returns INVALID_BATT_INT_VALUE
 */
HWTEST_F(BatteryManagerCliTest, BatteryManagerCliTest_009, TestSize.Level1)
{
    g_totalEnergyRet = OHOS::PowerMgr::INVALID_BATT_INT_VALUE;
    char prog[] = "ohos-batteryManager";
    char cmd[] = "total-energy";
    char* argv[] = { prog, cmd };
    int ret = HandleCommand(2, argv);
    EmitTestLog(MakeTestInput(2, argv) + " (invalid-service-value)", ret, 1);
    EXPECT_EQ(ret, 1);
}

/**
 * @tc.name: BatteryManagerCliTest_010
 * @tc.desc: Test remain-energy command returns success with valid value
 */
HWTEST_F(BatteryManagerCliTest, BatteryManagerCliTest_010, TestSize.Level1)
{
    char prog[] = "ohos-batteryManager";
    char cmd[] = "remain-energy";
    char* argv[] = { prog, cmd };
    int ret = HandleCommand(2, argv);
    EmitTestLog(MakeTestInput(2, argv), ret, 0);
    EXPECT_EQ(ret, 0);
}

/**
 * @tc.name: BatteryManagerCliTest_011
 * @tc.desc: Test remain-energy command with extra arguments returns error
 */
HWTEST_F(BatteryManagerCliTest, BatteryManagerCliTest_011, TestSize.Level1)
{
    char prog[] = "ohos-batteryManager";
    char cmd[] = "remain-energy";
    char extra[] = "extra_arg";
    char* argv[] = { prog, cmd, extra };
    int ret = HandleCommand(3, argv);
    EmitTestLog(MakeTestInput(3, argv), ret, 1);
    EXPECT_EQ(ret, 1);
}

/**
 * @tc.name: BatteryManagerCliTest_012
 * @tc.desc: Test remain-energy command fails when service returns INVALID_BATT_INT_VALUE
 */
HWTEST_F(BatteryManagerCliTest, BatteryManagerCliTest_012, TestSize.Level1)
{
    g_remainEnergyRet = OHOS::PowerMgr::INVALID_BATT_INT_VALUE;
    char prog[] = "ohos-batteryManager";
    char cmd[] = "remain-energy";
    char* argv[] = { prog, cmd };
    int ret = HandleCommand(2, argv);
    EmitTestLog(MakeTestInput(2, argv) + " (invalid-service-value)", ret, 1);
    EXPECT_EQ(ret, 1);
}

/**
 * @tc.name: BatteryManagerCliTest_013
 * @tc.desc: Test capacity with boundary value 0
 */
HWTEST_F(BatteryManagerCliTest, BatteryManagerCliTest_013, TestSize.Level1)
{
    g_capacityRet = 0;
    char prog[] = "ohos-batteryManager";
    char cmd[] = "capacity";
    char* argv[] = { prog, cmd };
    int ret = HandleCommand(2, argv);
    EmitTestLog(MakeTestInput(2, argv) + " (service-value=0)", ret, 0);
    EXPECT_EQ(ret, 0);
}

/**
 * @tc.name: BatteryManagerCliTest_014
 * @tc.desc: Test capacity with boundary value 100
 */
HWTEST_F(BatteryManagerCliTest, BatteryManagerCliTest_014, TestSize.Level1)
{
    g_capacityRet = 100;
    char prog[] = "ohos-batteryManager";
    char cmd[] = "capacity";
    char* argv[] = { prog, cmd };
    int ret = HandleCommand(2, argv);
    EmitTestLog(MakeTestInput(2, argv) + " (service-value=100)", ret, 0);
    EXPECT_EQ(ret, 0);
}

/**
 * @tc.name: BatteryManagerCliTest_015
 * @tc.desc: Test capacity with non-INVALID negative value still succeeds
 */
HWTEST_F(BatteryManagerCliTest, BatteryManagerCliTest_015, TestSize.Level1)
{
    g_capacityRet = -2;
    char prog[] = "ohos-batteryManager";
    char cmd[] = "capacity";
    char* argv[] = { prog, cmd };
    int ret = HandleCommand(2, argv);
    EmitTestLog(MakeTestInput(2, argv) + " (service-value=-2)", ret, 0);
    EXPECT_EQ(ret, 0);
}

/**
 * @tc.name: BatteryManagerCliTest_016
 * @tc.desc: Test all three commands can be called sequentially
 */
HWTEST_F(BatteryManagerCliTest, BatteryManagerCliTest_016, TestSize.Level1)
{
    char prog[] = "ohos-batteryManager";
    char capacityCmd[] = "capacity";
    char totalEnergyCmd[] = "total-energy";
    char remainEnergyCmd[] = "remain-energy";

    char* argv1[] = { prog, capacityCmd };
    int ret1 = HandleCommand(2, argv1);
    EmitTestLog(MakeTestInput(2, argv1), ret1, 0);
    EXPECT_EQ(ret1, 0);

    char* argv2[] = { prog, totalEnergyCmd };
    int ret2 = HandleCommand(2, argv2);
    EmitTestLog(MakeTestInput(2, argv2), ret2, 0);
    EXPECT_EQ(ret2, 0);

    char* argv3[] = { prog, remainEnergyCmd };
    int ret3 = HandleCommand(2, argv3);
    EmitTestLog(MakeTestInput(2, argv3), ret3, 0);
    EXPECT_EQ(ret3, 0);
}

/**
 * @tc.name: BatteryManagerCliTest_017
 * @tc.desc: Test total-energy command with zero value
 */
HWTEST_F(BatteryManagerCliTest, BatteryManagerCliTest_017, TestSize.Level1)
{
    g_totalEnergyRet = 0;
    char prog[] = "ohos-batteryManager";
    char cmd[] = "total-energy";
    char* argv[] = { prog, cmd };
    int ret = HandleCommand(2, argv);
    EmitTestLog(MakeTestInput(2, argv) + " (service-value=0)", ret, 0);
    EXPECT_EQ(ret, 0);
}

/**
 * @tc.name: BatteryManagerCliTest_018
 * @tc.desc: Test remain-energy command with zero value
 */
HWTEST_F(BatteryManagerCliTest, BatteryManagerCliTest_018, TestSize.Level1)
{
    g_remainEnergyRet = 0;
    char prog[] = "ohos-batteryManager";
    char cmd[] = "remain-energy";
    char* argv[] = { prog, cmd };
    int ret = HandleCommand(2, argv);
    EmitTestLog(MakeTestInput(2, argv) + " (service-value=0)", ret, 0);
    EXPECT_EQ(ret, 0);
}

/**
 * @tc.name: BatteryManagerCliTest_019
 * @tc.desc: Test --help flag at top level shows full help and returns success
 */
HWTEST_F(BatteryManagerCliTest, BatteryManagerCliTest_019, TestSize.Level1)
{
    char prog[] = "ohos-batteryManager";
    char helpFlag[] = "--help";
    char* argv[] = { prog, helpFlag };
    int ret = HandleCommand(2, argv);
    EmitTestLog(MakeTestInput(2, argv), ret, 0);
    EXPECT_EQ(ret, 0);
}

/**
 * @tc.name: BatteryManagerCliTest_020
 * @tc.desc: Test capacity --help shows subcommand help
 */
HWTEST_F(BatteryManagerCliTest, BatteryManagerCliTest_020, TestSize.Level1)
{
    char prog[] = "ohos-batteryManager";
    char cmd[] = "capacity";
    char helpFlag[] = "--help";
    char* argv[] = { prog, cmd, helpFlag };
    int ret = HandleCommand(3, argv);
    EmitTestLog(MakeTestInput(3, argv), ret, 0);
    EXPECT_EQ(ret, 0);
}

/**
 * @tc.name: BatteryManagerCliTest_021
 * @tc.desc: Test total-energy --help shows subcommand help
 */
HWTEST_F(BatteryManagerCliTest, BatteryManagerCliTest_021, TestSize.Level1)
{
    char prog[] = "ohos-batteryManager";
    char cmd[] = "total-energy";
    char helpFlag[] = "--help";
    char* argv[] = { prog, cmd, helpFlag };
    int ret = HandleCommand(3, argv);
    EmitTestLog(MakeTestInput(3, argv), ret, 0);
    EXPECT_EQ(ret, 0);
}

/**
 * @tc.name: BatteryManagerCliTest_022
 * @tc.desc: Test remain-energy --help shows subcommand help
 */
HWTEST_F(BatteryManagerCliTest, BatteryManagerCliTest_022, TestSize.Level1)
{
    char prog[] = "ohos-batteryManager";
    char cmd[] = "remain-energy";
    char helpFlag[] = "--help";
    char* argv[] = { prog, cmd, helpFlag };
    int ret = HandleCommand(3, argv);
    EmitTestLog(MakeTestInput(3, argv), ret, 0);
    EXPECT_EQ(ret, 0);
}

/**
 * @tc.name: BatteryManagerCliTest_023
 * @tc.desc: Test --help after extra args still triggers subcommand help
 */
HWTEST_F(BatteryManagerCliTest, BatteryManagerCliTest_023, TestSize.Level1)
{
    char prog[] = "ohos-batteryManager";
    char cmd[] = "capacity";
    char arg1[] = "some_arg";
    char helpFlag[] = "--help";
    char* argv[] = { prog, cmd, arg1, helpFlag };
    int ret = HandleCommand(4, argv);
    EmitTestLog(MakeTestInput(4, argv), ret, 0);
    EXPECT_EQ(ret, 0);
}

/**
 * @tc.name: BatteryManagerCliTest_024
 * @tc.desc: Test total-energy with non-INVALID negative value still succeeds
 */
HWTEST_F(BatteryManagerCliTest, BatteryManagerCliTest_024, TestSize.Level1)
{
    g_totalEnergyRet = -2;
    char prog[] = "ohos-batteryManager";
    char cmd[] = "total-energy";
    char* argv[] = { prog, cmd };
    int ret = HandleCommand(2, argv);
    EmitTestLog(MakeTestInput(2, argv) + " (service-value=-2)", ret, 0);
    EXPECT_EQ(ret, 0);
}

/**
 * @tc.name: BatteryManagerCliTest_025
 * @tc.desc: Test remain-energy with non-INVALID negative value still succeeds
 */
HWTEST_F(BatteryManagerCliTest, BatteryManagerCliTest_025, TestSize.Level1)
{
    g_remainEnergyRet = -2;
    char prog[] = "ohos-batteryManager";
    char cmd[] = "remain-energy";
    char* argv[] = { prog, cmd };
    int ret = HandleCommand(2, argv);
    EmitTestLog(MakeTestInput(2, argv) + " (service-value=-2)", ret, 0);
    EXPECT_EQ(ret, 0);
}

/**
 * @tc.name: BatteryManagerCliTest_026
 * @tc.desc: Test capacity with multiple extra arguments returns error
 */
HWTEST_F(BatteryManagerCliTest, BatteryManagerCliTest_026, TestSize.Level1)
{
    char prog[] = "ohos-batteryManager";
    char cmd[] = "capacity";
    char extra1[] = "arg1";
    char extra2[] = "arg2";
    char* argv[] = { prog, cmd, extra1, extra2 };
    int ret = HandleCommand(4, argv);
    EmitTestLog(MakeTestInput(4, argv), ret, 1);
    EXPECT_EQ(ret, 1);
}

/**
 * @tc.name: BatteryManagerCliTest_027
 * @tc.desc: Test total-energy with multiple extra arguments returns error
 */
HWTEST_F(BatteryManagerCliTest, BatteryManagerCliTest_027, TestSize.Level1)
{
    char prog[] = "ohos-batteryManager";
    char cmd[] = "total-energy";
    char extra1[] = "arg1";
    char extra2[] = "arg2";
    char* argv[] = { prog, cmd, extra1, extra2 };
    int ret = HandleCommand(4, argv);
    EmitTestLog(MakeTestInput(4, argv), ret, 1);
    EXPECT_EQ(ret, 1);
}

/**
 * @tc.name: BatteryManagerCliTest_028
 * @tc.desc: Test remain-energy with multiple extra arguments returns error
 */
HWTEST_F(BatteryManagerCliTest, BatteryManagerCliTest_028, TestSize.Level1)
{
    char prog[] = "ohos-batteryManager";
    char cmd[] = "remain-energy";
    char extra1[] = "arg1";
    char extra2[] = "arg2";
    char* argv[] = { prog, cmd, extra1, extra2 };
    int ret = HandleCommand(4, argv);
    EmitTestLog(MakeTestInput(4, argv), ret, 1);
    EXPECT_EQ(ret, 1);
}

/**
 * @tc.name: BatteryManagerCliTest_029
 * @tc.desc: Test capacity with large positive value succeeds
 */
HWTEST_F(BatteryManagerCliTest, BatteryManagerCliTest_029, TestSize.Level1)
{
    g_capacityRet = 10000;
    char prog[] = "ohos-batteryManager";
    char cmd[] = "capacity";
    char* argv[] = { prog, cmd };
    int ret = HandleCommand(2, argv);
    EmitTestLog(MakeTestInput(2, argv) + " (service-value=10000)", ret, 0);
    EXPECT_EQ(ret, 0);
}

/**
 * @tc.name: BatteryManagerCliTest_030
 * @tc.desc: Test repeated execution of same command succeeds
 */
HWTEST_F(BatteryManagerCliTest, BatteryManagerCliTest_030, TestSize.Level1)
{
    char prog[] = "ohos-batteryManager";
    char cmd[] = "capacity";
    char* argv[] = { prog, cmd };
    int ret1 = HandleCommand(2, argv);
    EmitTestLog(MakeTestInput(2, argv) + " (run-1)", ret1, 0);
    EXPECT_EQ(ret1, 0);
    int ret2 = HandleCommand(2, argv);
    EmitTestLog(MakeTestInput(2, argv) + " (run-2)", ret2, 0);
    EXPECT_EQ(ret2, 0);
}

/**
 * @tc.name: BatteryManagerCliTest_031
 * @tc.desc: Test unknown-cmd --help returns error (PrintSubcommandHelp find failure)
 */
HWTEST_F(BatteryManagerCliTest, BatteryManagerCliTest_031, TestSize.Level1)
{
    char prog[] = "ohos-batteryManager";
    char cmd[] = "nonexistent";
    char helpFlag[] = "--help";
    char* argv[] = { prog, cmd, helpFlag };
    int ret = HandleCommand(3, argv);
    EmitTestLog(MakeTestInput(3, argv), ret, 1);
    EXPECT_EQ(ret, 1);
}

/**
 * @tc.name: BatteryManagerCliTest_032
 * @tc.desc: Test help --help triggers PrintFullHelp (argv[1]=="--help" path)
 */
HWTEST_F(BatteryManagerCliTest, BatteryManagerCliTest_032, TestSize.Level1)
{
    char prog[] = "ohos-batteryManager";
    char helpFlag[] = "--help";
    char extra[] = "--help";
    char* argv[] = { prog, helpFlag, extra };
    int ret = HandleCommand(3, argv);
    EmitTestLog(MakeTestInput(3, argv), ret, 0);
    EXPECT_EQ(ret, 0);
}

/**
 * @tc.name: BatteryManagerCliTest_035
 * @tc.desc: Test --version outputs version and returns success (spec 3.8)
 */
HWTEST_F(BatteryManagerCliTest, BatteryManagerCliTest_035, TestSize.Level1)
{
    char prog[] = "ohos-batteryManager";
    char versionFlag[] = "--version";
    char* argv[] = { prog, versionFlag };
    int ret = HandleCommand(2, argv);
    EmitTestLog(MakeTestInput(2, argv), ret, 0);
    EXPECT_EQ(ret, 0);
}

/**
 * @tc.name: BatteryManagerCliTest_036
 * @tc.desc: Test DFX test log emission and sessionId format/consistency (DFX-6/DFX-7)
 */
HWTEST_F(BatteryManagerCliTest, BatteryManagerCliTest_036, TestSize.Level1)
{
    char prog[] = "ohos-batteryManager";
    char cmd[] = "capacity";
    char* argv[] = { prog, cmd };
    int ret = HandleCommand(2, argv);

    // sessionId is generated once per process by HandleCommand -> InitCliSessionId.
    // Do not assume a per-case unique value; only check presence and format.
    const std::string& sessionId = OHOS::PowerMgr::GetCliSessionId();
    EXPECT_FALSE(sessionId.empty());
    EXPECT_TRUE(std::regex_match(sessionId, std::regex("^[0-9]+-[0-9a-f]+$")));

    EmitTestLog(MakeTestInput(2, argv), ret, 0);
    EXPECT_EQ(ret, 0);
}