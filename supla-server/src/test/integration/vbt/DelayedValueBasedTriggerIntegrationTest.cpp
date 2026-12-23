/*
 Copyright (C) AC SOFTWARE SP. Z O.O.

 This program is free software; you can redistribute it and/or
 modify it under the terms of the GNU General Public License
 as published by the Free Software Foundation; either version 2
 of the License, or (at your option) any later version.

 This program is distributed in the hope that it will be useful,
 but WITHOUT ANY WARRANTY; without even the implied warranty of
 MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 GNU General Public License for more details.

 You should have received a copy of the GNU General Public License
 along with this program; if not, write to the Free Software
 Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.
 */

#include "DelayedValueBasedTriggerIntegrationTest.h"

#include <chrono>
#include <cstring>
#include <future>
#include <memory>
#include <mutex>
#include <string>

#include "device/extended_value/channel_general_purpose_text_extended_value.h"
#include "device/value/channel_onoff_value.h"
#include "log.h"
#include "proto.h"

namespace testing {

namespace {

TSuplaChannelExtendedValue make_general_purpose_text_extended_value(
    const char *text) {
  TSuplaChannelExtendedValue result = {};
  result.type = EV_TYPE_GENERAL_PURPOSE_TEXT;
  const size_t text_size = std::strlen(text);
  result.size = SUPLA_GENERAL_PURPOSE_TEXT_PAYLOAD_HEADER_SIZE + text_size;
  std::memcpy(result.value + SUPLA_GENERAL_PURPOSE_TEXT_PAYLOAD_HEADER_SIZE,
              text, text_size);
  return result;
}

class GeneralPurposeTextValueWithTemplateData
    : public supla_channel_general_purpose_text_extended_value {
 public:
  GeneralPurposeTextValueWithTemplateData(
      const TSuplaChannelExtendedValue *value, int revision)
      : supla_channel_general_purpose_text_extended_value(value),
        revision(revision) {}

  nlohmann::json get_template_data(void) override {
    nlohmann::json result =
        supla_channel_general_purpose_text_extended_value::get_template_data();
    result["revision"] = revision;
    return result;
  }

 private:
  int revision;
};

}  // namespace

DelayedValueBasedTriggerIntegrationTest::
DelayedValueBasedTriggerIntegrationTest() : IntegrationTest(), Test() {
  user = nullptr;
}

DelayedValueBasedTriggerIntegrationTest::
~DelayedValueBasedTriggerIntegrationTest() {}

void DelayedValueBasedTriggerIntegrationTest::SetUp() {
  user = supla_user::find(2, true);
  initTestDatabase();
  runSqlScript("AddDelayedValueBasedTriggers.sql");
  actionExecutor = new ActionExecutorGmock();
  propertyGetter = new ChannelPropertyGetterMock();
  scheduler = new supla_vbt_scheduler(actionExecutor, propertyGetter);
  triggers = new ValueBasedTriggersMock(user);
  ON_CALL(*triggers, get_scheduler).WillByDefault(Return(scheduler));
  triggers->load();
  Test::SetUp();
}

void DelayedValueBasedTriggerIntegrationTest::TearDown() {
  Test::TearDown();
  delete scheduler;
  delete triggers;
  delete user;
}

TEST_F(DelayedValueBasedTriggerIntegrationTest, singleAction) {
  supla_channel_onoff_value oldv, newv;
  newv.set_on(true);

  auto start = std::chrono::steady_clock::now();
  std::chrono::steady_clock::time_point fire;

  EXPECT_CALL(*actionExecutor, set_on(true, _))
      .WillOnce([&fire](bool on, unsigned long long duration_ms) -> void {
        fire = std::chrono::steady_clock::now();
      });

  triggers->on_value_changed(supla_caller(ctIPC), 140, &oldv, &newv,
                             actionExecutor, propertyGetter);

  usleep(1500000);

  auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(fire - start)
                .count();
  EXPECT_GT(ms, 1000);
  EXPECT_LT(ms, 1400);
}

TEST_F(DelayedValueBasedTriggerIntegrationTest, inactive) {
  runSqlScript("SetValueBasedTriggerInactive.sql");
  triggers->load();

  supla_channel_onoff_value oldv, newv;
  newv.set_on(true);

  EXPECT_CALL(*actionExecutor, set_on(true, _)).Times(0);

  triggers->on_value_changed(supla_caller(ctIPC), 140, &oldv, &newv,
                             actionExecutor, propertyGetter);

  usleep(1500000);
}

TEST_F(DelayedValueBasedTriggerIntegrationTest,
       anotherMatchingValueWhileWaiting) {
  supla_channel_temphum_value oldv(SUPLA_CHANNELTYPE_HUMIDITYANDTEMPSENSOR,
                                   SUPLA_CHANNELFNC_HUMIDITYANDTEMPERATURE,
                                   25.15, 49);
  supla_channel_temphum_value newv(SUPLA_CHANNELTYPE_HUMIDITYANDTEMPSENSOR,
                                   SUPLA_CHANNELFNC_HUMIDITYANDTEMPERATURE,
                                   25.15, 50);
  supla_channel_temphum_value another_newv(
      SUPLA_CHANNELTYPE_HUMIDITYANDTEMPSENSOR,
      SUPLA_CHANNELFNC_HUMIDITYANDTEMPERATURE, 25.15, 55);

  auto start = std::chrono::steady_clock::now();
  std::chrono::steady_clock::time_point fire;

  EXPECT_CALL(*actionExecutor, set_on(true, _))
      .WillOnce([&fire](bool on, unsigned long long duration_ms) -> void {
        fire = std::chrono::steady_clock::now();
      });

  triggers->on_value_changed(supla_caller(ctIPC), 158, &oldv, &newv,
                             actionExecutor, propertyGetter);

  triggers->on_value_changed(supla_caller(ctIPC), 158, &newv, &another_newv,
                             actionExecutor, propertyGetter);

  usleep(1500000);

  auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(fire - start)
                .count();
  EXPECT_GT(ms, 1000);
  EXPECT_LT(ms, 1500);
}

TEST_F(DelayedValueBasedTriggerIntegrationTest, resumeAndFireAgain) {
  supla_channel_temphum_value oldv(SUPLA_CHANNELTYPE_HUMIDITYANDTEMPSENSOR,
                                   SUPLA_CHANNELFNC_HUMIDITYANDTEMPERATURE,
                                   25.15, 49),
      newv(SUPLA_CHANNELTYPE_HUMIDITYANDTEMPSENSOR,
           SUPLA_CHANNELFNC_HUMIDITYANDTEMPERATURE, 25.15, 50);

  auto start = std::chrono::steady_clock::now();
  int counter = 0;
  std::mutex mutex;
  std::condition_variable completed;

  EXPECT_CALL(*actionExecutor, set_on(true, _))
      .Times(2)
      .WillRepeatedly(
          [&start, &counter, &oldv, &newv, &mutex, &completed, this](
                          bool on, unsigned long long duration_ms) -> void {
        std::lock_guard<std::mutex> lock(mutex);
        auto fire = std::chrono::steady_clock::now();
        auto ms =
            std::chrono::duration<double, std::milli>(fire - start)
                .count();
        EXPECT_GT(ms, 1000);
        EXPECT_LT(ms, 1300);

        start = std::chrono::steady_clock::now();

        if (counter == 0) {
          // resume

          supla_channel_temphum_value resumev(
              SUPLA_CHANNELTYPE_HUMIDITYANDTEMPSENSOR,
              SUPLA_CHANNELFNC_HUMIDITYANDTEMPERATURE, 25.15, 5);

          triggers->on_value_changed(supla_caller(ctIPC), 158, &newv, &resumev,
                                     actionExecutor, propertyGetter);

          triggers->on_value_changed(supla_caller(ctIPC), 158, &oldv, &newv,
                                     actionExecutor, propertyGetter);
        }

        counter++;
        completed.notify_one();
      });

  triggers->on_value_changed(supla_caller(ctIPC), 158, &oldv, &newv,
                             actionExecutor, propertyGetter);

  std::unique_lock<std::mutex> lock(mutex);
  EXPECT_TRUE(completed.wait_for(lock, std::chrono::seconds(3),
                                [&] { return counter == 2; }));
  EXPECT_EQ(counter, 2);
  lock.unlock();
  // The callbacks borrow this method's values. Join before they leave scope,
  // including the timeout path; TearDown also joins before freeing triggers.
  delete scheduler;
  scheduler = nullptr;
}

TEST_F(DelayedValueBasedTriggerIntegrationTest, fireAgainWithoutResume) {
  supla_channel_temphum_value oldv(SUPLA_CHANNELTYPE_HUMIDITYANDTEMPSENSOR,
                                   SUPLA_CHANNELFNC_HUMIDITYANDTEMPERATURE,
                                   25.15, 49),
      newv(SUPLA_CHANNELTYPE_HUMIDITYANDTEMPSENSOR,
           SUPLA_CHANNELFNC_HUMIDITYANDTEMPERATURE, 25.15, 50);

  auto start = std::chrono::steady_clock::now();
  std::chrono::steady_clock::time_point fire;

  EXPECT_CALL(*actionExecutor, set_on(true, _))
      .WillOnce([&fire, &oldv, &newv, this](
                    bool on, unsigned long long duration_ms) -> void {
        fire = std::chrono::steady_clock::now();

        triggers->on_value_changed(supla_caller(ctIPC), 158, &oldv, &newv,
                                   actionExecutor, propertyGetter);
      });

  triggers->on_value_changed(supla_caller(ctIPC), 158, &oldv, &newv,
                             actionExecutor, propertyGetter);

  usleep(2500000);

  auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(fire - start)
                .count();
  EXPECT_GT(ms, 1000);
  EXPECT_LT(ms, 1500);
}

TEST_F(DelayedValueBasedTriggerIntegrationTest, timerReset) {
  supla_channel_onoff_value v_true, v_false;
  v_true.set_on(true);
  v_false.set_on(false);

  auto start = std::chrono::steady_clock::now();
  std::chrono::steady_clock::time_point fire;

  EXPECT_CALL(*actionExecutor, set_on(true, _))
      .WillOnce([&fire](bool on, unsigned long long duration_ms) -> void {
        fire = std::chrono::steady_clock::now();
      });

  triggers->on_value_changed(supla_caller(ctIPC), 140, &v_false, &v_true,
                             actionExecutor, propertyGetter);

  usleep(500000);

  triggers->on_value_changed(supla_caller(ctIPC), 140, &v_true, &v_false,
                             actionExecutor, propertyGetter);

  triggers->on_value_changed(supla_caller(ctIPC), 140, &v_false, &v_true,
                             actionExecutor, propertyGetter);

  usleep(1500000);

  auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(fire - start)
                .count();
  EXPECT_GT(ms, 1500);
  EXPECT_LT(ms, 2000);
}

TEST_F(DelayedValueBasedTriggerIntegrationTest, multipleActions) {
  auto start = std::chrono::steady_clock::now();
  std::chrono::steady_clock::time_point fire;

  EXPECT_CALL(*actionExecutor, set_on(true, _))
      .Times(3)
      .WillRepeatedly([&fire](bool on, unsigned long long duration_ms) -> void {
        fire = std::chrono::steady_clock::now();
      });

  {
    supla_channel_onoff_value oldv, newv;
    newv.set_on(true);

    triggers->on_value_changed(supla_caller(ctIPC), 140, &oldv, &newv,
                               actionExecutor, propertyGetter);

    triggers->on_value_changed(supla_caller(ctIPC), 141, &oldv, &newv,
                               actionExecutor, propertyGetter);
  }

  {
    supla_channel_temphum_value oldv(SUPLA_CHANNELTYPE_HUMIDITYANDTEMPSENSOR,
                                     SUPLA_CHANNELFNC_HUMIDITYANDTEMPERATURE,
                                     25.15, 49),
        newv(SUPLA_CHANNELTYPE_HUMIDITYANDTEMPSENSOR,
             SUPLA_CHANNELFNC_HUMIDITYANDTEMPERATURE, 25.15, 50);

    triggers->on_value_changed(supla_caller(ctIPC), 158, &oldv, &newv,
                               actionExecutor, propertyGetter);
  }

  usleep(1500000);

  auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(fire - start)
                .count();
  EXPECT_GT(ms, 1000);
  EXPECT_LT(ms, 1400);
}

TEST_F(DelayedValueBasedTriggerIntegrationTest,
       generalPurposeTextPushNotificationAfterDuration) {
  runSqlScript("AddDelayedGeneralPurposeTextValueBasedTrigger.sql");
  triggers->load();

  auto gpt_trigger = triggers->get(34);
  ASSERT_TRUE(gpt_trigger != nullptr);
  EXPECT_EQ(gpt_trigger->get_channel_id(), 320);
  EXPECT_EQ(gpt_trigger->get_action_config().get_subject_type(),
            stPushNotification);
  EXPECT_EQ(gpt_trigger->get_action_config().get_subject_id(), 500);
  EXPECT_EQ(gpt_trigger->get_action_config().get_action_id(), ACTION_SEND);
  EXPECT_EQ(gpt_trigger->get_on_change_cnd().get_op(), op_eq);
  EXPECT_EQ(gpt_trigger->get_on_change_cnd().get_duration_sec(), 1);
  double latitude = 0;
  double longitude = 0;
  std::string timezone = user->get_timezone(&latitude, &longitude);
  EXPECT_TRUE(gpt_trigger->get_active_period().is_now_active(
      timezone.c_str(), latitude, longitude));

  auto old_raw = make_general_purpose_text_extended_value("before");
  supla_channel_general_purpose_text_extended_value oldv(&old_raw);

  auto match_raw = make_general_purpose_text_extended_value("match");
  supla_channel_general_purpose_text_extended_value matchv(&match_raw);

  auto start = std::chrono::steady_clock::now();
  auto direct_match = gpt_trigger->is_condition_met(320, &oldv, &matchv);
  _supla_int64_t direct_ms_left = 0;
  EXPECT_TRUE(direct_match.is_condition_met(&direct_ms_left));
  EXPECT_GT(direct_ms_left, 0);

  auto fire_time_promise =
      std::make_shared<std::promise<std::chrono::steady_clock::time_point>>();
  auto fire_time = fire_time_promise->get_future();

  EXPECT_CALL(*actionExecutor, send(_, _))
      .WillOnce([&, fire_time_promise](const supla_caller &caller,
                                       nlohmann::json *template_data) {
        fire_time_promise->set_value(std::chrono::steady_clock::now());
        EXPECT_EQ(actionExecutor->get_push_notification_id(), 500);
        ASSERT_NE(template_data, nullptr);
        EXPECT_EQ((*template_data)["value"].get<std::string>(), "match");
      });

  triggers->on_value_changed(supla_caller(ctIPC), 320, &oldv, &matchv,
                             actionExecutor, propertyGetter);

  ASSERT_EQ(fire_time.wait_for(std::chrono::seconds(3)),
            std::future_status::ready);

  auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                fire_time.get() - start)
                .count();
  EXPECT_GE(ms, 1000);
}

