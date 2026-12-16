// SPDX-FileCopyrightText: AC SOFTWARE SP. Z O.O.
// SPDX-License-Identifier: GPL-2.0-or-later

#include "ProtoTest.h"

#include <cstddef>
#include <cstdio>

#include "gtest/gtest.h"  // NOLINT
#include "proto.h"

#define BUFFER_MAX_SIZE 131072

namespace {

class ProtoTest : public ::testing::Test {
 protected:
};

TEST_F(ProtoTest, check_size_of_structures_and_types) {
  EXPECT_EQ((unsigned int)2, sizeof(_supla_int16_t));
  EXPECT_EQ((unsigned int)4, sizeof(_supla_int_t));
  EXPECT_EQ((unsigned int)8, sizeof(_supla_int64_t));
  EXPECT_EQ((unsigned int)16, sizeof(struct _supla_timeval));
  EXPECT_EQ((unsigned int)10258, sizeof(TSuplaDataPacket));
  EXPECT_EQ((unsigned int)23, sizeof(TSDC_SuplaGetVersionResult));
  EXPECT_EQ((unsigned int)2, sizeof(TSDC_SuplaVersionError));
  EXPECT_EQ((unsigned int)16, sizeof(TDCS_SuplaPingServer));
  EXPECT_EQ((unsigned int)8, sizeof(TDCS_SuplaPingServer_COMPAT));
  EXPECT_EQ((unsigned int)16, sizeof(TSDC_SuplaPingServerResult));
  EXPECT_EQ((unsigned int)1, sizeof(TDCS_SuplaSetActivityTimeout));
  EXPECT_EQ((unsigned int)3, sizeof(TSDC_SuplaSetActivityTimeoutResult));
  EXPECT_EQ((unsigned int)16, sizeof(TSuplaChannelValue));
  EXPECT_EQ((unsigned int)17, sizeof(TSuplaChannelValue_B));
  EXPECT_EQ((unsigned int)1029, sizeof(TSuplaChannelExtendedValue));
  EXPECT_EQ((unsigned int)410, sizeof(TSC_SuplaLocation));
  EXPECT_EQ((unsigned int)8208, sizeof(TSC_SuplaLocationPack));
  EXPECT_EQ((unsigned int)13, sizeof(TDS_SuplaDeviceChannel));
  EXPECT_EQ((unsigned int)1940, sizeof(TDS_SuplaRegisterDevice));
  EXPECT_EQ((unsigned int)21, sizeof(TDS_SuplaDeviceChannel_B));
  EXPECT_EQ((unsigned int)25, sizeof(TDS_SuplaDeviceChannel_C));
  EXPECT_EQ((unsigned int)35, sizeof(TDS_SuplaDeviceChannel_D));
  EXPECT_EQ((unsigned int)2964, sizeof(TDS_SuplaRegisterDevice_B));
  EXPECT_EQ((unsigned int)3029, sizeof(TDS_SuplaRegisterDevice_C));
  EXPECT_EQ((unsigned int)3264, sizeof(TDS_SuplaRegisterDevice_D));
  EXPECT_EQ((unsigned int)3784, sizeof(TDS_SuplaRegisterDevice_E));
  EXPECT_EQ((unsigned int)5064, sizeof(TDS_SuplaRegisterDevice_F));
  EXPECT_EQ((unsigned int)5192, sizeof(TDS_SuplaRegisterDevice_G));
  EXPECT_EQ((unsigned int)7, sizeof(TSD_SuplaRegisterDeviceResult));
  EXPECT_EQ((unsigned int)265, sizeof(TSD_SuplaRegisterDeviceResult_B));
  EXPECT_EQ((unsigned int)9, sizeof(TDS_SuplaDeviceChannelValue));
  EXPECT_EQ((unsigned int)10, sizeof(TDS_SuplaDeviceChannelValue_B));
  EXPECT_EQ((unsigned int)14, sizeof(TDS_SuplaDeviceChannelValue_C));
  EXPECT_EQ((unsigned int)1030, sizeof(TDS_SuplaDeviceChannelExtendedValue));
  EXPECT_EQ((unsigned int)17, sizeof(TSD_SuplaChannelNewValue));
  EXPECT_EQ((unsigned int)22, sizeof(TSD_SuplaChannelGroupNewValue));
  EXPECT_EQ((unsigned int)6, sizeof(TDS_SuplaChannelNewValueResult));
  EXPECT_EQ((unsigned int)22, sizeof(TSC_SuplaChannelValue));
  EXPECT_EQ((unsigned int)23, sizeof(TSC_SuplaChannelValue_B));
  EXPECT_EQ((unsigned int)1033, sizeof(TSC_SuplaChannelExtendedValue));
  EXPECT_EQ((unsigned int)448, sizeof(TSC_SuplaChannelValuePack));
  EXPECT_EQ((unsigned int)468, sizeof(TSC_SuplaChannelValuePack_B));
  EXPECT_EQ((unsigned int)10202, sizeof(TSC_SuplaChannelExtendedValuePack));
  EXPECT_EQ((unsigned int)435, sizeof(TSC_SuplaChannel));
  EXPECT_EQ((unsigned int)8708, sizeof(TSC_SuplaChannelPack));
  EXPECT_EQ((unsigned int)444, sizeof(TSC_SuplaChannel_B));
  EXPECT_EQ((unsigned int)8888, sizeof(TSC_SuplaChannelPack_B));
  EXPECT_EQ((unsigned int)460, sizeof(TSC_SuplaChannel_C));
  EXPECT_EQ((unsigned int)461, sizeof(TSC_SuplaChannel_D));
  EXPECT_EQ((unsigned int)469, sizeof(TSC_SuplaChannel_E));
  EXPECT_EQ((unsigned int)9208, sizeof(TSC_SuplaChannelPack_C));
  EXPECT_EQ((unsigned int)9228, sizeof(TSC_SuplaChannelPack_D));
  EXPECT_EQ((unsigned int)9388, sizeof(TSC_SuplaChannelPack_E));
  EXPECT_EQ((unsigned int)426, sizeof(TSC_SuplaChannelGroup));
  EXPECT_EQ((unsigned int)8528, sizeof(TSC_SuplaChannelGroupPack));
  EXPECT_EQ((unsigned int)430, sizeof(TSC_SuplaChannelGroup_B));
  EXPECT_EQ((unsigned int)8608, sizeof(TSC_SuplaChannelGroupPack_B));
  EXPECT_EQ((unsigned int)9, sizeof(TSC_SuplaChannelGroupRelation));
  EXPECT_EQ((unsigned int)908, sizeof(TSC_SuplaChannelGroupRelationPack));
  EXPECT_EQ((unsigned int)1108, sizeof(TSC_SuplaChannelRelationPack));
  EXPECT_EQ((unsigned int)275, sizeof(TCS_SuplaRegisterClient));
  EXPECT_EQ((unsigned int)340, sizeof(TCS_SuplaRegisterClient_B));
  EXPECT_EQ((unsigned int)575, sizeof(TCS_SuplaRegisterClient_C));
  EXPECT_EQ((unsigned int)639, sizeof(TCS_SuplaRegisterClient_D));
  EXPECT_EQ((unsigned int)19, sizeof(TSC_SuplaRegisterClientResult));
  EXPECT_EQ((unsigned int)27, sizeof(TSC_SuplaRegisterClientResult_B));
  EXPECT_EQ((unsigned int)31, sizeof(TSC_SuplaRegisterClientResult_C));
  EXPECT_EQ((unsigned int)27, sizeof(TSC_SuplaRegisterClientResult_D));
  EXPECT_EQ((unsigned int)9, sizeof(TCS_SuplaChannelNewValue));
  EXPECT_EQ((unsigned int)12, sizeof(TCS_SuplaChannelNewValue_B));
  EXPECT_EQ((unsigned int)13, sizeof(TCS_SuplaNewValue));
  EXPECT_EQ((unsigned int)221, sizeof(TSC_SuplaEvent));
  EXPECT_EQ((unsigned int)17, sizeof(TDS_FirmwareUpdateParams));
  EXPECT_EQ((unsigned int)207, sizeof(TSD_FirmwareUpdate_Url));
  EXPECT_EQ((unsigned int)208, sizeof(TSD_FirmwareUpdate_UrlResult));
  EXPECT_EQ((unsigned int)8, sizeof(TSDC_RegistrationEnabled));
  EXPECT_EQ((unsigned int)264, sizeof(TSC_OAuthToken));
  EXPECT_EQ((unsigned int)265, sizeof(TSC_OAuthTokenRequestResult));
  EXPECT_EQ((unsigned int)62, sizeof(TElectricityMeter_Measurement));
  EXPECT_EQ((unsigned int)429, sizeof(TElectricityMeter_ExtendedValue));
  EXPECT_EQ((unsigned int)449, sizeof(TElectricityMeter_ExtendedValue_V2));
  EXPECT_EQ((unsigned int)454, sizeof(TElectricityMeter_ExtendedValue_V3));
  EXPECT_EQ((unsigned int)5, sizeof(TElectricityMeter_Value));
  EXPECT_EQ((unsigned int)40, sizeof(TSC_ImpulseCounter_ExtendedValue));
  EXPECT_EQ((unsigned int)8, sizeof(TSC_ImpulseCounter_Value));
  EXPECT_EQ((unsigned int)320, sizeof(TCS_SuperUserAuthorizationRequest));
  EXPECT_EQ((unsigned int)144, sizeof(TCS_DeviceCalCfgRequest));
  EXPECT_EQ((unsigned int)145, sizeof(TCS_DeviceCalCfgRequest_B));
  EXPECT_EQ((unsigned int)144, sizeof(TSC_DeviceCalCfgResult));
  EXPECT_EQ((unsigned int)149, sizeof(TSD_DeviceCalCfgRequest));
  EXPECT_EQ((unsigned int)148, sizeof(TDS_DeviceCalCfgResult));
  EXPECT_EQ((unsigned int)9, sizeof(TCS_TimerArmRequest));

  EXPECT_LE(sizeof(TDS_ImpulseCounter_Value),
            (unsigned int)SUPLA_CHANNELVALUE_SIZE);
  EXPECT_LE(sizeof(TSC_ImpulseCounter_ExtendedValue),
            (unsigned int)SUPLA_CHANNELEXTENDEDVALUE_SIZE);

  EXPECT_LE(sizeof(TElectricityMeter_Value),
            (unsigned int)SUPLA_CHANNELVALUE_SIZE);
  EXPECT_LE(sizeof(TElectricityMeter_ExtendedValue),
            (unsigned int)SUPLA_CHANNELEXTENDEDVALUE_SIZE);
  EXPECT_LE(sizeof(TElectricityMeter_ExtendedValue_V2),
            (unsigned int)SUPLA_CHANNELEXTENDEDVALUE_SIZE);
  EXPECT_LE(sizeof(TElectricityMeter_ExtendedValue_V3),
            (unsigned int)SUPLA_CHANNELEXTENDEDVALUE_SIZE);

  EXPECT_EQ((unsigned int)4, sizeof(TThermostat_Time));
  EXPECT_EQ((unsigned int)246, sizeof(TThermostat_ExtendedValue));
  EXPECT_EQ((unsigned int)6, sizeof(TThermostat_Value));
  EXPECT_EQ((unsigned int)169, sizeof(TThermostat_Schedule));
  EXPECT_EQ((unsigned int)104, sizeof(TThermostat_ScheduleCfg));
  EXPECT_EQ((unsigned int)22, sizeof(TThermostatTemperatureCfg));

  EXPECT_LE(sizeof(TThermostat_ExtendedValue),
            (unsigned int)SUPLA_CHANNELEXTENDEDVALUE_SIZE);
  EXPECT_LE(sizeof(TThermostat_Value), (unsigned int)SUPLA_CHANNELVALUE_SIZE);
  EXPECT_LE(sizeof(TThermostat_ScheduleCfg),
            (unsigned int)SUPLA_CALCFG_DATA_MAXSIZE);
  EXPECT_LE(sizeof(TThermostatTemperatureCfg),
            (unsigned int)SUPLA_CALCFG_DATA_MAXSIZE);

  EXPECT_EQ((unsigned int)63, sizeof(TSDC_UserLocalTimeResult));

  EXPECT_EQ((unsigned int)50, sizeof(TDSC_ChannelState));
  EXPECT_EQ((unsigned int)1008, sizeof(TSC_SuplaChannelStatePack));
  EXPECT_EQ((unsigned int)8, sizeof(TCSD_ChannelStateRequest));
  EXPECT_EQ((unsigned int)8, sizeof(TCS_SetChannelFunction));
  EXPECT_EQ((unsigned int)9, sizeof(TSC_SetChannelFunctionResult));
  EXPECT_EQ((unsigned int)660, sizeof(TSC_ChannelBasicCfg));
  EXPECT_EQ((unsigned int)4, sizeof(TCS_ChannelBasicCfgRequest));
  EXPECT_EQ((unsigned int)1, sizeof(TSC_ClientsReconnectRequestResult));
  EXPECT_EQ((unsigned int)8, sizeof(TCS_SetRegistrationEnabled));
  EXPECT_EQ((unsigned int)1, sizeof(TSC_SetRegistrationEnabledResult));
  EXPECT_EQ((unsigned int)4, sizeof(TCS_DeviceReconnectRequest));
  EXPECT_EQ((unsigned int)5, sizeof(TSC_DeviceReconnectRequestResult));
  EXPECT_EQ((unsigned int)409, sizeof(TDCS_SetCaption));
  EXPECT_EQ((unsigned int)410, sizeof(TSCD_SetCaptionResult));
  EXPECT_EQ((unsigned int)513, sizeof(TSD_ChannelFunctions));
  EXPECT_EQ((unsigned int)58, sizeof(TCalCfg_ZWave_Node));
  EXPECT_LE(sizeof(TCalCfg_ZWave_Node),
            (unsigned int)SUPLA_CALCFG_DATA_MAXSIZE);
  EXPECT_LE(sizeof(unsigned char), (unsigned int)SUPLA_CALCFG_DATA_MAXSIZE);
  EXPECT_LE(sizeof(TCalCfg_ProgressReport),
            (unsigned int)SUPLA_CALCFG_DATA_MAXSIZE);

  EXPECT_EQ((unsigned int)221, sizeof(TTimerState_ExtendedValue));
  EXPECT_EQ((unsigned int)271, sizeof(TChannelAndTimerState_ExtendedValue));

  EXPECT_LE(sizeof(TTimerState_ExtendedValue),
            (unsigned int)SUPLA_CHANNELEXTENDEDVALUE_SIZE);
  EXPECT_LE(sizeof(TChannelAndTimerState_ExtendedValue),
            (unsigned int)SUPLA_CHANNELEXTENDEDVALUE_SIZE);

  EXPECT_EQ((unsigned int)4, sizeof(TCalCfg_LightSourceLifespan));
  EXPECT_LE(sizeof(TCalCfg_LightSourceLifespan),
            (unsigned int)SUPLA_CALCFG_DATA_MAXSIZE);

  EXPECT_LE(sizeof(TDigiglass_Value), (unsigned int)SUPLA_CHANNELVALUE_SIZE);

  EXPECT_LE(sizeof(TCSD_Digiglass_NewValue),
            (unsigned int)SUPLA_CHANNELVALUE_SIZE);

  EXPECT_EQ((unsigned int)12, sizeof(TCalCfg_ZWave_WakeupSettingsReport));
  EXPECT_LE(sizeof(TCalCfg_ZWave_WakeupSettingsReport),
            (unsigned int)SUPLA_CALCFG_DATA_MAXSIZE);

  EXPECT_EQ((unsigned int)3, sizeof(TCalCfg_ZWave_WakeUpTime));
  EXPECT_LE(sizeof(TCalCfg_ZWave_WakeUpTime),
            (unsigned int)SUPLA_CALCFG_DATA_MAXSIZE);

  EXPECT_EQ((unsigned int)13, sizeof(TSD_ChannelIntParams));
  EXPECT_EQ((unsigned int)1, sizeof(TDS_GetChannelIntParamsRequest));
  EXPECT_EQ((unsigned int)4, sizeof(TRelayChannel_Value));
  EXPECT_LE(sizeof(TRelayChannel_Value), (unsigned int)SUPLA_CHANNELVALUE_SIZE);
  EXPECT_LE(sizeof(TActionTriggerProperties),
            (unsigned int)SUPLA_CHANNELVALUE_SIZE);

  EXPECT_EQ((unsigned int)6, sizeof(TDS_GetChannelConfigRequest));
  EXPECT_EQ((unsigned int)520, sizeof(TSD_ChannelConfig));
  EXPECT_EQ((unsigned int)520, sizeof(TSDS_SetChannelConfig));
  EXPECT_EQ((unsigned int)3, sizeof(TSDS_SetChannelConfigResult));

  EXPECT_EQ(sizeof(TChannelConfig_StaircaseTimer), 4);
  EXPECT_LE(sizeof(TChannelConfig_StaircaseTimer),
            (unsigned int)SUPLA_CHANNEL_CONFIG_MAXSIZE);

  EXPECT_EQ(sizeof(TChannelConfig_RollerShutter), 44);
  EXPECT_LE(sizeof(TChannelConfig_RollerShutter),
            (unsigned int)SUPLA_CHANNEL_CONFIG_MAXSIZE);

  EXPECT_EQ(sizeof(TChannelConfig_ActionTrigger), 16);
  EXPECT_EQ(offsetof(TChannelConfig_ActionTrigger, ActiveActions), 0U);
  EXPECT_EQ(offsetof(TChannelConfig_ActionTrigger, TemporaryUnlockDurationSec),
            4U);
  EXPECT_EQ(offsetof(TChannelConfig_ActionTrigger, TemporaryUnlockSensorEdge),
            8U);
  EXPECT_EQ(
      offsetof(TChannelConfig_ActionTrigger, TemporaryUnlockSensorChannelId),
      9U);
  EXPECT_EQ(offsetof(TChannelConfig_ActionTrigger, Reserved), 13U);
  EXPECT_LE(sizeof(TChannelConfig_ActionTrigger),
            (unsigned int)SUPLA_CHANNEL_CONFIG_MAXSIZE);

  EXPECT_EQ((unsigned int)539, sizeof(TSDS_SetDeviceConfig));
  EXPECT_EQ((unsigned int)10, sizeof(TSDS_SetDeviceConfigResult));
  EXPECT_LE(sizeof(TDeviceConfig_StatusLed),
            (unsigned int)SUPLA_DEVICE_CONFIG_MAXSIZE);
  EXPECT_LE(sizeof(TDeviceConfig_ScreenBrightness),
            (unsigned int)SUPLA_DEVICE_CONFIG_MAXSIZE);
  EXPECT_LE(sizeof(TDeviceConfig_ButtonVolume),
            (unsigned int)SUPLA_DEVICE_CONFIG_MAXSIZE);
  EXPECT_LE(sizeof(TDeviceConfig_DisableUserInterface),
            (unsigned int)SUPLA_DEVICE_CONFIG_MAXSIZE);
  EXPECT_LE(sizeof(TDeviceConfig_AutomaticTimeSync),
            (unsigned int)SUPLA_DEVICE_CONFIG_MAXSIZE);
  EXPECT_LE(sizeof(TDeviceConfig_HomeScreenOffDelay),
            (unsigned int)SUPLA_DEVICE_CONFIG_MAXSIZE);
  EXPECT_LE(sizeof(TDeviceConfig_HomeScreenContent),
            (unsigned int)SUPLA_DEVICE_CONFIG_MAXSIZE);
  EXPECT_EQ((unsigned int)8, sizeof(TDeviceConfig_InputActivation));
  EXPECT_LE(sizeof(TDeviceConfig_InputActivation),
            (unsigned int)SUPLA_DEVICE_CONFIG_MAXSIZE);

  EXPECT_EQ((unsigned int)8, sizeof(TCalCfg_RollerShutterSettings));
  EXPECT_LE(sizeof(TCalCfg_RollerShutterSettings),
            (unsigned int)SUPLA_CHANNEL_CONFIG_MAXSIZE);

  EXPECT_EQ(static_cast<size_t>(53), sizeof(TChannelConfig_FacadeBlind));
  EXPECT_LE(sizeof(TChannelConfig_FacadeBlind),
            static_cast<size_t>(SUPLA_CHANNEL_CONFIG_MAXSIZE));

  EXPECT_LE(sizeof(TDSC_RollerShutterValue),
            static_cast<size_t>(SUPLA_CHANNELVALUE_SIZE));
  EXPECT_LE(sizeof(TCSD_RollerShutterValue),
            static_cast<size_t>(SUPLA_CHANNELVALUE_SIZE));

  EXPECT_LE(sizeof(TDSC_FacadeBlindValue),
            static_cast<size_t>(SUPLA_CHANNELVALUE_SIZE));
  EXPECT_LE(sizeof(TCSD_FacadeBlindValue),
            static_cast<size_t>(SUPLA_CHANNELVALUE_SIZE));

  EXPECT_EQ((unsigned int)15, sizeof(TDS_ActionTrigger));

  EXPECT_EQ((unsigned int)420, sizeof(TSC_SuplaScene));
  EXPECT_EQ((unsigned int)8408, sizeof(TSC_SuplaScenePack));
  EXPECT_EQ((unsigned int)220, sizeof(TSC_SuplaSceneState));
  EXPECT_EQ((unsigned int)4408, sizeof(TSC_SuplaSceneStatePack));

  EXPECT_EQ((unsigned int)511, sizeof(TCS_Action));
  EXPECT_EQ((unsigned int)390, sizeof(TCS_ClientAuthorizationDetails));
  EXPECT_EQ((unsigned int)901, sizeof(TCS_ActionWithAuth));
  EXPECT_EQ((unsigned int)13, sizeof(TSC_ActionExecutionResult));

  EXPECT_EQ((unsigned int)16, sizeof(TAction_ShadingSystem_Parameters));
  EXPECT_EQ((unsigned int)16, sizeof(TAction_RGBW_Parameters));
  EXPECT_EQ((unsigned int)16, sizeof(TAction_AT_Parameters));
  EXPECT_EQ((unsigned int)16, sizeof(TAction_Relay_Parameters));

  EXPECT_LE(sizeof(TAction_ShadingSystem_Parameters),
            (unsigned int)SUPLA_ACTION_PARAM_MAXSIZE);
  EXPECT_LE(sizeof(TAction_RGBW_Parameters),
            (unsigned int)SUPLA_ACTION_PARAM_MAXSIZE);
  EXPECT_LE(sizeof(TAction_AT_Parameters),
            (unsigned int)SUPLA_ACTION_PARAM_MAXSIZE);
  EXPECT_LE(sizeof(TAction_Relay_Parameters),
            (unsigned int)SUPLA_ACTION_PARAM_MAXSIZE);

  EXPECT_EQ(sizeof(TSC_GetChannelValueResult), 1055);
  EXPECT_EQ(sizeof(TCS_GetChannelValueWithAuth), 394);

  EXPECT_EQ(sizeof(TDS_RegisterPushNotification), 11);
  EXPECT_EQ(sizeof(TDS_PushNotification), 399);
  EXPECT_EQ(sizeof(TCS_RegisterPnClientToken), 710);
  EXPECT_EQ(sizeof(TSC_RegisterPnClientTokenResult), 4);

  EXPECT_EQ(sizeof(THVACValue), 8);
  EXPECT_LE(sizeof(THVACValue), static_cast<size_t>(SUPLA_CHANNELVALUE_SIZE));

  EXPECT_EQ(sizeof(TChannelConfig_HVAC), 127);
  EXPECT_LE(sizeof(TChannelConfig_HVAC),
            static_cast<size_t>(SUPLA_CHANNEL_CONFIG_MAXSIZE));

  EXPECT_EQ(sizeof(TChannelConfig_WeeklySchedule), 356);
  EXPECT_LE(sizeof(TChannelConfig_WeeklySchedule),
            static_cast<size_t>(SUPLA_CHANNEL_CONFIG_MAXSIZE));

  EXPECT_EQ(sizeof(TChannelConfig_ExtendedWeeklySchedule),
            static_cast<size_t>(SUPLA_CHANNEL_CONFIG_MAXSIZE));
  EXPECT_EQ(offsetof(TChannelConfig_ExtendedWeeklySchedule, Payload),
            static_cast<size_t>(SUPLA_EXTENDED_WEEKLY_SCHEDULE_HEADER_SIZE));
  EXPECT_EQ(SUPLA_EXTENDED_WEEKLY_SCHEDULE_PAYLOAD_MAXSIZE, 496);

  EXPECT_EQ((unsigned int)544, sizeof(TSC_DeviceConfigUpdateOrResult));
  EXPECT_EQ((unsigned int)20, sizeof(TCS_GetDeviceConfigRequest));
  EXPECT_EQ((unsigned int)9, sizeof(TCS_GetChannelConfigRequest));
  EXPECT_EQ((unsigned int)523, sizeof(TSCS_ChannelConfig));
  EXPECT_EQ((unsigned int)524, sizeof(TSC_ChannelConfigUpdateOrResult));

  EXPECT_EQ(sizeof(TChannelConfig_BinarySensor), 32);
  EXPECT_LE(sizeof(TChannelConfig_BinarySensor),
            (unsigned int)SUPLA_CHANNEL_CONFIG_MAXSIZE);

  EXPECT_EQ(sizeof(TChannelConfig_TemperatureAndHumidity), 32);
  EXPECT_LE(sizeof(TChannelConfig_TemperatureAndHumidity),
            (unsigned int)SUPLA_CHANNEL_CONFIG_MAXSIZE);

  EXPECT_EQ(sizeof(TChannelConfig_GeneralPurposeMeasurement), 108);
  EXPECT_LE(sizeof(TChannelConfig_GeneralPurposeMeasurement),
            (unsigned int)SUPLA_CHANNEL_CONFIG_MAXSIZE);

  EXPECT_EQ(sizeof(TChannelConfig_GeneralPurposeMeter), 111);
  EXPECT_LE(sizeof(TChannelConfig_GeneralPurposeMeter),
            (unsigned int)SUPLA_CHANNEL_CONFIG_MAXSIZE);

  EXPECT_EQ(sizeof(TDS_SubdeviceDetails), 325);

  EXPECT_EQ(sizeof(TChannelConfig_OCR), 291);
  EXPECT_LE(sizeof(TChannelConfig_OCR),
            (unsigned int)SUPLA_CHANNEL_CONFIG_MAXSIZE);

  EXPECT_EQ(sizeof(TChannelConfig_ImpulseCounter), 61);
  EXPECT_LE(sizeof(TChannelConfig_ImpulseCounter),
            (unsigned int)SUPLA_CHANNEL_CONFIG_MAXSIZE);

  EXPECT_EQ(sizeof(TChannelConfig_ElectricityMeter), 72);
  EXPECT_LE(sizeof(TChannelConfig_ElectricityMeter),
            (unsigned int)SUPLA_CHANNEL_CONFIG_MAXSIZE);

  EXPECT_EQ(sizeof(TChannelConfig_PowerSwitch), 42);
  EXPECT_LE(sizeof(TChannelConfig_PowerSwitch),
            (unsigned int)SUPLA_CHANNEL_CONFIG_MAXSIZE);

  EXPECT_EQ(sizeof(TContainerChannel_Value), 3);
  EXPECT_LE(sizeof(TContainerChannel_Value),
            static_cast<size_t>(SUPLA_CHANNELVALUE_SIZE));

  EXPECT_EQ(sizeof(TContainer_SensorInfo), 5);

  EXPECT_EQ(sizeof(TChannelConfig_Container), 87);
  EXPECT_LE(sizeof(TChannelConfig_Container),
            (unsigned int)SUPLA_CHANNEL_CONFIG_MAXSIZE);

  EXPECT_EQ(sizeof(TValve_SensorInfo), 4);

  EXPECT_EQ(sizeof(TChannelConfig_Valve), 112);
  EXPECT_LE(sizeof(TChannelConfig_Valve),
            (unsigned int)SUPLA_CHANNEL_CONFIG_MAXSIZE);

  EXPECT_LE(sizeof(TValve_Value), (unsigned int)SUPLA_CHANNELVALUE_SIZE);
}

TEST_F(ProtoTest, actionModeNames) {
  struct ModeCase {
    int action_id;
    const char *name;
    unsigned char expected_mode;
  };
  const ModeCase cases[] = {
      {ACTION_SET_AT_PARAMETERS, "NOT_SET", SUPLA_BUTTON_MODE_NOT_SET},
      {ACTION_SET_AT_PARAMETERS, "LOCKED", SUPLA_BUTTON_MODE_LOCKED},
      {ACTION_SET_AT_PARAMETERS, "LOCKED_TEMPORARY_UNLOCK_ALLOWED",
       SUPLA_BUTTON_MODE_LOCKED_TEMPORARY_UNLOCK_ALLOWED},
      {ACTION_SET_AT_PARAMETERS, "CMD_TEMPORARY_UNLOCK",
       SUPLA_BUTTON_MODE_CMD_TEMPORARY_UNLOCK},
      {ACTION_SET_RELAY_PARAMETERS, "NOT_SET", SUPLA_RELAY_MODE_NOT_SET},
      {ACTION_SET_RELAY_PARAMETERS, "START_ON", SUPLA_RELAY_MODE_START_ON},
      {ACTION_SET_RELAY_PARAMETERS, "START_OFF", SUPLA_RELAY_MODE_START_OFF},
      {ACTION_SET_RELAY_PARAMETERS, "FORCED_ON", SUPLA_RELAY_MODE_FORCED_ON},
      {ACTION_SET_RELAY_PARAMETERS, "FORCED_OFF", SUPLA_RELAY_MODE_FORCED_OFF},
      {ACTION_SET_RELAY_PARAMETERS, "AUTOMATIC", SUPLA_RELAY_MODE_AUTOMATIC},
  };

  for (const ModeCase &test_case : cases) {
    unsigned char mode = 255;
    EXPECT_TRUE(supla_action_mode_from_text(test_case.action_id,
                                            test_case.name, &mode));
    EXPECT_EQ(mode, test_case.expected_mode);
  }

  unsigned char mode = 255;
  EXPECT_FALSE(supla_action_mode_from_text(ACTION_SET_AT_PARAMETERS,
                                           "AUTOMATIC", &mode));
  EXPECT_FALSE(supla_action_mode_from_text(ACTION_SET_RELAY_PARAMETERS,
                                           "LOCKED", &mode));
  EXPECT_FALSE(supla_action_mode_from_text(ACTION_SET_RELAY_PARAMETERS,
                                           "automatic", &mode));
  EXPECT_FALSE(supla_action_mode_from_text(ACTION_SET_RELAY_PARAMETERS, "5",
                                           &mode));
  EXPECT_FALSE(supla_action_mode_from_text(ACTION_SET_RGBW_PARAMETERS,
                                           "NOT_SET", &mode));
  EXPECT_FALSE(supla_action_mode_from_text(ACTION_SET_AT_PARAMETERS, nullptr,
                                           &mode));
  EXPECT_FALSE(supla_action_mode_from_text(ACTION_SET_AT_PARAMETERS, "LOCKED",
                                           nullptr));
  EXPECT_EQ(mode, 255);
}

TEST_F(ProtoTest, captionsThatShouldBeOfTheSameSize) {
  EXPECT_EQ(SUPLA_CHANNEL_CAPTION_MAXSIZE, SUPLA_CAPTION_MAXSIZE);
  EXPECT_EQ(SUPLA_LOCATION_CAPTION_MAXSIZE, SUPLA_CAPTION_MAXSIZE);
  EXPECT_EQ(SUPLA_SCENE_CAPTION_MAXSIZE, SUPLA_CAPTION_MAXSIZE);
}

TEST_F(ProtoTest, authorizationDetails) {
  TCS_SuplaRegisterClient_B register_client_b = {};
  TCS_SuplaRegisterClient_D register_client_d = {};
  TCS_ClientAuthorizationDetails auth;

  EXPECT_EQ(sizeof(register_client_b.AccessIDpwd), sizeof(auth.AccessIDpwd));
  EXPECT_EQ(sizeof(register_client_b.GUID), sizeof(auth.GUID));

  EXPECT_EQ(sizeof(register_client_d.AuthKey), sizeof(auth.AuthKey));
  EXPECT_EQ(sizeof(register_client_d.GUID), sizeof(auth.GUID));
  EXPECT_EQ(sizeof(register_client_d.Email), sizeof(auth.Email));
}

TEST_F(ProtoTest, init) {
  void *sproto = sproto_init();
  ASSERT_FALSE(sproto == NULL);
  ASSERT_EQ(SUPLA_PROTO_VERSION, sproto_get_version(sproto));
  sproto_free(sproto);
}

TEST_F(ProtoTest, littleEndian) {
  char i[] = {1, 2, 3, 4};
  ASSERT_EQ((unsigned int)4, sizeof(int));
  ASSERT_EQ(67305985, *(int *)i);
}

TEST_F(ProtoTest, sizeOfShort) { ASSERT_EQ((unsigned int)2, sizeof(short)); }

TEST_F(ProtoTest, set_version) {
  void *sproto = sproto_init();
  ASSERT_FALSE(sproto == NULL);

  sproto_set_version(sproto, SUPLA_PROTO_VERSION_MIN - 1);
  ASSERT_EQ(SUPLA_PROTO_VERSION, sproto_get_version(sproto));

  sproto_set_version(sproto, SUPLA_PROTO_VERSION + 1);
  ASSERT_EQ(SUPLA_PROTO_VERSION, sproto_get_version(sproto));

  sproto_set_version(sproto, SUPLA_PROTO_VERSION - 1);
  ASSERT_EQ(SUPLA_PROTO_VERSION - 1, sproto_get_version(sproto));

  sproto_free(sproto);
}

#ifndef SPROTO_WITHOUT_OUT_BUFFER
TEST_F(ProtoTest, out_dataexists) {
  void *sproto = sproto_init();
  ASSERT_FALSE(sproto == NULL);

  ASSERT_EQ(SUPLA_RESULT_FALSE, sproto_out_dataexists(sproto));

  TSuplaDataPacket sdp;
  sproto_sdp_init(sproto, &sdp);
  ASSERT_EQ(SUPLA_RESULT_TRUE, sproto_out_buffer_append(sproto, &sdp));

  ASSERT_EQ(SUPLA_RESULT_TRUE, sproto_out_dataexists(sproto));

  sproto_free(sproto);
}
#endif /*SPROTO_WITHOUT_OUT_BUFFER*/

TEST_F(ProtoTest, in_dataexists) {
  void *sproto = sproto_init();
  ASSERT_FALSE(sproto == NULL);

  ASSERT_EQ(SUPLA_RESULT_FALSE, sproto_in_dataexists(sproto));
  char c = 'S';

  ASSERT_EQ(SUPLA_RESULT_TRUE, sproto_in_buffer_append(sproto, &c, 1));

  ASSERT_EQ(SUPLA_RESULT_TRUE, sproto_in_dataexists(sproto));

  sproto_free(sproto);
}

TEST_F(ProtoTest, in_buffer_append) {
  void *sproto = sproto_init();
  ASSERT_FALSE(sproto == NULL);

  char data[BUFFER_MAX_SIZE];
  memset(data, 123, BUFFER_MAX_SIZE);

  ASSERT_EQ(SUPLA_RESULT_BUFFER_OVERFLOW,
            sproto_in_buffer_append(sproto, data, BUFFER_MAX_SIZE));

  ASSERT_EQ(SUPLA_RESULT_FALSE, sproto_in_dataexists(sproto));

  ASSERT_EQ(SUPLA_RESULT_BUFFER_OVERFLOW,
            sproto_in_buffer_append(sproto, data, BUFFER_MAX_SIZE + 1));

  ASSERT_EQ(SUPLA_RESULT_FALSE, sproto_in_dataexists(sproto));

  ASSERT_EQ(SUPLA_RESULT_TRUE,
            sproto_in_buffer_append(sproto, data, BUFFER_MAX_SIZE - 1));

  ASSERT_EQ(SUPLA_RESULT_TRUE, sproto_in_dataexists(sproto));

  sproto_free(sproto);
}

TEST_F(ProtoTest, pop_in_sdp_test1) {
  void *sproto = sproto_init();
  ASSERT_FALSE(sproto == NULL);

  TSuplaDataPacket sdp;
  sproto_sdp_init(sproto, &sdp);

  ASSERT_EQ(
      SUPLA_RESULT_TRUE,
      sproto_in_buffer_append(sproto, (char *)&sdp,
                              sizeof(TSuplaDataPacket) - SUPLA_MAX_DATA_SIZE));

  ASSERT_EQ(SUPLA_RESULT_TRUE,
            sproto_in_buffer_append(sproto, sproto_tag, SUPLA_TAG_SIZE));

  TSuplaDataPacket sdp_rcv;
  memset(&sdp_rcv, 0, sizeof(TSuplaDataPacket));

  ASSERT_EQ(SUPLA_RESULT_TRUE, sproto_pop_in_sdp(sproto, &sdp_rcv));

  ASSERT_EQ(0, memcmp(&sdp_rcv, &sdp, sizeof(TSuplaDataPacket)));

  sproto_free(sproto);
}

TEST_F(ProtoTest, pop_in_sdp_test2) {
  void *sproto = sproto_init();
  ASSERT_FALSE(sproto == NULL);

  TSuplaDataPacket sdp;
  sproto_sdp_init(sproto, &sdp);

  sdp.tag[2] = 'X';

  ASSERT_EQ(
      SUPLA_RESULT_TRUE,
      sproto_in_buffer_append(sproto, (char *)&sdp,
                              sizeof(TSuplaDataPacket) - SUPLA_MAX_DATA_SIZE));

  ASSERT_EQ(SUPLA_RESULT_TRUE,
            sproto_in_buffer_append(sproto, sproto_tag, SUPLA_TAG_SIZE));

  TSuplaDataPacket sdp_rcv;
  ASSERT_EQ(SUPLA_RESULT_DATA_ERROR, sproto_pop_in_sdp(sproto, &sdp_rcv));

  sproto_free(sproto);
}

TEST_F(ProtoTest, pop_in_sdp_test3) {
  void *sproto = sproto_init();
  ASSERT_FALSE(sproto == NULL);

  TSuplaDataPacket sdp;
  sproto_sdp_init(sproto, &sdp);

  ASSERT_EQ(
      SUPLA_RESULT_TRUE,
      sproto_in_buffer_append(sproto, (char *)&sdp,
                              sizeof(TSuplaDataPacket) - SUPLA_MAX_DATA_SIZE));

  ASSERT_EQ(SUPLA_RESULT_TRUE,
            sproto_in_buffer_append(sproto, sproto_tag, SUPLA_TAG_SIZE - 1));

  char c[] = "x";

  ASSERT_EQ(SUPLA_RESULT_TRUE, sproto_in_buffer_append(sproto, c, 1));

  TSuplaDataPacket sdp_rcv;
  ASSERT_EQ(SUPLA_RESULT_DATA_ERROR, sproto_pop_in_sdp(sproto, &sdp_rcv));

  sproto_free(sproto);
}

TEST_F(ProtoTest, pop_in_sdp_test4) {
  void *sproto = sproto_init();
  ASSERT_FALSE(sproto == NULL);

  TSuplaDataPacket sdp;
  sproto_sdp_init(sproto, &sdp);

  sdp.data_size = 1;

  ASSERT_EQ(
      SUPLA_RESULT_TRUE,
      sproto_in_buffer_append(sproto, (char *)&sdp,
                              sizeof(TSuplaDataPacket) - SUPLA_MAX_DATA_SIZE));

  ASSERT_EQ(SUPLA_RESULT_TRUE,
            sproto_in_buffer_append(sproto, sproto_tag, SUPLA_TAG_SIZE));

  TSuplaDataPacket sdp_rcv;
  ASSERT_EQ(SUPLA_RESULT_FALSE, sproto_pop_in_sdp(sproto, &sdp_rcv));

  sproto_free(sproto);
}

TEST_F(ProtoTest, pop_in_sdp_test5) {
  void *sproto = sproto_init();
  ASSERT_FALSE(sproto == NULL);

  TSuplaDataPacket sdp;
  sproto_sdp_init(sproto, &sdp);

  ASSERT_EQ(SUPLA_RESULT_TRUE,
            sproto_in_buffer_append(
                sproto, (char *)&sdp,
                sizeof(TSuplaDataPacket) - SUPLA_MAX_DATA_SIZE + 1));

  ASSERT_EQ(SUPLA_RESULT_TRUE,
            sproto_in_buffer_append(sproto, sproto_tag, SUPLA_TAG_SIZE));

  TSuplaDataPacket sdp_rcv;
  ASSERT_EQ(SUPLA_RESULT_DATA_ERROR, sproto_pop_in_sdp(sproto, &sdp_rcv));

  sproto_free(sproto);
}

TEST_F(ProtoTest, pop_in_sdp_test6) {
  void *sproto = sproto_init();
  ASSERT_FALSE(sproto == NULL);

  TSuplaDataPacket sdp;
  sproto_sdp_init(sproto, &sdp);

  sdp.data_size = SUPLA_MAX_DATA_SIZE + 1;

  ASSERT_EQ(
      SUPLA_RESULT_TRUE,
      sproto_in_buffer_append(sproto, (char *)&sdp, sizeof(TSuplaDataPacket)));

  char c[] = "x";

  ASSERT_EQ(SUPLA_RESULT_TRUE, sproto_in_buffer_append(sproto, c, 1));

  ASSERT_EQ(SUPLA_RESULT_TRUE,
            sproto_in_buffer_append(sproto, sproto_tag, SUPLA_TAG_SIZE));

  TSuplaDataPacket sdp_rcv;
  ASSERT_EQ(SUPLA_RESULT_DATA_ERROR, sproto_pop_in_sdp(sproto, &sdp_rcv));

  sproto_free(sproto);
}

TEST_F(ProtoTest, pop_in_sdp_test7) {
  void *sproto = sproto_init();
  ASSERT_FALSE(sproto == NULL);

  TSuplaDataPacket sdp;
  sproto_sdp_init(sproto, &sdp);

  sdp.version = SUPLA_PROTO_VERSION + 1;

  ASSERT_EQ(
      SUPLA_RESULT_TRUE,
      sproto_in_buffer_append(sproto, (char *)&sdp,
                              sizeof(TSuplaDataPacket) - SUPLA_MAX_DATA_SIZE));

  ASSERT_EQ(SUPLA_RESULT_TRUE,
            sproto_in_buffer_append(sproto, sproto_tag, SUPLA_TAG_SIZE));

  TSuplaDataPacket sdp_rcv;
  ASSERT_EQ(SUPLA_RESULT_VERSION_ERROR, sproto_pop_in_sdp(sproto, &sdp_rcv));

  sproto_free(sproto);
}

#ifndef SPROTO_WITHOUT_OUT_BUFFER
TEST_F(ProtoTest, out_buffer_append_test1) {
  void *sproto = sproto_init();
  ASSERT_FALSE(sproto == NULL);

  TSuplaDataPacket sdp;
  sproto_sdp_init(sproto, &sdp);

  ASSERT_EQ(SUPLA_RESULT_TRUE, sproto_out_buffer_append(sproto, &sdp));

  sproto_free(sproto);
}

TEST_F(ProtoTest, out_buffer_append_test2) {
  void *sproto = sproto_init();
  ASSERT_FALSE(sproto == NULL);

  TSuplaDataPacket sdp;
  sproto_sdp_init(sproto, &sdp);
  sdp.data_size = SUPLA_MAX_DATA_SIZE;

  ASSERT_EQ(SUPLA_RESULT_TRUE, sproto_out_buffer_append(sproto, &sdp));

  sproto_free(sproto);
}

TEST_F(ProtoTest, out_buffer_append_test3) {
  void *sproto = sproto_init();
  ASSERT_FALSE(sproto == NULL);

  TSuplaDataPacket sdp;
  sproto_sdp_init(sproto, &sdp);
  sdp.data_size = SUPLA_MAX_DATA_SIZE + 1;

  ASSERT_EQ(SUPLA_RESULT_DATA_TOO_LARGE,
            sproto_out_buffer_append(sproto, &sdp));

  sproto_free(sproto);
}

TEST_F(ProtoTest, pop_out_data) {
  void *sproto = sproto_init();
  ASSERT_FALSE(sproto == NULL);

  TSuplaDataPacket sdp;
  sproto_sdp_init(sproto, &sdp);
  sdp.data_size = 100;

  for (int a = 0; a < 100; a++) {
    sdp.data[a] = a;
  }

  ASSERT_EQ(SUPLA_RESULT_TRUE, sproto_out_buffer_append(sproto, &sdp));

  unsigned int expected_size = sizeof(TSuplaDataPacket) - SUPLA_MAX_DATA_SIZE +
                               sdp.data_size + SUPLA_TAG_SIZE;

  char *buffer = (char *)malloc(expected_size + 10);

  ASSERT_EQ(expected_size,
            sproto_pop_out_data(sproto, buffer, expected_size + 10));

  ASSERT_EQ(0, memcmp(buffer, &sdp, expected_size - SUPLA_TAG_SIZE));
  ASSERT_EQ(0, memcmp(&buffer[expected_size - SUPLA_TAG_SIZE],
                      (void *)sproto_tag, SUPLA_TAG_SIZE));

  free(buffer);

  sproto_free(sproto);
}

TEST_F(ProtoTest, set_null_terminated_string) {
  char src[] = "abcdefghijk";
  char msk[] = "nmoprstuwz123456789";
  char dst[] = "                   ";

  snprintf(dst, sizeof(dst), "%s", msk);
  unsigned _supla_int16_t dest_size = 0;

  sproto__set_null_terminated_string(NULL, dst, &dest_size, 10);

  EXPECT_EQ(dst[0], 0);
  EXPECT_EQ(dest_size, 1U);

  snprintf(dst, sizeof(dst), "%s", msk);
  dest_size = 0;

  sproto__set_null_terminated_string(src, dst, &dest_size, 1);

  EXPECT_EQ(dst[0], 0);
  EXPECT_EQ(dest_size, 1U);

  snprintf(dst, sizeof(dst), "%s", msk);
  dest_size = 0;

  sproto__set_null_terminated_string(src, dst, &dest_size, 5);

  EXPECT_EQ(dst[0], 'a');
  EXPECT_EQ(dst[1], 'b');
  EXPECT_EQ(dst[2], 'c');
  EXPECT_EQ(dst[3], 'd');
  EXPECT_EQ(dst[4], 0);
  EXPECT_EQ(dest_size, 5U);

  snprintf(dst, sizeof(dst), "%s", msk);
  dest_size = 0;

  sproto__set_null_terminated_string(src, dst, &dest_size, sizeof(dst));

  EXPECT_EQ(strncmp(src, dst, sizeof(dst)), 0);
  EXPECT_EQ(dest_size, strnlen(src, sizeof(src)) + 1);
}

TEST_F(ProtoTest, relayWeeklyScheduleFunctions) {
  EXPECT_TRUE(supla_weekly_schedule_is_relay_function(
      SUPLA_CHANNELFNC_LIGHTSWITCH));
  EXPECT_TRUE(supla_weekly_schedule_is_relay_function(
      SUPLA_CHANNELFNC_POWERSWITCH));
  EXPECT_TRUE(supla_weekly_schedule_is_relay_function(
      SUPLA_CHANNELFNC_STAIRCASETIMER));
  EXPECT_TRUE(supla_weekly_schedule_is_relay_function(
      SUPLA_CHANNELFNC_CONTROLLINGTHEGATE));
  EXPECT_TRUE(supla_weekly_schedule_is_relay_function(
      SUPLA_CHANNELFNC_CONTROLLINGTHEDOORLOCK));
  EXPECT_TRUE(supla_weekly_schedule_is_relay_function(
      SUPLA_CHANNELFNC_CONTROLLINGTHEGARAGEDOOR));
  EXPECT_TRUE(supla_weekly_schedule_is_relay_function(
      SUPLA_CHANNELFNC_CONTROLLINGTHEGATEWAYLOCK));

  EXPECT_FALSE(supla_weekly_schedule_is_relay_function(
      SUPLA_CHANNELFNC_HVAC_THERMOSTAT));
  EXPECT_FALSE(supla_weekly_schedule_is_relay_function(
      SUPLA_CHANNELFNC_PUMPSWITCH));
}

TEST_F(ProtoTest, weeklyScheduleProgramModeTypes) {
  EXPECT_EQ(supla_weekly_schedule_get_program_mode_type(
                SUPLA_CHANNELFNC_HVAC_THERMOSTAT),
            SUPLA_WEEKLY_SCHEDULE_PROGRAM_MODE_TYPE_HVAC);
  EXPECT_EQ(supla_weekly_schedule_get_program_mode_type(
                SUPLA_CHANNELFNC_HVAC_THERMOSTAT_DIFFERENTIAL),
            SUPLA_WEEKLY_SCHEDULE_PROGRAM_MODE_TYPE_HVAC);
  EXPECT_EQ(supla_weekly_schedule_get_program_mode_type(
                SUPLA_CHANNELFNC_LIGHTSWITCH),
            SUPLA_WEEKLY_SCHEDULE_PROGRAM_MODE_TYPE_RELAY);
  EXPECT_EQ(supla_weekly_schedule_get_program_mode_type(
                SUPLA_CHANNELFNC_ACTIONTRIGGER),
            SUPLA_WEEKLY_SCHEDULE_PROGRAM_MODE_TYPE_BUTTON);
  EXPECT_EQ(supla_weekly_schedule_get_program_mode_type(
                SUPLA_CHANNELFNC_PUMPSWITCH),
            SUPLA_WEEKLY_SCHEDULE_PROGRAM_MODE_TYPE_NOT_SUPPORTED);

  EXPECT_TRUE(supla_weekly_schedule_is_function_supported(
      SUPLA_CHANNELFNC_HVAC_THERMOSTAT));
  EXPECT_TRUE(supla_weekly_schedule_is_function_supported(
      SUPLA_CHANNELFNC_LIGHTSWITCH));
  EXPECT_TRUE(supla_weekly_schedule_is_function_supported(
      SUPLA_CHANNELFNC_ACTIONTRIGGER));
  EXPECT_FALSE(supla_weekly_schedule_is_function_supported(
      SUPLA_CHANNELFNC_PUMPSWITCH));
}

#endif /*SPROTO_WITHOUT_OUT_BUFFER*/

TEST_F(ProtoTest, suplan_frozen_wire_sizes) {
  EXPECT_EQ(30, SUPLA_PROTO_VERSION);
  EXPECT_EQ(0x80000, SUPLA_DEVICE_FLAG_SUPLAN_SUPPORTED);
  EXPECT_EQ(27U, sizeof(TSuplaSuplanPeerContext));
  EXPECT_EQ(5U, sizeof(TSuplaSuplanResource));
  EXPECT_EQ(6U, sizeof(TSuplaSuplanAclEntry));
  EXPECT_EQ(520U, sizeof(TSD_SuplaDeviceIdentities));
  EXPECT_EQ(5U, sizeof(TDS_SuplaDeviceIdentitiesResult));
  EXPECT_EQ(568U, sizeof(TSDS_SuplaSetSuplanSourceAssociation));
  EXPECT_EQ(65U, sizeof(TDS_SuplaSetSuplanSourceAssociationResult));
  EXPECT_EQ(600U, sizeof(TSDS_SuplaSetSuplanDestinationAssociation));
  EXPECT_EQ(32U, sizeof(TDS_SuplaSetSuplanDestinationAssociationResult));
  EXPECT_EQ(8U, sizeof(TDS_SuplaEnsureResourceAccess));
  EXPECT_EQ(6U, offsetof(TDS_SuplaEnsureResourceAccess, DeliveryMode));
  EXPECT_EQ(7U, offsetof(TDS_SuplaEnsureResourceAccess, Flags));
  EXPECT_EQ(0x01, SUPLA_SUPLAN_ENSURE_ACCESS_FLAG_ALLOW_APPROVAL);
  EXPECT_EQ(3U, sizeof(TSD_SuplaEnsureResourceAccessResult));
  EXPECT_EQ(2U, offsetof(TSD_SuplaEnsureResourceAccessResult, DeliveryMode));
  EXPECT_EQ(40U, sizeof(TSD_SuplaRemoteChannelState));
  EXPECT_EQ(4U, offsetof(TSD_SuplaRemoteChannelState, Channel));
  EXPECT_EQ(0, SUPLA_RESOURCE_DELIVERY_INVALID);
  EXPECT_EQ(1, SUPLA_RESOURCE_DELIVERY_SUPLAN_PEER);
  EXPECT_EQ(2, SUPLA_RESOURCE_DELIVERY_SERVER_STREAM);
  EXPECT_EQ(600U, sizeof(TSD_SuplaSetSuplanResourceBindings));
  EXPECT_EQ(36U, sizeof(TDS_SuplaSetSuplanResourceBindingsResult));
  EXPECT_EQ(8U, offsetof(TSD_SuplaDeviceIdentities, ChannelId));
  EXPECT_EQ(34U, offsetof(TSDS_SuplaSetSuplanSourceAssociation, Acl));
  EXPECT_EQ(66U,
            offsetof(TSDS_SuplaSetSuplanDestinationAssociation, Resources));
}

}  // namespace
