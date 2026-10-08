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

#include "CommonChannelPropertiesTest.h"

#include <string>
#include <vector>

#include "doubles/device/CommonChannelPropertiesMock.h"
#include "jsonconfig/channel/action_trigger_config.h"
#include "jsonconfig/channel/container_config.h"
#include "jsonconfig/channel/hvac_config.h"
#include "jsonconfig/channel/power_switch_config.h"
#include "jsonconfig/channel/valve_config.h"

namespace testing {

using std::string;
using std::vector;

namespace {

supla_json_config *create_action_trigger_config(void) {
  supla_json_config *config = new supla_json_config();
  config->set_properties(
      "{\"actionTriggerCapabilities\":[\"HOLD\"]}");
  config->set_user_config(
      "{\"actions\":{\"HOLD\":{}},"
      "\"temporaryUnlockDurationSec\":123,"
      "\"temporaryUnlockSensorEdge\":2,"
      "\"temporaryUnlockSensorChannelNo\":7}");
  return config;
}

}  // namespace

TEST_F(CommonChannelPropertiesTest, actionTriggerConfigForProtocol28) {
  CommonChannelPropertiesMock mock;
  EXPECT_CALL(mock, get_func)
      .WillRepeatedly(Return(SUPLA_CHANNELFNC_ACTIONTRIGGER));
  EXPECT_CALL(mock, get_type)
      .WillRepeatedly(Return(SUPLA_CHANNELTYPE_ACTIONTRIGGER));
  EXPECT_CALL(mock, get_flags)
      .WillRepeatedly(Return(
          SUPLA_CHANNEL_FLAG_BUTTON_TEMPORARY_UNLOCK_SUPPORTED));
  EXPECT_CALL(mock, get_protocol_version).WillOnce(Return(28));
  EXPECT_CALL(mock, get_json_config)
      .WillOnce(Invoke(create_action_trigger_config));

  char raw[SUPLA_CHANNEL_CONFIG_MAXSIZE] = {};
  unsigned _supla_int16_t size = 0;
  mock.get_config(raw, &size, SUPLA_CONFIG_TYPE_DEFAULT, 0, false);

  EXPECT_EQ(size, sizeof(unsigned _supla_int_t));
  TChannelConfig_ActionTrigger *config =
      (TChannelConfig_ActionTrigger *)raw;
  EXPECT_EQ(config->ActiveActions, SUPLA_ACTION_CAP_HOLD);
  EXPECT_EQ(config->TemporaryUnlockDurationSec, 0U);
}

TEST_F(CommonChannelPropertiesTest, actionTriggerConfigForProtocol29) {
  CommonChannelPropertiesMock mock;
  EXPECT_CALL(mock, get_func)
      .WillRepeatedly(Return(SUPLA_CHANNELFNC_ACTIONTRIGGER));
  EXPECT_CALL(mock, get_type)
      .WillRepeatedly(Return(SUPLA_CHANNELTYPE_ACTIONTRIGGER));
  EXPECT_CALL(mock, get_flags)
      .WillRepeatedly(Return(
          SUPLA_CHANNEL_FLAG_BUTTON_TEMPORARY_UNLOCK_SUPPORTED));
  EXPECT_CALL(mock, get_protocol_version).WillOnce(Return(29));
  EXPECT_CALL(mock, get_json_config)
      .WillOnce(Invoke(create_action_trigger_config));

  char raw[SUPLA_CHANNEL_CONFIG_MAXSIZE] = {};
  unsigned _supla_int16_t size = 0;
  mock.get_config(raw, &size, SUPLA_CONFIG_TYPE_DEFAULT, 0, false);

  EXPECT_EQ(size, sizeof(TChannelConfig_ActionTrigger));
  TChannelConfig_ActionTrigger *config =
      (TChannelConfig_ActionTrigger *)raw;
  EXPECT_EQ(config->ActiveActions, SUPLA_ACTION_CAP_HOLD);
  EXPECT_EQ(config->TemporaryUnlockDurationSec, 123U);
  EXPECT_EQ(config->TemporaryUnlockSensorEdge, SUPLA_AT_SENSOR_EDGE_FALLING);
  EXPECT_EQ(config->TemporaryUnlockSensorIsSet, 1);
  EXPECT_EQ(config->TemporaryUnlockSensorChannelNo, 7);
}

TEST_F(CommonChannelPropertiesTest, actionTriggerResolvesSensorChannelId) {
  CommonChannelPropertiesMock mock;
  EXPECT_CALL(mock, get_func)
      .WillRepeatedly(Return(SUPLA_CHANNELFNC_ACTIONTRIGGER));
  EXPECT_CALL(mock, get_type)
      .WillRepeatedly(Return(SUPLA_CHANNELTYPE_ACTIONTRIGGER));
  EXPECT_CALL(mock, get_flags)
      .WillRepeatedly(Return(
          SUPLA_CHANNEL_FLAG_BUTTON_TEMPORARY_UNLOCK_SUPPORTED));
  EXPECT_CALL(mock, get_protocol_version).WillOnce(Return(29));
  EXPECT_CALL(mock, get_json_config)
      .WillOnce(Invoke(create_action_trigger_config));
  EXPECT_CALL(mock, get_channel_number).WillRepeatedly(Return(7));
  EXPECT_CALL(mock, get_id).WillRepeatedly(Return(9876));

  char raw[SUPLA_CHANNEL_CONFIG_MAXSIZE] = {};
  unsigned _supla_int16_t size = 0;
  mock.get_config(raw, &size, SUPLA_CONFIG_TYPE_DEFAULT, 0, true);

  TChannelConfig_ActionTrigger *config =
      (TChannelConfig_ActionTrigger *)raw;
  EXPECT_EQ(config->TemporaryUnlockSensorChannelId, 9876);
}

TEST_F(CommonChannelPropertiesTest, appendRelationList) {
  vector<supla_channel_relation> rel;

  rel.push_back(supla_channel_relation(10, 20, CHANNEL_RELATION_TYPE_METER));

  {
    CommonChannelPropertiesMock mock;
    EXPECT_CALL(mock, get_func)
        .WillRepeatedly(Return(SUPLA_CHANNELFNC_CONTROLLINGTHEGATE));

    EXPECT_CALL(mock, get_id).WillRepeatedly(Return(1));
    EXPECT_CALL(mock, get_param2).WillRepeatedly(Return(2));
    EXPECT_CALL(mock, get_param3).WillRepeatedly(Return(0));

    mock.get_channel_relations(&rel, relation_with_sub_channel);
  }

  ASSERT_EQ(rel.size(), 2);

  EXPECT_EQ(rel.at(0).get_id(), 10);
  EXPECT_EQ(rel.at(0).get_parent_id(), 20);
  EXPECT_EQ(rel.at(0).get_relation_type(), CHANNEL_RELATION_TYPE_METER);

  EXPECT_EQ(rel.at(1).get_id(), 2);
  EXPECT_EQ(rel.at(1).get_parent_id(), 1);
  EXPECT_EQ(rel.at(1).get_relation_type(),
            CHANNEL_RELATION_TYPE_OPENING_SENSOR);
}

TEST_F(CommonChannelPropertiesTest, preventingDuplicateRelations) {
  vector<supla_channel_relation> rel1, rel2;

  {
    CommonChannelPropertiesMock mock;
    EXPECT_CALL(mock, get_func)
        .WillRepeatedly(Return(SUPLA_CHANNELFNC_CONTROLLINGTHEGATE));

    EXPECT_CALL(mock, get_id).WillRepeatedly(Return(1));
    EXPECT_CALL(mock, get_param2).WillRepeatedly(Return(2));
    EXPECT_CALL(mock, get_param3).WillRepeatedly(Return(3));

    mock.get_channel_relations(&rel1, relation_any);
    mock.get_channel_relations(&rel1, relation_any);
  }

  ASSERT_EQ(rel1.size(), 2);

  EXPECT_EQ(rel1.at(0).get_id(), 2);
  EXPECT_EQ(rel1.at(0).get_parent_id(), 1);
  EXPECT_EQ(rel1.at(0).get_relation_type(),
            CHANNEL_RELATION_TYPE_OPENING_SENSOR);

  EXPECT_EQ(rel1.at(1).get_id(), 3);
  EXPECT_EQ(rel1.at(1).get_parent_id(), 1);
  EXPECT_EQ(rel1.at(1).get_relation_type(),
            CHANNEL_RELATION_TYPE_PARTIAL_OPENING_SENSOR);

  {
    CommonChannelPropertiesMock mock;
    EXPECT_CALL(mock, get_func)
        .WillRepeatedly(Return(SUPLA_CHANNELFNC_OPENINGSENSOR_GATE));

    EXPECT_CALL(mock, get_id).WillRepeatedly(Return(2));
    EXPECT_CALL(mock, get_param1).WillRepeatedly(Return(1));
    EXPECT_CALL(mock, get_param2).WillRepeatedly(Return(30));

    mock.get_channel_relations(&rel1, relation_any);
    mock.get_channel_relations(&rel1, relation_any);
    mock.get_channel_relations(&rel2, relation_any);
    mock.get_channel_relations(&rel2, relation_any);
  }

  ASSERT_EQ(rel2.size(), 2);

  EXPECT_EQ(rel2.at(0).get_id(), 2);
  EXPECT_EQ(rel2.at(0).get_parent_id(), 1);
  EXPECT_EQ(rel2.at(0).get_relation_type(),
            CHANNEL_RELATION_TYPE_OPENING_SENSOR);

  EXPECT_EQ(rel2.at(1).get_id(), 2);
  EXPECT_EQ(rel2.at(1).get_parent_id(), 30);
  EXPECT_EQ(rel2.at(1).get_relation_type(),
            CHANNEL_RELATION_TYPE_PARTIAL_OPENING_SENSOR);

  ASSERT_EQ(rel1.size(), 3);

  EXPECT_EQ(rel1.at(0).get_id(), 2);
  EXPECT_EQ(rel1.at(0).get_parent_id(), 1);
  EXPECT_EQ(rel1.at(0).get_relation_type(),
            CHANNEL_RELATION_TYPE_OPENING_SENSOR);

  EXPECT_EQ(rel1.at(1).get_id(), 3);
  EXPECT_EQ(rel1.at(1).get_parent_id(), 1);
  EXPECT_EQ(rel1.at(1).get_relation_type(),
            CHANNEL_RELATION_TYPE_PARTIAL_OPENING_SENSOR);

  EXPECT_EQ(rel1.at(2).get_id(), 2);
  EXPECT_EQ(rel1.at(2).get_parent_id(), 30);
  EXPECT_EQ(rel1.at(2).get_relation_type(),
            CHANNEL_RELATION_TYPE_PARTIAL_OPENING_SENSOR);
}

TEST_F(CommonChannelPropertiesTest,
       protocolVersionDependedRelationWithSubchannel_MasterThermostat) {
  vector<int> functions = {SUPLA_CHANNELFNC_HVAC_THERMOSTAT,
                           SUPLA_CHANNELFNC_HVAC_THERMOSTAT_HEAT_COOL,
                           SUPLA_CHANNELFNC_HVAC_THERMOSTAT_DIFFERENTIAL,
                           SUPLA_CHANNELFNC_HVAC_DOMESTIC_HOT_WATER};

  for (auto it = functions.cbegin(); it != functions.cend(); ++it) {
    for (auto rit = functions.cbegin(); rit != functions.cend(); ++rit) {
      CommonChannelPropertiesMock related_props_mock;

      EXPECT_CALL(related_props_mock, get_id).WillRepeatedly(Return(5001));
      EXPECT_CALL(related_props_mock, get_device_id).WillRepeatedly(Return(5));
      EXPECT_CALL(related_props_mock, get_func).WillRepeatedly(Return(*it));
      EXPECT_CALL(related_props_mock, get_channel_number)
          .WillRepeatedly(Return(10));
      CommonChannelPropertiesMock mock;
      unsigned char version = 23;

      EXPECT_CALL(mock, get_func).WillRepeatedly(Return(*rit));
      EXPECT_CALL(mock, get_protocol_version).WillRepeatedly([&version]() {
        version++;
        return version;
      });

      EXPECT_CALL(mock, get_device_id).WillRepeatedly(Return(5));
      EXPECT_CALL(mock, get_id).WillRepeatedly(Return(5000));

      EXPECT_CALL(related_props_mock, get_json_config).WillRepeatedly([&]() {
        hvac_config *config = new hvac_config();
        TChannelConfig_HVAC hvac = {};
        hvac.MasterThermostatChannelId = 5000;
        config->set_config(&hvac);
        return config;
      });

      EXPECT_CALL(mock, for_each)
          .WillRepeatedly(
              [&](bool any_device,
                  std::function<void(supla_abstract_common_channel_properties *,
                                     bool *)>
                      on_channel_properties) {
                bool will_continue = true;
                on_channel_properties(&related_props_mock, &will_continue);
                EXPECT_FALSE(any_device);
              });

      vector<supla_channel_relation> rel1, rel2;
      mock.get_channel_relations(&rel1, relation_with_sub_channel);
      mock.get_channel_relations(&rel2, relation_with_sub_channel);

      EXPECT_EQ(rel1.size(), 0);

      ASSERT_EQ(rel2.size(), 1);
      EXPECT_EQ(rel2.at(0).get_id(), 5001);
      EXPECT_EQ(rel2.at(0).get_parent_id(), 5000);
      EXPECT_EQ(rel2.at(0).get_relation_type(),
                CHANNEL_RELATION_TYPE_MASTER_THERMOSTAT);
    }
  }
}

TEST_F(CommonChannelPropertiesTest,
       protocolVersionDependedRelationWithParentChannel_MasterThermostat) {
  vector<int> functions = {SUPLA_CHANNELFNC_HVAC_THERMOSTAT,
                           SUPLA_CHANNELFNC_HVAC_THERMOSTAT_HEAT_COOL,
                           SUPLA_CHANNELFNC_HVAC_THERMOSTAT_DIFFERENTIAL,
                           SUPLA_CHANNELFNC_HVAC_DOMESTIC_HOT_WATER};

  for (auto it = functions.cbegin(); it != functions.cend(); ++it) {
    for (auto rit = functions.cbegin(); rit != functions.cend(); ++rit) {
      CommonChannelPropertiesMock related_props_mock;

      EXPECT_CALL(related_props_mock, get_id).WillRepeatedly(Return(5000));
      EXPECT_CALL(related_props_mock, get_device_id).WillRepeatedly(Return(5));
      EXPECT_CALL(related_props_mock, get_channel_number)
          .WillRepeatedly(Return(10));
      EXPECT_CALL(related_props_mock, get_func).WillRepeatedly(Return(*it));

      CommonChannelPropertiesMock mock;
      unsigned char version = 23;

      EXPECT_CALL(mock, get_func).WillRepeatedly(Return(*rit));
      EXPECT_CALL(mock, get_channel_number).WillRepeatedly(Return(5));
      EXPECT_CALL(mock, get_protocol_version).WillRepeatedly([&version]() {
        version++;
        return version;
      });

      EXPECT_CALL(mock, get_json_config).WillRepeatedly([&]() {
        hvac_config *config = new hvac_config();
        TChannelConfig_HVAC hvac = {};

        hvac.MasterThermostatChannelId = 5000;
        config->set_config(&hvac);
        return config;
      });

      EXPECT_CALL(mock, get_device_id).WillRepeatedly(Return(5));
      EXPECT_CALL(mock, get_id).WillRepeatedly(Return(5001));

      EXPECT_CALL(mock, for_each)
          .WillRepeatedly(
              [&](bool any_device,
                  std::function<void(supla_abstract_common_channel_properties *,
                                     bool *)>
                      on_channel_properties) {
                bool will_continue = true;
                on_channel_properties(&related_props_mock, &will_continue);
                EXPECT_FALSE(any_device);
              });

      vector<supla_channel_relation> rel1, rel2;
      mock.get_channel_relations(&rel1, relation_with_parent_channel);
      mock.get_channel_relations(&rel2, relation_with_parent_channel);

      EXPECT_EQ(rel1.size(), 0);

      ASSERT_EQ(rel2.size(), 1);
      EXPECT_EQ(rel2.at(0).get_id(), 5001);
      EXPECT_EQ(rel2.at(0).get_parent_id(), 5000);
      EXPECT_EQ(rel2.at(0).get_relation_type(),
                CHANNEL_RELATION_TYPE_MASTER_THERMOSTAT);
    }
  }
}

TEST_F(CommonChannelPropertiesTest,
       protocolVersionDependedRelationWithSubchannel_HeatOrColdSource) {
  vector<int> functions = {SUPLA_CHANNELFNC_HVAC_THERMOSTAT,
                           SUPLA_CHANNELFNC_HVAC_THERMOSTAT_HEAT_COOL,
                           SUPLA_CHANNELFNC_HVAC_THERMOSTAT_DIFFERENTIAL,
                           SUPLA_CHANNELFNC_HVAC_DOMESTIC_HOT_WATER};

  for (auto it = functions.cbegin(); it != functions.cend(); ++it) {
    CommonChannelPropertiesMock related_props_mock;

    EXPECT_CALL(related_props_mock, get_id).WillRepeatedly(Return(5001));
    EXPECT_CALL(related_props_mock, get_device_id).WillRepeatedly(Return(5));
    EXPECT_CALL(related_props_mock, get_func)
        .WillRepeatedly(Return(SUPLA_CHANNELFNC_HEATORCOLDSOURCESWITCH));

    CommonChannelPropertiesMock mock;
    unsigned char version = 23;

    EXPECT_CALL(mock, get_func).WillRepeatedly(Return(*it));
    EXPECT_CALL(mock, get_protocol_version).WillRepeatedly([&version]() {
      version++;
      return version;
    });
    EXPECT_CALL(mock, get_channel_number).WillRepeatedly(Return(10));
    EXPECT_CALL(mock, get_device_id).WillRepeatedly(Return(5));
    EXPECT_CALL(mock, get_id).WillRepeatedly(Return(5000));

    EXPECT_CALL(mock, get_json_config).WillRepeatedly([]() {
      hvac_config *config = new hvac_config();
      TChannelConfig_HVAC hvac = {};

      hvac.HeatOrColdSourceSwitchChannelId = 5001;
      config->set_config(&hvac);
      return config;
    });

    EXPECT_CALL(mock, for_each)
        .WillRepeatedly(
            [&](bool any_device,
                std::function<void(supla_abstract_common_channel_properties *,
                                   bool *)>
                    on_channel_properties) {
              bool will_continue = true;
              on_channel_properties(&related_props_mock, &will_continue);
              EXPECT_FALSE(any_device);
            });

    vector<supla_channel_relation> rel1, rel2;
    mock.get_channel_relations(&rel1, relation_with_sub_channel);
    mock.get_channel_relations(&rel2, relation_with_sub_channel);

    EXPECT_EQ(rel1.size(), 0);

    ASSERT_EQ(rel2.size(), 1);
    EXPECT_EQ(rel2.at(0).get_id(), 5001);
    EXPECT_EQ(rel2.at(0).get_parent_id(), 5000);
    EXPECT_EQ(rel2.at(0).get_relation_type(),
              CHANNEL_RELATION_TYPE_HEAT_OR_COLD_SOURCE_SWITCH);
  }
}

TEST_F(CommonChannelPropertiesTest,
       protocolVersionDependedRelationWithParentChannel_HeatOrColdSource) {
  vector<int> functions = {SUPLA_CHANNELFNC_HVAC_THERMOSTAT,
                           SUPLA_CHANNELFNC_HVAC_THERMOSTAT_HEAT_COOL,
                           SUPLA_CHANNELFNC_HVAC_THERMOSTAT_DIFFERENTIAL,
                           SUPLA_CHANNELFNC_HVAC_DOMESTIC_HOT_WATER};

  for (auto it = functions.cbegin(); it != functions.cend(); ++it) {
    CommonChannelPropertiesMock related_props_mock;

    EXPECT_CALL(related_props_mock, get_id).WillRepeatedly(Return(5000));
    EXPECT_CALL(related_props_mock, get_device_id).WillRepeatedly(Return(5));
    EXPECT_CALL(related_props_mock, get_channel_number)
        .WillRepeatedly(Return(10));
    EXPECT_CALL(related_props_mock, get_func).WillRepeatedly(Return(*it));

    EXPECT_CALL(related_props_mock, get_json_config).WillRepeatedly([]() {
      hvac_config *config = new hvac_config();
      TChannelConfig_HVAC hvac = {};

      hvac.HeatOrColdSourceSwitchChannelId = 5001;
      config->set_config(&hvac);
      return config;
    });

    CommonChannelPropertiesMock mock;
    unsigned char version = 23;

    EXPECT_CALL(mock, get_func)
        .WillRepeatedly(Return(SUPLA_CHANNELFNC_HEATORCOLDSOURCESWITCH));
    EXPECT_CALL(mock, get_protocol_version).WillRepeatedly([&version]() {
      version++;
      return version;
    });

    EXPECT_CALL(mock, get_device_id).WillRepeatedly(Return(5));
    EXPECT_CALL(mock, get_id).WillRepeatedly(Return(5001));

    EXPECT_CALL(mock, for_each)
        .WillRepeatedly(
            [&](bool any_device,
                std::function<void(supla_abstract_common_channel_properties *,
                                   bool *)>
                    on_channel_properties) {
              bool will_continue = true;
              on_channel_properties(&related_props_mock, &will_continue);
              EXPECT_FALSE(any_device);
            });

    vector<supla_channel_relation> rel1, rel2;
    mock.get_channel_relations(&rel1, relation_with_parent_channel);
    mock.get_channel_relations(&rel2, relation_with_parent_channel);

    EXPECT_EQ(rel1.size(), 0);

    ASSERT_EQ(rel2.size(), 1);
    EXPECT_EQ(rel2.at(0).get_id(), 5001);
    EXPECT_EQ(rel2.at(0).get_parent_id(), 5000);
    EXPECT_EQ(rel2.at(0).get_relation_type(),
              CHANNEL_RELATION_TYPE_HEAT_OR_COLD_SOURCE_SWITCH);
  }
}

TEST_F(CommonChannelPropertiesTest,
       protocolVersionDependedRelationWithSubchannel_PumpSwitch) {
  vector<int> functions = {SUPLA_CHANNELFNC_HVAC_THERMOSTAT,
                           SUPLA_CHANNELFNC_HVAC_THERMOSTAT_HEAT_COOL,
                           SUPLA_CHANNELFNC_HVAC_THERMOSTAT_DIFFERENTIAL,
                           SUPLA_CHANNELFNC_HVAC_DOMESTIC_HOT_WATER};

  for (auto it = functions.cbegin(); it != functions.cend(); ++it) {
    CommonChannelPropertiesMock related_props_mock;

    EXPECT_CALL(related_props_mock, get_id).WillRepeatedly(Return(5001));
    EXPECT_CALL(related_props_mock, get_device_id).WillRepeatedly(Return(5));
    EXPECT_CALL(related_props_mock, get_func)
        .WillRepeatedly(Return(SUPLA_CHANNELFNC_PUMPSWITCH));

    CommonChannelPropertiesMock mock;
    unsigned char version = 23;

    EXPECT_CALL(mock, get_func).WillRepeatedly(Return(*it));
    EXPECT_CALL(mock, get_protocol_version).WillRepeatedly([&version]() {
      version++;
      return version;
    });
    EXPECT_CALL(mock, get_channel_number).WillRepeatedly(Return(10));
    EXPECT_CALL(mock, get_device_id).WillRepeatedly(Return(5));
    EXPECT_CALL(mock, get_id).WillRepeatedly(Return(5000));

    EXPECT_CALL(mock, get_json_config).WillRepeatedly([]() {
      hvac_config *config = new hvac_config();
      TChannelConfig_HVAC hvac = {};

      hvac.PumpSwitchChannelId = 5001;
      config->set_config(&hvac);
      return config;
    });

    EXPECT_CALL(mock, for_each)
        .WillRepeatedly(
            [&](bool any_device,
                std::function<void(supla_abstract_common_channel_properties *,
                                   bool *)>
                    on_channel_properties) {
              bool will_continue = true;
              on_channel_properties(&related_props_mock, &will_continue);
              EXPECT_FALSE(any_device);
            });

    vector<supla_channel_relation> rel1, rel2;
    mock.get_channel_relations(&rel1, relation_with_sub_channel);
    mock.get_channel_relations(&rel2, relation_with_sub_channel);

    EXPECT_EQ(rel1.size(), 0);

    ASSERT_EQ(rel2.size(), 1);
    EXPECT_EQ(rel2.at(0).get_id(), 5001);
    EXPECT_EQ(rel2.at(0).get_parent_id(), 5000);
    EXPECT_EQ(rel2.at(0).get_relation_type(),
              CHANNEL_RELATION_TYPE_PUMP_SWITCH);
  }
}

TEST_F(CommonChannelPropertiesTest,
       protocolVersionDependedRelationWithParentChannel_PumpSwitch) {
  vector<int> functions = {SUPLA_CHANNELFNC_HVAC_THERMOSTAT,
                           SUPLA_CHANNELFNC_HVAC_THERMOSTAT_HEAT_COOL,
                           SUPLA_CHANNELFNC_HVAC_THERMOSTAT_DIFFERENTIAL,
                           SUPLA_CHANNELFNC_HVAC_DOMESTIC_HOT_WATER};

  for (auto it = functions.cbegin(); it != functions.cend(); ++it) {
    CommonChannelPropertiesMock related_props_mock;

    EXPECT_CALL(related_props_mock, get_id).WillRepeatedly(Return(5000));
    EXPECT_CALL(related_props_mock, get_device_id).WillRepeatedly(Return(5));
    EXPECT_CALL(related_props_mock, get_channel_number)
        .WillRepeatedly(Return(10));
    EXPECT_CALL(related_props_mock, get_func).WillRepeatedly(Return(*it));

    EXPECT_CALL(related_props_mock, get_json_config).WillRepeatedly([]() {
      hvac_config *config = new hvac_config();
      TChannelConfig_HVAC hvac = {};

      hvac.PumpSwitchChannelId = 5001;
      config->set_config(&hvac);
      return config;
    });

    CommonChannelPropertiesMock mock;
    unsigned char version = 23;

    EXPECT_CALL(mock, get_func)
        .WillRepeatedly(Return(SUPLA_CHANNELFNC_PUMPSWITCH));
    EXPECT_CALL(mock, get_protocol_version).WillRepeatedly([&version]() {
      version++;
      return version;
    });

    EXPECT_CALL(mock, get_device_id).WillRepeatedly(Return(5));
    EXPECT_CALL(mock, get_id).WillRepeatedly(Return(5001));

    EXPECT_CALL(mock, for_each)
        .WillRepeatedly(
            [&](bool any_device,
                std::function<void(supla_abstract_common_channel_properties *,
                                   bool *)>
                    on_channel_properties) {
              bool will_continue = true;
              on_channel_properties(&related_props_mock, &will_continue);
              EXPECT_FALSE(any_device);
            });

    vector<supla_channel_relation> rel1, rel2;
    mock.get_channel_relations(&rel1, relation_with_parent_channel);
    mock.get_channel_relations(&rel2, relation_with_parent_channel);

    EXPECT_EQ(rel1.size(), 0);

    ASSERT_EQ(rel2.size(), 1);
    EXPECT_EQ(rel2.at(0).get_id(), 5001);
    EXPECT_EQ(rel2.at(0).get_parent_id(), 5000);
    EXPECT_EQ(rel2.at(0).get_relation_type(),
              CHANNEL_RELATION_TYPE_PUMP_SWITCH);
  }
}

TEST_F(CommonChannelPropertiesTest, relationWithSubchannel_OpeningSensor) {
  vector<int> functions = {SUPLA_CHANNELFNC_CONTROLLINGTHEGATEWAYLOCK,
                           SUPLA_CHANNELFNC_CONTROLLINGTHEGATE,
                           SUPLA_CHANNELFNC_CONTROLLINGTHEGARAGEDOOR,
                           SUPLA_CHANNELFNC_CONTROLLINGTHEDOORLOCK,
                           SUPLA_CHANNELFNC_CONTROLLINGTHEROLLERSHUTTER,
                           SUPLA_CHANNELFNC_CONTROLLINGTHEROOFWINDOW};

  for (auto it = functions.cbegin(); it != functions.cend(); ++it) {
    CommonChannelPropertiesMock mock;

    bool shutter = *it == SUPLA_CHANNELFNC_CONTROLLINGTHEROLLERSHUTTER ||
                   *it == SUPLA_CHANNELFNC_CONTROLLINGTHEROOFWINDOW;

    EXPECT_CALL(mock, get_func).WillOnce(Return(*it));

    EXPECT_CALL(mock, get_id).WillRepeatedly(Return(*it + 10));
    EXPECT_CALL(mock, get_param2).WillOnce(Return(*it + 100));

    if (!shutter) {
      EXPECT_CALL(mock, get_param3).WillOnce(Return(*it + 200));
    }

    vector<supla_channel_relation> rel;
    mock.get_channel_relations(&rel, relation_with_sub_channel);

    EXPECT_EQ(rel.size(), shutter ? 1 : 2);

    EXPECT_EQ(rel.at(0).get_id(), *it + 100);
    EXPECT_EQ(rel.at(0).get_parent_id(), *it + 10);
    EXPECT_EQ(rel.at(0).get_relation_type(),
              CHANNEL_RELATION_TYPE_OPENING_SENSOR);

    if (!shutter) {
      EXPECT_EQ(rel.at(1).get_id(), *it + 200);
      EXPECT_EQ(rel.at(1).get_parent_id(), *it + 10);
      EXPECT_EQ(rel.at(1).get_relation_type(),
                CHANNEL_RELATION_TYPE_PARTIAL_OPENING_SENSOR);
    }
  }
}

TEST_F(CommonChannelPropertiesTest, relationWithParentChannel_OpeningSensor) {
  vector<int> functions = {SUPLA_CHANNELFNC_OPENINGSENSOR_GATEWAY,
                           SUPLA_CHANNELFNC_OPENINGSENSOR_GATE,
                           SUPLA_CHANNELFNC_OPENINGSENSOR_GARAGEDOOR,
                           SUPLA_CHANNELFNC_OPENINGSENSOR_DOOR,
                           SUPLA_CHANNELFNC_OPENINGSENSOR_ROLLERSHUTTER,
                           SUPLA_CHANNELFNC_OPENINGSENSOR_ROOFWINDOW};

  for (auto it = functions.cbegin(); it != functions.cend(); ++it) {
    CommonChannelPropertiesMock mock;

    EXPECT_CALL(mock, get_func).WillOnce(Return(*it));

    EXPECT_CALL(mock, get_id).WillRepeatedly(Return(*it + 10));
    EXPECT_CALL(mock, get_param1).WillOnce(Return(*it + 100));
    EXPECT_CALL(mock, get_param2).WillOnce(Return(*it + 200));

    vector<supla_channel_relation> rel;
    mock.get_channel_relations(&rel, relation_with_parent_channel);

    EXPECT_EQ(rel.size(), 2);

    EXPECT_EQ(rel.at(0).get_id(), *it + 10);
    EXPECT_EQ(rel.at(0).get_parent_id(), *it + 100);
    EXPECT_EQ(rel.at(0).get_relation_type(),
              CHANNEL_RELATION_TYPE_OPENING_SENSOR);

    EXPECT_EQ(rel.at(1).get_id(), *it + 10);
    EXPECT_EQ(rel.at(1).get_parent_id(), *it + 200);
    EXPECT_EQ(rel.at(1).get_relation_type(),
              CHANNEL_RELATION_TYPE_PARTIAL_OPENING_SENSOR);
  }
}

TEST_F(CommonChannelPropertiesTest, relationWithSubchannel_Meter) {
  vector<int> functions = {SUPLA_CHANNELFNC_POWERSWITCH,
                           SUPLA_CHANNELFNC_LIGHTSWITCH,
                           SUPLA_CHANNELFNC_STAIRCASETIMER};

  for (auto it = functions.cbegin(); it != functions.cend(); ++it) {
    CommonChannelPropertiesMock mock;

    EXPECT_CALL(mock, get_func).WillOnce(Return(*it));
    EXPECT_CALL(mock, get_id).WillRepeatedly(Return(*it + 10));

    EXPECT_CALL(mock, get_json_config).WillRepeatedly([it]() {
      string json =
          "{\"relatedMeterChannelId\":" + std::to_string(*it + 100) + "}";

      power_switch_config *json_config = new power_switch_config();
      json_config->set_user_config(json.c_str());
      return json_config;
    });

    vector<supla_channel_relation> rel;
    mock.get_channel_relations(&rel, relation_with_sub_channel);

    EXPECT_EQ(rel.size(), 1);

    EXPECT_EQ(rel.at(0).get_id(), *it + 100);
    EXPECT_EQ(rel.at(0).get_parent_id(), *it + 10);
    EXPECT_EQ(rel.at(0).get_relation_type(), CHANNEL_RELATION_TYPE_METER);
  }
}

TEST_F(CommonChannelPropertiesTest, relationWithParentChannel_Meter) {
  vector<int> functions = {
      SUPLA_CHANNELFNC_ELECTRICITY_METER, SUPLA_CHANNELFNC_IC_ELECTRICITY_METER,
      SUPLA_CHANNELFNC_IC_GAS_METER, SUPLA_CHANNELFNC_IC_WATER_METER,
      SUPLA_CHANNELFNC_IC_HEAT_METER};

  for (auto it = functions.cbegin(); it != functions.cend(); ++it) {
    CommonChannelPropertiesMock mock;

    EXPECT_CALL(mock, get_func).WillOnce(Return(*it));
    EXPECT_CALL(mock, get_id).WillRepeatedly(Return(*it + 10));

    EXPECT_CALL(mock, for_each)
        .WillRepeatedly(
            [&](bool any_device,
                std::function<void(supla_abstract_common_channel_properties *,
                                   bool *)>
                    on_channel_properties) {
              bool will_continue = true;
              vector<int> master_functions = {SUPLA_CHANNELFNC_POWERSWITCH,
                                              SUPLA_CHANNELFNC_LIGHTSWITCH,
                                              SUPLA_CHANNELFNC_STAIRCASETIMER};
              for (auto mit = master_functions.cbegin();
                   mit != master_functions.cend(); ++mit) {
                CommonChannelPropertiesMock related_props_mock;

                EXPECT_CALL(related_props_mock, get_json_config)
                    .WillRepeatedly([it]() {
                      string json = "{\"relatedMeterChannelId\":" +
                                    std::to_string(*it + 10) + "}";
                      power_switch_config *json_config =
                          new power_switch_config();
                      json_config->set_user_config(json.c_str());
                      return json_config;
                    });

                EXPECT_CALL(related_props_mock, get_id)
                    .WillRepeatedly(Return(*mit + 100));
                EXPECT_CALL(related_props_mock, get_func)
                    .WillRepeatedly(Return(*mit));

                on_channel_properties(&related_props_mock, &will_continue);
              }

              EXPECT_TRUE(any_device);
            });

    vector<supla_channel_relation> rel;
    mock.get_channel_relations(&rel, relation_with_parent_channel);

    ASSERT_EQ(rel.size(), 3);

    EXPECT_EQ(rel.at(0).get_id(), *it + 10);
    EXPECT_EQ(rel.at(0).get_parent_id(), SUPLA_CHANNELFNC_POWERSWITCH + 100);
    EXPECT_EQ(rel.at(0).get_relation_type(), CHANNEL_RELATION_TYPE_METER);

    EXPECT_EQ(rel.at(1).get_id(), *it + 10);
    EXPECT_EQ(rel.at(1).get_parent_id(), SUPLA_CHANNELFNC_LIGHTSWITCH + 100);
    EXPECT_EQ(rel.at(1).get_relation_type(), CHANNEL_RELATION_TYPE_METER);

    EXPECT_EQ(rel.at(2).get_id(), *it + 10);
    EXPECT_EQ(rel.at(2).get_parent_id(), SUPLA_CHANNELFNC_STAIRCASETIMER + 100);
    EXPECT_EQ(rel.at(2).get_relation_type(), CHANNEL_RELATION_TYPE_METER);
  }
}

TEST_F(CommonChannelPropertiesTest, relationWithSubchannel_MainThermometer) {
  vector<int> functions = {SUPLA_CHANNELFNC_HVAC_THERMOSTAT,
                           SUPLA_CHANNELFNC_HVAC_THERMOSTAT_HEAT_COOL,
                           SUPLA_CHANNELFNC_HVAC_THERMOSTAT_DIFFERENTIAL,
                           SUPLA_CHANNELFNC_HVAC_DOMESTIC_HOT_WATER};

  vector<int> thermometer_functions = {SUPLA_CHANNELFNC_THERMOMETER,
                                       SUPLA_CHANNELFNC_HUMIDITYANDTEMPERATURE};

  for (auto it = functions.cbegin(); it != functions.cend(); ++it) {
    for (auto tit = thermometer_functions.cbegin();
         tit != thermometer_functions.cend(); ++tit) {
      CommonChannelPropertiesMock mock;

      EXPECT_CALL(mock, get_channel_number).WillRepeatedly(Return(10));
      EXPECT_CALL(mock, get_id()).WillRepeatedly(Return(*it + 100));
      EXPECT_CALL(mock, get_func()).WillRepeatedly(Return(*it));

      EXPECT_CALL(mock, get_json_config).WillRepeatedly([&]() {
        hvac_config *config = new hvac_config();
        TChannelConfig_HVAC hvac = {};
        hvac.MainThermometerChannelId = *tit + 50;
        config->set_config(&hvac);
        return config;
      });

      EXPECT_CALL(mock, for_each)
          .WillRepeatedly(
              [&](bool any_device,
                  std::function<void(supla_abstract_common_channel_properties *,
                                     bool *)>
                      on_channel_properties) {
                bool will_continue = true;

                CommonChannelPropertiesMock related_props_mock;
                EXPECT_CALL(related_props_mock, get_channel_number)
                    .WillRepeatedly(Return(5));
                EXPECT_CALL(related_props_mock, get_func)
                    .WillRepeatedly(Return(*tit));
                EXPECT_CALL(related_props_mock, get_id())
                    .WillRepeatedly(Return(*tit + 50));

                on_channel_properties(&related_props_mock, &will_continue);

                EXPECT_FALSE(any_device);
              });

      vector<supla_channel_relation> rel;
      mock.get_channel_relations(&rel, relation_with_sub_channel);

      ASSERT_EQ(rel.size(), 1);

      EXPECT_EQ(rel.at(0).get_id(), *tit + 50);
      EXPECT_EQ(rel.at(0).get_parent_id(), *it + 100);
      EXPECT_EQ(rel.at(0).get_relation_type(),
                CHANNEL_RELATION_TYPE_MAIN_TERMOMETER);
    }
  }
}

TEST_F(CommonChannelPropertiesTest, relationWithParentChannel_MainThermometer) {
  vector<int> functions = {SUPLA_CHANNELFNC_HVAC_THERMOSTAT,
                           SUPLA_CHANNELFNC_HVAC_THERMOSTAT_HEAT_COOL,
                           SUPLA_CHANNELFNC_HVAC_THERMOSTAT_DIFFERENTIAL,
                           SUPLA_CHANNELFNC_HVAC_DOMESTIC_HOT_WATER};

  vector<int> thermometer_functions = {SUPLA_CHANNELFNC_THERMOMETER,
                                       SUPLA_CHANNELFNC_HUMIDITYANDTEMPERATURE};

  for (auto tit = thermometer_functions.cbegin();
       tit != thermometer_functions.cend(); ++tit) {
    CommonChannelPropertiesMock mock;
    EXPECT_CALL(mock, get_func()).WillRepeatedly(Return(*tit));
    EXPECT_CALL(mock, get_channel_number).WillRepeatedly(Return(5));

    EXPECT_CALL(mock, get_id()).WillRepeatedly(Return(*tit + 50));

    for (auto it = functions.cbegin(); it != functions.cend(); ++it) {
      EXPECT_CALL(mock, for_each)
          .WillRepeatedly(
              [&](bool any_device,
                  std::function<void(supla_abstract_common_channel_properties *,
                                     bool *)>
                      on_channel_properties) {
                bool will_continue = true;

                CommonChannelPropertiesMock related_props_mock;

                EXPECT_CALL(related_props_mock, get_id())
                    .WillRepeatedly(Return(*it + 100));

                EXPECT_CALL(related_props_mock, get_func)
                    .WillRepeatedly(Return(*it));

                EXPECT_CALL(related_props_mock, get_json_config)
                    .WillRepeatedly([&]() {
                      hvac_config *config = new hvac_config();
                      TChannelConfig_HVAC hvac = {};
                      hvac.MainThermometerChannelId = *tit + 50;
                      config->set_config(&hvac);
                      return config;
                    });

                on_channel_properties(&related_props_mock, &will_continue);

                EXPECT_FALSE(any_device);
              });

      vector<supla_channel_relation> rel;
      mock.get_channel_relations(&rel, relation_with_parent_channel);

      ASSERT_EQ(rel.size(), 1);

      EXPECT_EQ(rel.at(0).get_id(), *tit + 50);
      EXPECT_EQ(rel.at(0).get_parent_id(), *it + 100);
      EXPECT_EQ(rel.at(0).get_relation_type(),
                CHANNEL_RELATION_TYPE_MAIN_TERMOMETER);
    }
  }
}

TEST_F(CommonChannelPropertiesTest, relationWithSubchannel_AuxThermometer) {
  vector<int> functions = {SUPLA_CHANNELFNC_HVAC_THERMOSTAT,
                           SUPLA_CHANNELFNC_HVAC_THERMOSTAT_HEAT_COOL,
                           SUPLA_CHANNELFNC_HVAC_THERMOSTAT_DIFFERENTIAL,
                           SUPLA_CHANNELFNC_HVAC_DOMESTIC_HOT_WATER};

  vector<int> thermometer_functions = {SUPLA_CHANNELFNC_THERMOMETER,
                                       SUPLA_CHANNELFNC_HUMIDITYANDTEMPERATURE};

  for (char a = 0; a < 4; a++) {
    for (auto it = functions.cbegin(); it != functions.cend(); ++it) {
      for (auto tit = thermometer_functions.cbegin();
           tit != thermometer_functions.cend(); ++tit) {
        CommonChannelPropertiesMock mock;

        EXPECT_CALL(mock, get_channel_number).WillRepeatedly(Return(10));
        EXPECT_CALL(mock, get_id()).WillRepeatedly(Return(*it + 100));
        EXPECT_CALL(mock, get_func()).WillRepeatedly(Return(*it));

        EXPECT_CALL(mock, get_json_config).WillRepeatedly([&]() {
          hvac_config *config = new hvac_config();
          TChannelConfig_HVAC hvac = {};
          hvac.AuxThermometerChannelId = *tit + 50;
          hvac.AuxThermometerType = SUPLA_HVAC_AUX_THERMOMETER_TYPE_FLOOR + a;
          config->set_config(&hvac);
          return config;
        });

        EXPECT_CALL(mock, for_each)
            .WillRepeatedly(
                [&](bool any_device,
                    std::function<void(
                        supla_abstract_common_channel_properties *, bool *)>
                        on_channel_properties) {
                  bool will_continue = true;

                  CommonChannelPropertiesMock related_props_mock;
                  EXPECT_CALL(related_props_mock, get_channel_number)
                      .WillRepeatedly(Return(5));
                  EXPECT_CALL(related_props_mock, get_func)
                      .WillRepeatedly(Return(*tit));
                  EXPECT_CALL(related_props_mock, get_id())
                      .WillRepeatedly(Return(*tit + 50));

                  on_channel_properties(&related_props_mock, &will_continue);

                  EXPECT_FALSE(any_device);
                });

        vector<supla_channel_relation> rel;
        mock.get_channel_relations(&rel, relation_with_sub_channel);

        ASSERT_EQ(rel.size(), 1);

        EXPECT_EQ(rel.at(0).get_id(), *tit + 50);
        EXPECT_EQ(rel.at(0).get_parent_id(), *it + 100);
        EXPECT_EQ(rel.at(0).get_relation_type(),
                  CHANNEL_RELATION_TYPE_AUX_THERMOMETER_FLOOR + a);
      }
    }
  }
}

TEST_F(CommonChannelPropertiesTest, relationWithParentChannel_AuxThermometer) {
  vector<int> functions = {SUPLA_CHANNELFNC_HVAC_THERMOSTAT,
                           SUPLA_CHANNELFNC_HVAC_THERMOSTAT_HEAT_COOL,
                           SUPLA_CHANNELFNC_HVAC_THERMOSTAT_DIFFERENTIAL,
                           SUPLA_CHANNELFNC_HVAC_DOMESTIC_HOT_WATER};

  vector<int> thermometer_functions = {SUPLA_CHANNELFNC_THERMOMETER,
                                       SUPLA_CHANNELFNC_HUMIDITYANDTEMPERATURE};

  for (char a = 0; a < 4; a++) {
    for (auto tit = thermometer_functions.cbegin();
         tit != thermometer_functions.cend(); ++tit) {
      CommonChannelPropertiesMock mock;
      EXPECT_CALL(mock, get_func()).WillRepeatedly(Return(*tit));
      EXPECT_CALL(mock, get_channel_number).WillRepeatedly(Return(5));

      EXPECT_CALL(mock, get_id()).WillRepeatedly(Return(*tit + 50));

      for (auto it = functions.cbegin(); it != functions.cend(); ++it) {
        EXPECT_CALL(mock, for_each)
            .WillRepeatedly(
                [&](bool any_device,
                    std::function<void(
                        supla_abstract_common_channel_properties *, bool *)>
                        on_channel_properties) {
                  bool will_continue = true;

                  CommonChannelPropertiesMock related_props_mock;

                  EXPECT_CALL(related_props_mock, get_id())
                      .WillRepeatedly(Return(*it + 100));

                  EXPECT_CALL(related_props_mock, get_func)
                      .WillRepeatedly(Return(*it));

                  EXPECT_CALL(related_props_mock, get_json_config)
                      .WillRepeatedly([&]() {
                        hvac_config *config = new hvac_config();
                        TChannelConfig_HVAC hvac = {};
                        hvac.AuxThermometerChannelId = *tit + 50;
                        hvac.AuxThermometerType =
                            SUPLA_HVAC_AUX_THERMOMETER_TYPE_FLOOR + a;
                        config->set_config(&hvac);
                        return config;
                      });

                  on_channel_properties(&related_props_mock, &will_continue);

                  EXPECT_FALSE(any_device);
                });

        vector<supla_channel_relation> rel;
        mock.get_channel_relations(&rel, relation_with_parent_channel);

        ASSERT_EQ(rel.size(), 1);

        EXPECT_EQ(rel.at(0).get_id(), *tit + 50);
        EXPECT_EQ(rel.at(0).get_parent_id(), *it + 100);
        EXPECT_EQ(rel.at(0).get_relation_type(),
                  CHANNEL_RELATION_TYPE_AUX_THERMOMETER_FLOOR + a);
      }
    }
  }
}

TEST_F(CommonChannelPropertiesTest, relationWithSubchannel_BinarySensor) {
  vector<int> functions = {SUPLA_CHANNELFNC_HVAC_THERMOSTAT,
                           SUPLA_CHANNELFNC_HVAC_THERMOSTAT_HEAT_COOL,
                           SUPLA_CHANNELFNC_HVAC_THERMOSTAT_DIFFERENTIAL,
                           SUPLA_CHANNELFNC_HVAC_DOMESTIC_HOT_WATER};

  for (auto it = functions.cbegin(); it != functions.cend(); ++it) {
    CommonChannelPropertiesMock mock;

    EXPECT_CALL(mock, get_channel_number).WillRepeatedly(Return(10));
    EXPECT_CALL(mock, get_id()).WillRepeatedly(Return(*it + 100));
    EXPECT_CALL(mock, get_func()).WillRepeatedly(Return(*it));

    EXPECT_CALL(mock, get_json_config).WillRepeatedly([]() {
      hvac_config *config = new hvac_config();
      TChannelConfig_HVAC hvac = {};
      hvac.BinarySensorChannelId = 50;
      config->set_config(&hvac);
      return config;
    });

    EXPECT_CALL(mock, for_each)
        .WillRepeatedly(
            [&](bool any_device,
                std::function<void(supla_abstract_common_channel_properties *,
                                   bool *)>
                    on_channel_properties) {
              bool will_continue = true;

              CommonChannelPropertiesMock related_props_mock;
              EXPECT_CALL(related_props_mock, get_channel_number)
                  .WillRepeatedly(Return(5));
              EXPECT_CALL(related_props_mock, get_type)
                  .WillRepeatedly(Return(SUPLA_CHANNELTYPE_BINARYSENSOR));
              EXPECT_CALL(related_props_mock, get_id())
                  .WillRepeatedly(Return(50));

              on_channel_properties(&related_props_mock, &will_continue);

              EXPECT_FALSE(any_device);
            });

    vector<supla_channel_relation> rel;
    mock.get_channel_relations(&rel, relation_with_sub_channel);

    ASSERT_EQ(rel.size(), 1);

    EXPECT_EQ(rel.at(0).get_id(), 50);
    EXPECT_EQ(rel.at(0).get_parent_id(), *it + 100);
    EXPECT_EQ(rel.at(0).get_relation_type(), CHANNEL_RELATION_TYPE_DEFAULT);
  }
}

TEST_F(CommonChannelPropertiesTest, relationWithParentChannel_BinarySensor) {
  vector<int> functions = {SUPLA_CHANNELFNC_HVAC_THERMOSTAT,
                           SUPLA_CHANNELFNC_HVAC_THERMOSTAT_HEAT_COOL,
                           SUPLA_CHANNELFNC_HVAC_THERMOSTAT_DIFFERENTIAL,
                           SUPLA_CHANNELFNC_HVAC_DOMESTIC_HOT_WATER};

  for (auto it = functions.cbegin(); it != functions.cend(); ++it) {
    CommonChannelPropertiesMock mock;
    EXPECT_CALL(mock, get_type())
        .WillRepeatedly(Return(SUPLA_CHANNELTYPE_BINARYSENSOR));
    EXPECT_CALL(mock, get_channel_number).WillRepeatedly(Return(5));

    EXPECT_CALL(mock, get_id()).WillRepeatedly(Return(50));

    EXPECT_CALL(mock, for_each)
        .WillRepeatedly([&](bool any_device,
                            std::function<void(
                                supla_abstract_common_channel_properties *,
                                bool *)>
                                on_channel_properties) {
          bool will_continue = true;

          CommonChannelPropertiesMock related_props_mock;

          EXPECT_CALL(related_props_mock, get_id())
              .WillRepeatedly(Return(*it + 100));

          EXPECT_CALL(related_props_mock, get_func).WillRepeatedly(Return(*it));

          EXPECT_CALL(related_props_mock, get_json_config).WillRepeatedly([]() {
            hvac_config *config = new hvac_config();
            TChannelConfig_HVAC hvac = {};
            hvac.BinarySensorChannelId = 50;
            config->set_config(&hvac);
            return config;
          });

          on_channel_properties(&related_props_mock, &will_continue);

          EXPECT_FALSE(any_device);
        });

    vector<supla_channel_relation> rel;
    mock.get_channel_relations(&rel, relation_with_parent_channel);

    ASSERT_EQ(rel.size(), 1);

    EXPECT_EQ(rel.at(0).get_id(), 50);
    EXPECT_EQ(rel.at(0).get_parent_id(), *it + 100);
    EXPECT_EQ(rel.at(0).get_relation_type(), CHANNEL_RELATION_TYPE_DEFAULT);
  }
}

template <typename config_classT, typename raw_config_T>
void CommonChannelPropertiesTest::relationWithSubchannel_Sensor(
    int parnet_channel_func, int parnet_channel_type,
    int related_channel_func) {
  for (char x = 0; x < 2; x++) {
    CommonChannelPropertiesMock mock;

    EXPECT_CALL(mock, get_protocol_version).WillRepeatedly(Return(26 + x));

    EXPECT_CALL(mock, get_channel_number).WillRepeatedly(Return(10));
    EXPECT_CALL(mock, get_id()).WillRepeatedly(Return(1000));

    if (parnet_channel_func) {
      EXPECT_CALL(mock, get_func()).WillRepeatedly(Return(parnet_channel_func));
    }

    if (parnet_channel_type) {
      EXPECT_CALL(mock, get_type()).WillRepeatedly(Return(parnet_channel_type));
    }

    EXPECT_CALL(mock, get_json_config).WillRepeatedly([]() {
      config_classT *config = new config_classT();
      raw_config_T raw_cfg = {};
      raw_cfg.SensorInfo[1].IsSet = 1;
      raw_cfg.SensorInfo[1].ChannelNo = 5;
      raw_cfg.SensorInfo[5].IsSet = 1;
      raw_cfg.SensorInfo[5].ChannelNo = 15;
      config->set_config(&raw_cfg);
      return config;
    });

    EXPECT_CALL(mock, for_each)
        .WillRepeatedly(
            [&](bool any_device,
                std::function<void(supla_abstract_common_channel_properties *,
                                   bool *)>
                    on_channel_properties) {
              bool will_continue = true;

              char channel_number = 0;

              while (will_continue && channel_number < 100) {
                CommonChannelPropertiesMock related_props_mock;
                EXPECT_CALL(related_props_mock, get_channel_number)
                    .WillRepeatedly(Return(channel_number));
                EXPECT_CALL(related_props_mock, get_func)
                    .WillRepeatedly(Return(related_channel_func));
                EXPECT_CALL(related_props_mock, get_id())
                    .WillRepeatedly(Return(50 + channel_number));

                on_channel_properties(&related_props_mock, &will_continue);
                channel_number++;
              }

              EXPECT_FALSE(any_device);
            });

    vector<supla_channel_relation> rel;
    mock.get_channel_relations(&rel, relation_with_sub_channel);

    if (x == 0) {
      ASSERT_EQ(rel.size(), 0);
    } else {
      ASSERT_EQ(rel.size(), 2);

      EXPECT_EQ(rel.at(0).get_id(), 55);
      EXPECT_EQ(rel.at(0).get_parent_id(), 1000);
      EXPECT_EQ(rel.at(0).get_relation_type(), CHANNEL_RELATION_TYPE_DEFAULT);

      EXPECT_EQ(rel.at(1).get_id(), 65);
      EXPECT_EQ(rel.at(1).get_parent_id(), 1000);
      EXPECT_EQ(rel.at(1).get_relation_type(), CHANNEL_RELATION_TYPE_DEFAULT);
    }
  }
}

TEST_F(CommonChannelPropertiesTest, relationWithSubchannel_Sensor) {
  relationWithSubchannel_Sensor<valve_config, TChannelConfig_Valve>(
      SUPLA_CHANNELFNC_VALVE_OPENCLOSE, 0, SUPLA_CHANNELFNC_FLOOD_SENSOR);

  relationWithSubchannel_Sensor<container_config, TChannelConfig_Container>(
      0, SUPLA_CHANNELTYPE_CONTAINER, SUPLA_CHANNELFNC_CONTAINER_LEVEL_SENSOR);
}

template <typename config_classT, typename raw_config_T>
void CommonChannelPropertiesTest::relationWithParentChannel_Sensor(
    int parnet_channel_func, int parnet_channel_type,
    int related_channel_func) {
  for (char x = 1; x < 2; x++) {
    CommonChannelPropertiesMock mock;

    EXPECT_CALL(mock, get_protocol_version).WillRepeatedly(Return(26 + x));

    EXPECT_CALL(mock, get_func()).WillRepeatedly(Return(related_channel_func));
    EXPECT_CALL(mock, get_channel_number).WillRepeatedly(Return(15));

    EXPECT_CALL(mock, get_id()).WillRepeatedly(Return(65));

    EXPECT_CALL(mock, for_each)
        .WillRepeatedly(
            [&](bool any_device,
                std::function<void(supla_abstract_common_channel_properties *,
                                   bool *)>
                    on_channel_properties) {
              bool will_continue = true;

              CommonChannelPropertiesMock related_props_mock;

              EXPECT_CALL(related_props_mock, get_id())
                  .WillRepeatedly(Return(1000));

              if (parnet_channel_func) {
                EXPECT_CALL(related_props_mock, get_func)
                    .WillRepeatedly(Return(parnet_channel_func));
              }

              if (parnet_channel_type) {
                EXPECT_CALL(related_props_mock, get_type)
                    .WillRepeatedly(Return(parnet_channel_type));
              }

              EXPECT_CALL(related_props_mock, get_json_config)
                  .WillRepeatedly([]() {
                    config_classT *config = new config_classT();
                    raw_config_T raw_cfg = {};
                    raw_cfg.SensorInfo[5].IsSet = 1;
                    raw_cfg.SensorInfo[5].ChannelNo = 15;
                    config->set_config(&raw_cfg);
                    return config;
                  });

              on_channel_properties(&related_props_mock, &will_continue);

              EXPECT_FALSE(any_device);
            });

    vector<supla_channel_relation> rel;
    mock.get_channel_relations(&rel, relation_with_parent_channel);

    ASSERT_EQ(rel.size(), x);

    if (x == 1) {
      EXPECT_EQ(rel.at(0).get_id(), 65);
      EXPECT_EQ(rel.at(0).get_parent_id(), 1000);
      EXPECT_EQ(rel.at(0).get_relation_type(), CHANNEL_RELATION_TYPE_DEFAULT);
    }
  }
}

TEST_F(CommonChannelPropertiesTest, relationWithParentChannel_Sensor) {
  relationWithParentChannel_Sensor<valve_config, TChannelConfig_Valve>(
      SUPLA_CHANNELFNC_VALVE_OPENCLOSE, 0, SUPLA_CHANNELFNC_FLOOD_SENSOR);

  relationWithParentChannel_Sensor<container_config, TChannelConfig_Container>(
      0, SUPLA_CHANNELTYPE_CONTAINER, SUPLA_CHANNELFNC_CONTAINER_LEVEL_SENSOR);
}

} /* namespace testing */