TEST_F(DelayedValueBasedTriggerIntegrationTest,
       generalPurposeTextDelayedNotificationUsesLatestTemplateData) {
  runSqlScript("AddDelayedGeneralPurposeTextValueBasedTrigger.sql");
  triggers->load();

  auto old_raw = make_general_purpose_text_extended_value("before");
  supla_channel_general_purpose_text_extended_value old_value(&old_raw);
  auto match_raw = make_general_purpose_text_extended_value("match");
  GeneralPurposeTextValueWithTemplateData first_match(&match_raw, 1);
  GeneralPurposeTextValueWithTemplateData latest_match(&match_raw, 2);

  auto fire_promise =
      std::make_shared<std::promise<std::chrono::steady_clock::time_point>>();
  auto fire_time = fire_promise->get_future();
  EXPECT_CALL(*actionExecutor, send(_, _))
      .WillOnce([fire_promise](const supla_caller &caller,
                               nlohmann::json *template_data) {
        ASSERT_NE(template_data, nullptr);
        EXPECT_EQ((*template_data)["revision"].get<int>(), 2);
        fire_promise->set_value(std::chrono::steady_clock::now());
      });

  triggers->on_value_changed(supla_caller(ctIPC), 320, &old_value, &first_match,
                             actionExecutor, propertyGetter);
  usleep(300000);
  triggers->on_value_changed(supla_caller(ctIPC), 320, &first_match,
                             &latest_match, actionExecutor, propertyGetter);

  EXPECT_EQ(fire_time.wait_for(std::chrono::seconds(3)),
            std::future_status::ready);
}

