// SPDX-FileCopyrightText: 2026 SUPLA contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include <cstdio>
#include <map>
#include <string>

#include "gtest/gtest.h"
#include "mqtt/mqtt_channel_message_provider.h"

namespace testing {

class InactiveControlProvider : public supla_mqtt_channel_message_provider {
 public:
  char offline = 0;

  supla_channel_availability_status get_channel_availability_status() override {
    return supla_channel_availability_status(offline, true);
  }

  bool discovery(const char *component, bool diagnostic, char **topic,
                 void **payload, size_t *size) {
    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "uniq_id", "unchanged");
    if (diagnostic) {
      cJSON_AddStringToObject(root, "entity_category", "diagnostic");
    }
    return ha_get_message(root, component, 0, false, topic, payload, size);
  }
};

class MqttInactiveControlTest : public Test {
 protected:
  _mqtt_db_data_row_channel_t row = {};
  InactiveControlProvider provider;

  void SetUp() override {
    row.user_id = 123456;
    row.device_id = 42;
    row.channel_id = 17;
    row.device_enabled = true;
    row.channel_type = SUPLA_CHANNELTYPE_RELAY;
    row.channel_func = SUPLA_CHANNELFNC_LIGHTSWITCH;
    snprintf(row.user_suid, sizeof(row.user_suid), "inactive-review");
    provider.set_data_row(&row);
  }

  std::map<std::string, std::string> channelDiscovery() {
    std::map<std::string, std::string> messages;
    char *topic = nullptr;
    void *payload = nullptr;
    size_t size = 0;
    while (provider.fetch("", &topic, &payload, &size)) {
      if (std::string(topic).find("homeassistant/") == 0) {
        messages[topic] = payload ? std::string(static_cast<char *>(payload),
                                               size) : "";
      }
      free(topic);
      free(payload);
      topic = nullptr;
      payload = nullptr;
      size = 0;
    }
    return messages;
  }
};

TEST_F(MqttInactiveControlTest, onlyExplicitInactiveStateWithdrawsControls) {
  for (const int function : {SUPLA_CHANNELFNC_POWERSWITCH,
                             SUPLA_CHANNELFNC_LIGHTSWITCH,
                             SUPLA_CHANNELFNC_CONTROLLINGTHEROLLERSHUTTER,
                             SUPLA_CHANNELFNC_HVAC_THERMOSTAT,
                             SUPLA_CHANNELFNC_VALVE_OPENCLOSE}) {
    row.channel_func = function;
    provider.set_data_row(&row);
    for (char state = 0; state <= SUPLA_CHANNEL_OFFLINE_FLAG_MAX; ++state) {
      provider.offline = state;
      char *topic = nullptr;
      void *payload = nullptr;
      size_t size = 0;
      ASSERT_TRUE(provider.discovery("switch", false, &topic, &payload, &size));
      EXPECT_EQ(payload == nullptr,
                state == SUPLA_CHANNEL_OFFLINE_FLAG_ONLINE_BUT_NOT_AVAILABLE);
      if (payload) {
        EXPECT_GT(size, 0U);
      } else {
        EXPECT_EQ(size, 0U);
      }
      free(topic);
      free(payload);
    }
  }
}

TEST_F(MqttInactiveControlTest, measurementsAndDiagnosticsArePreserved) {
  provider.offline = SUPLA_CHANNEL_OFFLINE_FLAG_ONLINE_BUT_NOT_AVAILABLE;
  row.channel_func = SUPLA_CHANNELFNC_HVAC_THERMOSTAT;
  for (const char *component : {"sensor", "binary_sensor", "switch"}) {
    char *topic = nullptr;
    void *payload = nullptr;
    size_t size = 0;
    const bool diagnostic = std::string(component) == "switch";
    ASSERT_TRUE(provider.discovery(component, diagnostic, &topic, &payload,
                                    &size));
    ASSERT_NE(payload, nullptr);
    EXPECT_GT(size, 0U);
    free(topic);
    free(payload);
  }
  row.channel_func = SUPLA_CHANNELFNC_ACTIONTRIGGER;
  EXPECT_FALSE(provider.is_control_function(row.channel_func));
  EXPECT_FALSE(provider.is_control_function(SUPLA_CHANNELFNC_THERMOMETER));
  EXPECT_FALSE(provider.is_control_function(SUPLA_CHANNELFNC_BINARY_SENSOR));
}

TEST_F(MqttInactiveControlTest, lightReturnsWithIdenticalDiscovery) {
  const auto initial = channelDiscovery();
  const std::string topic = "homeassistant/light/inactive-review/17/config";
  ASSERT_EQ(initial.count(topic), 1U);
  ASSERT_FALSE(initial.at(topic).empty());
  for (int cycle = 0; cycle < 2; ++cycle) {
    provider.offline = SUPLA_CHANNEL_OFFLINE_FLAG_ONLINE_BUT_NOT_AVAILABLE;
    provider.set_data_row(&row);
    const auto inactive = channelDiscovery();
    ASSERT_EQ(inactive.count(topic), 1U);
    EXPECT_TRUE(inactive.at(topic).empty());
    provider.offline = SUPLA_CHANNEL_OFFLINE_FLAG_ONLINE;
    provider.set_data_row(&row);
    EXPECT_EQ(channelDiscovery(), initial);
  }
}

TEST_F(MqttInactiveControlTest, topicEnumerationSurvivesInactiveChannel) {
  provider.offline = SUPLA_CHANNEL_OFFLINE_FLAG_ONLINE_BUT_NOT_AVAILABLE;
  char *topic = nullptr;
  ASSERT_TRUE(provider.discovery("light", false, &topic, nullptr, nullptr));
  EXPECT_EQ(std::string(topic),
            "homeassistant/light/inactive-review/17/config");
  free(topic);
}

}  // namespace testing