namespace testing {
namespace {
class ReferenceEncodingProperties : public CommonChannelPropertiesMock {
 public:
  using supla_abstract_common_channel_properties::get_config;
};
}  // namespace
TEST_F(CommonChannelPropertiesTest, explicitAllSixRecipientEncoding) {
  ReferenceEncodingProperties destination;
  ON_CALL(destination, get_type).WillByDefault(Return(SUPLA_CHANNELTYPE_HVAC));
  ON_CALL(destination, get_id).WillByDefault(Return(5000));
  ON_CALL(destination, get_device_id).WillByDefault(Return(50));
  ON_CALL(destination, get_channel_number).WillByDefault(Return(9));
  ON_CALL(destination, get_json_config).WillByDefault([] {
    auto config = new hvac_config();
    TChannelConfig_HVAC wire = {};
    wire.MainThermometerChannelId = 70000;
    wire.AuxThermometerChannelId = 70001;
    wire.BinarySensorChannelId = 70002;
    wire.MasterThermostatChannelId = 70003;

    wire.PumpSwitchChannelId = 70004;

    wire.HeatOrColdSourceSwitchChannelId = 70005;

    config->set_config(&wire);
    return config;
  });
  ON_CALL(destination, for_each).WillByDefault([](bool any_device, auto visit) {
    EXPECT_FALSE(any_device);
    for (int i = 0; i < 6; ++i) {
      CommonChannelPropertiesMock source;
      ON_CALL(source, get_id).WillByDefault(Return(70000 + i));
      ON_CALL(source, get_device_id).WillByDefault(Return(50));
      ON_CALL(source, get_channel_number).WillByDefault(Return(20 + i));
      bool more = true;
      visit(&source, &more);
      if (!more) break;
    }
  });
  for (auto encoding : {ChannelReferenceEncoding::ChannelId,
                        ChannelReferenceEncoding::LocalChannelNumber}) {
    char buffer[SUPLA_CHANNEL_CONFIG_MAXSIZE] = {};
    unsigned _supla_int16_t size = 0;
    destination.get_config(buffer, &size, SUPLA_CONFIG_TYPE_DEFAULT, 0,
                           encoding);
    ASSERT_EQ(sizeof(TChannelConfig_HVAC), size);
    auto wire = reinterpret_cast<TChannelConfig_HVAC *>(buffer);
    unsigned int base =
        encoding == ChannelReferenceEncoding::ChannelId ? 70000 : 20;
    EXPECT_EQ(base, wire->MainThermometerChannelId);
    EXPECT_EQ(base + 1, wire->AuxThermometerChannelId);
    EXPECT_EQ(base + 2, wire->BinarySensorChannelId);
    EXPECT_EQ(encoding == ChannelReferenceEncoding::ChannelId
                  ? base + 3
                  : ((base + 3) << 8) | 1,
              wire->MasterThermostatChannelId);
    EXPECT_EQ(encoding == ChannelReferenceEncoding::ChannelId
                  ? base + 4
                  : ((base + 4) << 8) | 1,
              wire->PumpSwitchChannelId);
    EXPECT_EQ(encoding == ChannelReferenceEncoding::ChannelId
                  ? base + 5
                  : ((base + 5) << 8) | 1,
              wire->HeatOrColdSourceSwitchChannelId);
  }
}
}  // namespace testing