TEST_F(DelayedValueBasedTriggerIntegrationTest,
       generalPurposeTextPushNotificationResetsWhenValueChangesAway) {
  runSqlScript("AddDelayedGeneralPurposeTextValueBasedTrigger.sql");
  triggers->load();

  auto gpt_trigger = triggers->get(34);
  ASSERT_TRUE(gpt_trigger != nullptr);
  EXPECT_EQ(gpt_trigger->get_channel_id(), 320);
  EXPECT_EQ(gpt_trigger->get_action_config().get_subject_type(),
            stPushNotification);
  EXPECT_EQ(gpt_trigger->get_action_config().get_subject_id(), 500);
  EXPECT_EQ(gpt_trigger->get_action_config().get_action_id(), ACTION_SEND);
  EXPECT_EQ(gpt_trigger->get_on_change_cnd().get_op(), op_eq);
  EXPECT_EQ(gpt_trigger->get_on_change_cnd().get_duration_sec(), 1);
  double latitude = 0;
  double longitude = 0;
  std::string timezone = user->get_timezone(&latitude, &longitude);
  EXPECT_TRUE(gpt_trigger->get_active_period().is_now_active(
      timezone.c_str(), latitude, longitude));

  auto old_raw = make_general_purpose_text_extended_value("before");
  supla_channel_general_purpose_text_extended_value oldv(&old_raw);

  auto match_raw = make_general_purpose_text_extended_value("match");
  supla_channel_general_purpose_text_extended_value matchv(&match_raw);

  auto other_raw = make_general_purpose_text_extended_value("other");
  supla_channel_general_purpose_text_extended_value otherv(&other_raw);

  auto direct_match = gpt_trigger->is_condition_met(320, &oldv, &matchv);
  _supla_int64_t direct_ms_left = 0;
  EXPECT_TRUE(direct_match.is_condition_met(&direct_ms_left));
  EXPECT_GT(direct_ms_left, 0);

  auto start = std::chrono::steady_clock::now();
  std::chrono::steady_clock::time_point fire;

  EXPECT_CALL(*actionExecutor, send(_, _))
      .WillOnce([&](const supla_caller &caller, nlohmann::json *template_data) {
        fire = std::chrono::steady_clock::now();
        EXPECT_EQ(actionExecutor->get_push_notification_id(), 500);
        ASSERT_NE(template_data, nullptr);
        EXPECT_EQ((*template_data)["value"].get<std::string>(), "match");
      });

  triggers->on_value_changed(supla_caller(ctIPC), 320, &oldv, &matchv,
                             actionExecutor, propertyGetter);

  usleep(500000);

  triggers->on_value_changed(supla_caller(ctIPC), 320, &matchv, &otherv,
                             actionExecutor, propertyGetter);

  usleep(700000);

  triggers->on_value_changed(supla_caller(ctIPC), 320, &otherv, &matchv,
                             actionExecutor, propertyGetter);

  usleep(1100000);

  auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(fire - start)
                .count();
  EXPECT_GT(ms, 2100);
  EXPECT_LT(ms, 2600);
}

} /* namespace testing */
