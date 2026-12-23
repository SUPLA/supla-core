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

#include "mqtt_channel_message_provider.h"

#include <stdlib.h>
#include <string.h>

#include <cstdio>
#include <memory>
#include <algorithm>
#include <string>

#include "device/channel_property_getter.h"
#include "device/device.h"
#include "device/extended_value/channel_em_extended_value.h"
#include "device/value/channel_hvac_value.h"
#include "device/extended_value/channel_ic_extended_value.h"
#include "jsonconfig/channel/action_trigger_config.h"
#include "jsonconfig/channel/general_purpose_measurement_config.h"
#include "jsonconfig/channel/hvac_config.h"
#include "log.h"
#include "user/user.h"

using std::string;

supla_mqtt_channel_message_provider::supla_mqtt_channel_message_provider(void)
    : supla_mqtt_message_provider() {
  row = NULL;
}

supla_mqtt_channel_message_provider::~supla_mqtt_channel_message_provider(
    void) {}

void supla_mqtt_channel_message_provider::channel_type_to_string(
    int type, char *buf, size_t buf_size) {
  // Names adapted to
  // https://github.com/SUPLA/supla-cloud/blob/b0afbfba770c4426154684668782aacbab82d0ee/src/SuplaBundle/Enums/ChannelType.php#L26
  switch (type) {
    case SUPLA_CHANNELTYPE_BINARYSENSOR:
      snprintf(buf, buf_size, "BINARYSENSOR");
      break;
    case SUPLA_CHANNELTYPE_SENSORNC:
      snprintf(buf, buf_size, "SENSORNC");
      break;
    case SUPLA_CHANNELTYPE_DISTANCESENSOR:
      snprintf(buf, buf_size, "DISTANCESENSOR");
      break;
    case SUPLA_CHANNELTYPE_CALLBUTTON:
      snprintf(buf, buf_size, "CALLBUTTON");
      break;
    case SUPLA_CHANNELTYPE_RELAYHFD4:
      snprintf(buf, buf_size, "RELAYHFD4");
      break;
    case SUPLA_CHANNELTYPE_RELAYG5LA1A:
      snprintf(buf, buf_size, "RELAYG5LA1A");
      break;
    case SUPLA_CHANNELTYPE_2XRELAYG5LA1A:
      snprintf(buf, buf_size, "RELAY2XG5LA1A");
      break;
    case SUPLA_CHANNELTYPE_RELAY:
      snprintf(buf, buf_size, "RELAY");
      break;
    case SUPLA_CHANNELTYPE_THERMOMETERDS18B20:
      snprintf(buf, buf_size, "THERMOMETERDS18B20");
      break;
    case SUPLA_CHANNELTYPE_DHT11:
      snprintf(buf, buf_size, "DHT11");
      break;
    case SUPLA_CHANNELTYPE_DHT22:
      snprintf(buf, buf_size, "DHT22");
      break;
    case SUPLA_CHANNELTYPE_DHT21:
      snprintf(buf, buf_size, "DHT21");
      break;
    case SUPLA_CHANNELTYPE_AM2302:
      snprintf(buf, buf_size, "AM2302");
      break;
    case SUPLA_CHANNELTYPE_AM2301:
      snprintf(buf, buf_size, "AM2301");
      break;
    case SUPLA_CHANNELTYPE_THERMOMETER:
      snprintf(buf, buf_size, "THERMOMETER");
      break;
    case SUPLA_CHANNELTYPE_HUMIDITYSENSOR:
      snprintf(buf, buf_size, "HUMIDITYSENSOR");
      break;
    case SUPLA_CHANNELTYPE_HUMIDITYANDTEMPSENSOR:
      snprintf(buf, buf_size, "HUMIDITYANDTEMPSENSOR");
      break;
    case SUPLA_CHANNELTYPE_WINDSENSOR:
      snprintf(buf, buf_size, "WINDSENSOR");
      break;
    case SUPLA_CHANNELTYPE_PRESSURESENSOR:
      snprintf(buf, buf_size, "PRESSURESENSOR");
      break;
    case SUPLA_CHANNELTYPE_RAINSENSOR:
      snprintf(buf, buf_size, "RAINSENSOR");
      break;
    case SUPLA_CHANNELTYPE_WEIGHTSENSOR:
      snprintf(buf, buf_size, "WEIGHTSENSOR");
      break;
    case SUPLA_CHANNELTYPE_WEATHER_STATION:
      snprintf(buf, buf_size, "WEATHER_STATION");
      break;
    case SUPLA_CHANNELTYPE_DIMMER:
      snprintf(buf, buf_size, "DIMMER");
      break;
    case SUPLA_CHANNELTYPE_RGBLEDCONTROLLER:
      snprintf(buf, buf_size, "RGBLEDCONTROLLER");
      break;
    case SUPLA_CHANNELTYPE_DIMMERANDRGBLED:
      snprintf(buf, buf_size, "DIMMERANDRGBLED");
      break;
    case SUPLA_CHANNELTYPE_ELECTRICITY_METER:
      snprintf(buf, buf_size, "ELECTRICITYMETER");
      break;
    case SUPLA_CHANNELTYPE_IMPULSE_COUNTER:
      snprintf(buf, buf_size, "IMPULSECOUNTER");
      break;
    case SUPLA_CHANNELTYPE_THERMOSTAT:
      snprintf(buf, buf_size, "THERMOSTAT");
      break;
    case SUPLA_CHANNELTYPE_THERMOSTAT_HEATPOL_HOMEPLUS:
      snprintf(buf, buf_size, "THERMOSTATHEATPOLHOMEPLUS");
      break;
    case SUPLA_CHANNELTYPE_VALVE_OPENCLOSE:
      snprintf(buf, buf_size, "VALVEOPENCLOSE");
      break;
    case SUPLA_CHANNELTYPE_VALVE_PERCENTAGE:
      snprintf(buf, buf_size, "VALVEPERCENTAGE");
      break;
    case SUPLA_CHANNELTYPE_BRIDGE:
      snprintf(buf, buf_size, "BRIDGE");
      break;
    case SUPLA_CHANNELTYPE_GENERAL_PURPOSE_MEASUREMENT:
      snprintf(buf, buf_size, "GENERAL_PURPOSE_MEASUREMENT");
      break;
    case SUPLA_CHANNELTYPE_GENERAL_PURPOSE_METER:
      snprintf(buf, buf_size, "GENERAL_PURPOSE_METER");
      break;
    case SUPLA_CHANNELTYPE_ENGINE:
      snprintf(buf, buf_size, "ENGINE");
      break;
    case SUPLA_CHANNELTYPE_ACTIONTRIGGER:
      snprintf(buf, buf_size, "ACTION_TRIGGER");
      break;
    case SUPLA_CHANNELTYPE_DIGIGLASS:
      snprintf(buf, buf_size, "DIGIGLASS");
      break;
    case SUPLA_CHANNELTYPE_HVAC:
      snprintf(buf, buf_size, "HVAC");
      break;
    default:
      buf[0] = 0;
      break;
  }
}

void supla_mqtt_channel_message_provider::channel_function_to_string(
    int func, char *buf, size_t buf_size) {
  // Names adapted to
  // https://github.com/SUPLA/supla-cloud/blob/b0afbfba770c4426154684668782aacbab82d0ee/src/SuplaBundle/Enums/ChannelFunction.php#L28

  switch (func) {
    case SUPLA_CHANNELFNC_NONE:
      snprintf(buf, buf_size, "NONE");
      break;
    case SUPLA_CHANNELFNC_CONTROLLINGTHEGATEWAYLOCK:
      snprintf(buf, buf_size, "CONTROLLINGTHEGATEWAYLOCK");
      break;
    case SUPLA_CHANNELFNC_CONTROLLINGTHEGATE:
      snprintf(buf, buf_size, "CONTROLLINGTHEGATE");
      break;
    case SUPLA_CHANNELFNC_CONTROLLINGTHEGARAGEDOOR:
      snprintf(buf, buf_size, "CONTROLLINGTHEGARAGEDOOR");
      break;
    case SUPLA_CHANNELFNC_THERMOMETER:
      snprintf(buf, buf_size, "THERMOMETER");
      break;
    case SUPLA_CHANNELFNC_HUMIDITY:
      snprintf(buf, buf_size, "HUMIDITY");
      break;
    case SUPLA_CHANNELFNC_HUMIDITYANDTEMPERATURE:
      snprintf(buf, buf_size, "HUMIDITYANDTEMPERATURE");
      break;
    case SUPLA_CHANNELFNC_OPENINGSENSOR_GATEWAY:
      snprintf(buf, buf_size, "OPENINGSENSOR_GATEWAY");
      break;
    case SUPLA_CHANNELFNC_OPENINGSENSOR_GATE:
      snprintf(buf, buf_size, "OPENINGSENSOR_GATE");
      break;
    case SUPLA_CHANNELFNC_OPENINGSENSOR_GARAGEDOOR:
      snprintf(buf, buf_size, "OPENINGSENSOR_GARAGEDOOR");
      break;
    case SUPLA_CHANNELFNC_NOLIQUIDSENSOR:
      snprintf(buf, buf_size, "NOLIQUIDSENSOR");
      break;
    case SUPLA_CHANNELFNC_CONTROLLINGTHEDOORLOCK:
      snprintf(buf, buf_size, "CONTROLLINGTHEDOORLOCK");
      break;
    case SUPLA_CHANNELFNC_OPENINGSENSOR_DOOR:
      snprintf(buf, buf_size, "OPENINGSENSOR_DOOR");
      break;
    case SUPLA_CHANNELFNC_CONTROLLINGTHEROLLERSHUTTER:
      snprintf(buf, buf_size, "CONTROLLINGTHEROLLERSHUTTER");
      break;
    case SUPLA_CHANNELFNC_CONTROLLINGTHEROOFWINDOW:
      snprintf(buf, buf_size, "CONTROLLINGTHEROOFWINDOW");
      break;
    case SUPLA_CHANNELFNC_CONTROLLINGTHEFACADEBLIND:
      snprintf(buf, buf_size, "CONTROLLINGTHEFACADEBLIND");
      break;
    case SUPLA_CHANNELFNC_TERRACE_AWNING:
      snprintf(buf, buf_size, "TERRACE_AWNING");
      break;
    case SUPLA_CHANNELFNC_PROJECTOR_SCREEN:
      snprintf(buf, buf_size, "PROJECTOR_SCREEN");
      break;
    case SUPLA_CHANNELFNC_CURTAIN:
      snprintf(buf, buf_size, "CURTAIN");
      break;
    case SUPLA_CHANNELFNC_VERTICAL_BLIND:
      snprintf(buf, buf_size, "VERTICAL_BLIND");
      break;
    case SUPLA_CHANNELFNC_ROLLER_GARAGE_DOOR:
      snprintf(buf, buf_size, "ROLLER_GARAGE_DOOR");
      break;
    case SUPLA_CHANNELFNC_OPENINGSENSOR_ROLLERSHUTTER:
      snprintf(buf, buf_size, "OPENINGSENSOR_ROLLERSHUTTER");
      break;
    case SUPLA_CHANNELFNC_OPENINGSENSOR_ROOFWINDOW:
      snprintf(buf, buf_size, "OPENINGSENSOR_ROOFWINDOW");
      break;
    case SUPLA_CHANNELFNC_POWERSWITCH:
      snprintf(buf, buf_size, "POWERSWITCH");
      break;
    case SUPLA_CHANNELFNC_LIGHTSWITCH:
      snprintf(buf, buf_size, "LIGHTSWITCH");
      break;
    case SUPLA_CHANNELFNC_RING:
      snprintf(buf, buf_size, "RING");
      break;
    case SUPLA_CHANNELFNC_ALARM:
      snprintf(buf, buf_size, "ALARM");
      break;
    case SUPLA_CHANNELFNC_NOTIFICATION:
      snprintf(buf, buf_size, "NOTIFICATION");
      break;
    case SUPLA_CHANNELFNC_DIMMER:
      snprintf(buf, buf_size, "DIMMER");
      break;
    case SUPLA_CHANNELFNC_DIMMER_CCT:
      snprintf(buf, buf_size, "DIMMER_CCT");
      break;
    case SUPLA_CHANNELFNC_DIMMER_CCT_AND_RGB:
      snprintf(buf, buf_size, "DIMMER_CCT_AND_RGB");
      break;
    case SUPLA_CHANNELFNC_RGBLIGHTING:
      snprintf(buf, buf_size, "RGBLIGHTING");
      break;
    case SUPLA_CHANNELFNC_DIMMERANDRGBLIGHTING:
      snprintf(buf, buf_size, "DIMMERANDRGBLIGHTING");
      break;
    case SUPLA_CHANNELFNC_DEPTHSENSOR:
      snprintf(buf, buf_size, "DEPTHSENSOR");
      break;
    case SUPLA_CHANNELFNC_DISTANCESENSOR:
      snprintf(buf, buf_size, "DISTANCESENSOR");
      break;
    case SUPLA_CHANNELFNC_OPENINGSENSOR_WINDOW:
      snprintf(buf, buf_size, "OPENINGSENSOR_WINDOW");
      break;
    case SUPLA_CHANNELFNC_HOTELCARDSENSOR:
      snprintf(buf, buf_size, "HOTELCARDSENSOR");
      break;
    case SUPLA_CHANNELFNC_ALARMARMAMENTSENSOR:
      snprintf(buf, buf_size, "ALARMARMAMENTSENSOR");
      break;
    case SUPLA_CHANNELFNC_MAILSENSOR:
      snprintf(buf, buf_size, "MAILSENSOR");
      break;
    case SUPLA_CHANNELFNC_WINDSENSOR:
      snprintf(buf, buf_size, "WINDSENSOR");
      break;
    case SUPLA_CHANNELFNC_PRESSURESENSOR:
      snprintf(buf, buf_size, "PRESSURESENSOR");
      break;
    case SUPLA_CHANNELFNC_RAINSENSOR:
      snprintf(buf, buf_size, "RAINSENSOR");
      break;
    case SUPLA_CHANNELFNC_WEIGHTSENSOR:
      snprintf(buf, buf_size, "WEIGHTSENSOR");
      break;
    case SUPLA_CHANNELFNC_WEATHER_STATION:
      snprintf(buf, buf_size, "WEATHER_STATION");
      break;
    case SUPLA_CHANNELFNC_STAIRCASETIMER:
      snprintf(buf, buf_size, "STAIRCASETIMER");
      break;
    case SUPLA_CHANNELFNC_ELECTRICITY_METER:
      snprintf(buf, buf_size, "ELECTRICITYMETER");
      break;
    case SUPLA_CHANNELFNC_IC_ELECTRICITY_METER:
      snprintf(buf, buf_size, "IC_ELECTRICITYMETER");
      break;
    case SUPLA_CHANNELFNC_IC_GAS_METER:
      snprintf(buf, buf_size, "IC_GASMETER");
      break;
    case SUPLA_CHANNELFNC_IC_WATER_METER:
      snprintf(buf, buf_size, "IC_WATERMETER");
      break;
    case SUPLA_CHANNELFNC_IC_HEAT_METER:
      snprintf(buf, buf_size, "IC_HEATMETER");
      break;
    case SUPLA_CHANNELFNC_THERMOSTAT_HEATPOL_HOMEPLUS:
      snprintf(buf, buf_size, "THERMOSTATHEATPOLHOMEPLUS");
      break;
    case SUPLA_CHANNELFNC_VALVE_OPENCLOSE:
      snprintf(buf, buf_size, "VALVEOPENCLOSE");
      break;
    case SUPLA_CHANNELFNC_VALVE_PERCENTAGE:
      snprintf(buf, buf_size, "VALVEPERCENTAGE");
      break;
    case SUPLA_CHANNELFNC_GENERAL_PURPOSE_MEASUREMENT:
      snprintf(buf, buf_size, "GENERAL_PURPOSE_MEASUREMENT");
      break;
    case SUPLA_CHANNELFNC_GENERAL_PURPOSE_METER:
      snprintf(buf, buf_size, "GENERAL_PURPOSE_METER");
      break;
    case SUPLA_CHANNELFNC_CONTROLLINGTHEENGINESPEED:
      snprintf(buf, buf_size, "CONTROLLINGTHEENGINESPEED");
      break;
    case SUPLA_CHANNELFNC_ACTIONTRIGGER:
      snprintf(buf, buf_size, "ACTION_TRIGGER");
      break;
    case SUPLA_CHANNELFNC_DIGIGLASS_HORIZONTAL:
      snprintf(buf, buf_size, "DIGIGLASS_HORIZONTAL");
      break;
    case SUPLA_CHANNELFNC_DIGIGLASS_VERTICAL:
      snprintf(buf, buf_size, "DIGIGLASS_VERTICAL");
      break;
    case SUPLA_CHANNELFNC_HVAC_THERMOSTAT:
      snprintf(buf, buf_size, "HVAC_THERMOSTAT");
      break;
    case SUPLA_CHANNELFNC_HVAC_THERMOSTAT_HEAT_COOL:
      snprintf(buf, buf_size, "HVAC_THERMOSTAT_HEAT_COOL");
      break;
    case SUPLA_CHANNELFNC_HVAC_THERMOSTAT_DIFFERENTIAL:
      snprintf(buf, buf_size, "HVAC_THERMOSTAT_DIFFERENTIAL");
      break;
    case SUPLA_CHANNELFNC_HVAC_DOMESTIC_HOT_WATER:
      snprintf(buf, buf_size, "HVAC_DOMESTIC_HOT_WATER");
      break;
    case SUPLA_CHANNELFNC_MOTION_SENSOR:
      snprintf(buf, buf_size, "MOTION_SENSOR");
      break;
    case SUPLA_CHANNELFNC_BINARY_SENSOR:
      snprintf(buf, buf_size, "BINARY_SENSOR");
      break;
    case SUPLA_CHANNELFNC_FLOOD_SENSOR:
      snprintf(buf, buf_size, "FLOOD_SENSOR");
      break;
    case SUPLA_CHANNELFNC_SMOKE_SENSOR:
      snprintf(buf, buf_size, "SMOKE_SENSOR");
      break;
    case SUPLA_CHANNELFNC_CARBON_MONOXIDE_SENSOR:
      snprintf(buf, buf_size, "CARBON_MONOXIDE_SENSOR");
      break;
    case SUPLA_CHANNELFNC_GAS_SENSOR:
      snprintf(buf, buf_size, "GAS_SENSOR");
      break;
    case SUPLA_CHANNELFNC_CONTAINER_LEVEL_SENSOR:
      snprintf(buf, buf_size, "CONTAINER_LEVEL_SENSOR");
      break;
    default:
      buf[0] = 0;
      break;
  }
}

void supla_mqtt_channel_message_provider::get_not_empty_caption(
    int func, const char *caption_in, const char *caption_if_empty,
    char *caption_out) {
  if (!caption_out) {
    return;
  }

  if (caption_in && caption_in[0] != 0) {
    snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "%s", caption_in);
    return;
  }

  if (caption_if_empty && caption_if_empty[0] != 0) {
    snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "%s",
             caption_if_empty);

    return;
  }

  switch (func) {
    case SUPLA_CHANNELFNC_CONTROLLINGTHEGATEWAYLOCK:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "Gateway");
      break;
    case SUPLA_CHANNELFNC_CONTROLLINGTHEGATE:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "Gate");
      break;
    case SUPLA_CHANNELFNC_CONTROLLINGTHEGARAGEDOOR:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "Garage door");
      break;
    case SUPLA_CHANNELFNC_THERMOMETER:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "Thermometer");
      break;
    case SUPLA_CHANNELFNC_HUMIDITY:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "Humidity");
      break;
    case SUPLA_CHANNELFNC_HUMIDITYANDTEMPERATURE:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE,
               "Temperature and Humidity");
      break;
    case SUPLA_CHANNELFNC_OPENINGSENSOR_GATEWAY:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE,
               "Gateway opening sensor");
      break;
    case SUPLA_CHANNELFNC_OPENINGSENSOR_GATE:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE,
               "Gate opening sensor");
      break;
    case SUPLA_CHANNELFNC_OPENINGSENSOR_GARAGEDOOR:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE,
               "Garage door opening sensor");
      break;
    case SUPLA_CHANNELFNC_NOLIQUIDSENSOR:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "No liquid sensor");
      break;
    case SUPLA_CHANNELFNC_CONTROLLINGTHEDOORLOCK:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE,
               "Door lock operation");
      break;
    case SUPLA_CHANNELFNC_OPENINGSENSOR_DOOR:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE,
               "Door opening sensor");
      break;
    case SUPLA_CHANNELFNC_CONTROLLINGTHEROLLERSHUTTER:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE,
               "Roller shutter operation");
      break;
    case SUPLA_CHANNELFNC_CONTROLLINGTHEFACADEBLIND:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE,
               "Facade blind operation");
      break;
    case SUPLA_CHANNELFNC_CONTROLLINGTHEROOFWINDOW:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE,
               "Roof window operation");
      break;
    case SUPLA_CHANNELFNC_OPENINGSENSOR_ROLLERSHUTTER:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE,
               "Roller shutter opening sensor");
      break;
    case SUPLA_CHANNELFNC_OPENINGSENSOR_ROOFWINDOW:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE,
               "Roof window opening sensor");
      break;
    case SUPLA_CHANNELFNC_TERRACE_AWNING:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "Terrace awning");
      break;
    case SUPLA_CHANNELFNC_PROJECTOR_SCREEN:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "Projector screen");
      break;
    case SUPLA_CHANNELFNC_CURTAIN:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "Curtain");
      break;
    case SUPLA_CHANNELFNC_VERTICAL_BLIND:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "Vertical blind");
      break;
    case SUPLA_CHANNELFNC_ROLLER_GARAGE_DOOR:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE,
               "Roller garage door");
      break;
    case SUPLA_CHANNELFNC_POWERSWITCH:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "On/Off switch");
      break;
    case SUPLA_CHANNELFNC_LIGHTSWITCH:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "Light switch");
      break;
    case SUPLA_CHANNELFNC_RING:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "Ring");
      break;
    case SUPLA_CHANNELFNC_ALARM:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "Alarm");
      break;
    case SUPLA_CHANNELFNC_NOTIFICATION:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "Notification");
      break;
    case SUPLA_CHANNELFNC_DIMMER:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "Dimmer");
      break;
    case SUPLA_CHANNELFNC_DIMMER_CCT:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "Dimmer CCT");
      break;
    case SUPLA_CHANNELFNC_DIMMER_CCT_AND_RGB:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE,
               "Dimmer CCT and RGB lighting");
      break;
    case SUPLA_CHANNELFNC_RGBLIGHTING:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "RGB lighting");
      break;
    case SUPLA_CHANNELFNC_DIMMERANDRGBLIGHTING:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE,
               "Dimmer and RGB lighting");
      break;
    case SUPLA_CHANNELFNC_DEPTHSENSOR:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "Depth sensor");
      break;
    case SUPLA_CHANNELFNC_DISTANCESENSOR:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "Distance sensor");
      break;
    case SUPLA_CHANNELFNC_OPENINGSENSOR_WINDOW:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE,
               "Window opening sensor");
      break;
    case SUPLA_CHANNELFNC_HOTELCARDSENSOR:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "Hotel card sensor");
      break;
    case SUPLA_CHANNELFNC_ALARMARMAMENTSENSOR:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE,
               "Alarm armament sensor");
      break;
    case SUPLA_CHANNELFNC_MAILSENSOR:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "Mail sensor");
      break;
    case SUPLA_CHANNELFNC_WINDSENSOR:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "Wind sensor");
      break;
    case SUPLA_CHANNELFNC_PRESSURESENSOR:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "Pressure sensor");
      break;
    case SUPLA_CHANNELFNC_RAINSENSOR:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "Rain sensor");
      break;
    case SUPLA_CHANNELFNC_WEIGHTSENSOR:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "Weight sensor");
      break;
    case SUPLA_CHANNELFNC_WEATHER_STATION:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "Weather sensor");
      break;
    case SUPLA_CHANNELFNC_STAIRCASETIMER:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "Staircase timer");
      break;
    case SUPLA_CHANNELFNC_ELECTRICITY_METER:
    case SUPLA_CHANNELFNC_IC_ELECTRICITY_METER:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "Electricity meter");
      break;
    case SUPLA_CHANNELFNC_IC_GAS_METER:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "Gas meter");
      break;
    case SUPLA_CHANNELFNC_IC_WATER_METER:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "Water meter");
      break;
    case SUPLA_CHANNELFNC_IC_HEAT_METER:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "Heat meter");
      break;
    case SUPLA_CHANNELFNC_THERMOSTAT_HEATPOL_HOMEPLUS:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "Home+ Heater");
      break;
    case SUPLA_CHANNELFNC_VALVE_OPENCLOSE:
    case SUPLA_CHANNELFNC_VALVE_PERCENTAGE:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "Valve");
      break;
    case SUPLA_CHANNELFNC_GENERAL_PURPOSE_MEASUREMENT:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE,
               "General purpose measurement");
      break;
    case SUPLA_CHANNELFNC_GENERAL_PURPOSE_METER:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE,
               "General purpose meter");
      break;
    case SUPLA_CHANNELFNC_CONTROLLINGTHEENGINESPEED:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE,
               "Engine speed controller");
      break;
    case SUPLA_CHANNELFNC_ACTIONTRIGGER:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "Action trigger");
      break;
    case SUPLA_CHANNELFNC_DIGIGLASS_HORIZONTAL:
    case SUPLA_CHANNELFNC_DIGIGLASS_VERTICAL:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "Digiglass");
      break;
    case SUPLA_CHANNELFNC_HVAC_THERMOSTAT:
    case SUPLA_CHANNELFNC_HVAC_THERMOSTAT_HEAT_COOL:
    case SUPLA_CHANNELFNC_HVAC_THERMOSTAT_DIFFERENTIAL:
    case SUPLA_CHANNELFNC_HVAC_DOMESTIC_HOT_WATER:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "Thermostat");
      break;
    case SUPLA_CHANNELFNC_MOTION_SENSOR:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "Motion sensor");
      break;
    case SUPLA_CHANNELFNC_BINARY_SENSOR:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "Binary sensor");
      break;
    case SUPLA_CHANNELFNC_FLOOD_SENSOR:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "Flood sensor");
      break;
    case SUPLA_CHANNELFNC_SMOKE_SENSOR:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "Smoke sensor");
      break;
    case SUPLA_CHANNELFNC_CARBON_MONOXIDE_SENSOR:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE,
               "Carbon monoxide sensor");
      break;
    case SUPLA_CHANNELFNC_GAS_SENSOR:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE, "Gas sensor");
      break;
    case SUPLA_CHANNELFNC_CONTAINER_LEVEL_SENSOR:
      snprintf(caption_out, SUPLA_CHANNEL_CAPTION_MAXSIZE,
               "Container level sensor");
      break;
    default:
      caption_out[0] = 0;
      break;
  }
}

void supla_mqtt_channel_message_provider::ha_json_set_name(
    cJSON *root, const char *name_if_empty, const char *name_second_segment) {
  char caption[SUPLA_CHANNEL_CAPTION_MAXSIZE];
  get_not_empty_caption(row->channel_func, row->channel_caption, name_if_empty,
                        caption);
  if (name_second_segment && name_second_segment[0] != 0) {
    char *copy = strndup(caption, SUPLA_CHANNEL_CAPTION_MAXSIZE);
    if (copy) {
      snprintf(caption, SUPLA_CHANNEL_CAPTION_MAXSIZE, "%s (%s)", copy,
               name_second_segment);
      free(copy);
    }
  }
  cJSON_AddStringToObject(root, "name", caption);
}

void supla_mqtt_channel_message_provider::ha_json_set_uniq_id(cJSON *root,
                                                              int sub_id,
                                                              bool set_sub_id) {
  char uniq_id[50];
  if (set_sub_id) {
    snprintf(uniq_id, sizeof(uniq_id), "supla_%i_%i", row->channel_id, sub_id);
  } else {
    snprintf(uniq_id, sizeof(uniq_id), "supla_%i", row->channel_id);
  }

  cJSON_AddStringToObject(root, "uniq_id", uniq_id);
}

void supla_mqtt_channel_message_provider::ha_json_set_topic_base(
    cJSON *root, const char *topic_prefix) {
  char *topic_name = NULL;

  create_message(topic_prefix, row->user_suid, &topic_name, NULL, NULL, NULL,
                 false, "devices/%i/channels/%i", row->device_id,
                 row->channel_id);

  if (topic_name) {
    cJSON_AddStringToObject(root, "~", topic_name);
    free(topic_name);
  }
}

void supla_mqtt_channel_message_provider::ha_json_set_short_topic(
    cJSON *root, const char *param_name, const char *topic_suffix) {
  char *topic_name = NULL;

  const char fmt[] = "~/%s";

  int len = snprintf(NULL, 0, fmt, topic_suffix);

  if (len) {
    len++;
    topic_name = (char *)malloc(len);
    if (topic_name) {
      snprintf(topic_name, len, fmt, topic_suffix);
      cJSON_AddStringToObject(root, param_name, topic_name);
      free(topic_name);
    }
  }
}

void supla_mqtt_channel_message_provider::ha_json_set_full_topic(
    int device_id, int channel_id, cJSON *root, const char *param_name,
    const char *topic_prefix, const char *topic_suffix) {
  char *topic_name = NULL;

  create_message(topic_prefix, row->user_suid, &topic_name, NULL, NULL, NULL,
                 false, "devices/%i/channels/%i/%s", device_id, channel_id,
                 topic_suffix);

  if (topic_name) {
    cJSON_AddStringToObject(root, param_name, topic_name);
    free(topic_name);
  }
}

void supla_mqtt_channel_message_provider::ha_json_set_full_topic(
    cJSON *root, const char *param_name, const char *topic_prefix,
    const char *topic_suffix) {
  ha_json_set_full_topic(row->device_id, row->channel_id, root, param_name,
                         topic_prefix, topic_suffix);
}

void supla_mqtt_channel_message_provider::ha_json_set_qos(cJSON *root,
                                                          int qos) {
  cJSON_AddNumberToObject(root, "qos", qos);
}

void supla_mqtt_channel_message_provider::ha_json_set_retain(cJSON *root,
                                                             bool retain) {
  cJSON_AddBoolToObject(root, "ret", retain);
}

void supla_mqtt_channel_message_provider::ha_json_set_optimistic(
    cJSON *root, bool optimistic) {
  cJSON_AddBoolToObject(root, "opt", optimistic);
}

void supla_mqtt_channel_message_provider::ha_json_set_string_param(
    cJSON *root, const char *param_name, const char *value) {
  cJSON_AddStringToObject(root, param_name, value);
}

void supla_mqtt_channel_message_provider::ha_json_set_int_param(
    cJSON *root, const char *param_name, int value) {
  cJSON_AddNumberToObject(root, param_name, value);
}

void supla_mqtt_channel_message_provider::ha_json_set_null_param(
    cJSON *root, const char *param_name) {
  cJSON_AddNullToObject(root, param_name);
}

void supla_mqtt_channel_message_provider::ha_json_set_availability(
    cJSON *root, const char *topic_prefix, const char *avil,
    const char *notavil) {
  cJSON *avty = cJSON_CreateObject();
  if (avty) {
    ha_json_set_full_topic(avty, "topic", topic_prefix, "state/connected");

    if (avil) {
      cJSON_AddStringToObject(avty, "payload_available", avil);
    }

    if (notavil) {
      cJSON_AddStringToObject(avty, "payload_not_available", notavil);
    }

    cJSON_AddItemToObject(root, "avty", avty);
  }
}

void supla_mqtt_channel_message_provider::ha_json_set_device_info(
    cJSON *root, unsigned int sub_device_id) {
  cJSON *device = cJSON_AddObjectToObject(root, "device");
  if (!device) {
    return;
  }

  char id[30];
  snprintf(id, sizeof(id), "supla-iodevice-%i", row->device_id);

  if (sub_device_id) {
    const string subdevice_id =
        string(id) + "-subdevice-" + std::to_string(sub_device_id);
    const string name = row->sub_device_name[0] ? row->sub_device_name
        : string(row->device_name) + " - Subdevice " +
              std::to_string(sub_device_id);

    cJSON_AddStringToObject(device, "ids", subdevice_id.c_str());
    cJSON_AddStringToObject(device, "via_device", id);
    cJSON_AddStringToObject(device, "name", name.c_str());
    return;
  }

  char mfr_name[20];
  get_mfr_name(row->device_mfr_id, mfr_name, sizeof(mfr_name));
  cJSON_AddStringToObject(device, "ids", id);
  cJSON_AddStringToObject(device, "mf", mfr_name);
  cJSON_AddStringToObject(device, "name", row->device_name);
  cJSON_AddStringToObject(device, "sw", row->device_softver);
}

cJSON *supla_mqtt_channel_message_provider::ha_json_create_root(
    const char *topic_prefix, const char *name_if_empty,
    const char *name_second_segment, bool avil_topic, int sub_id,
    bool set_sub_id) {
  cJSON *root = cJSON_CreateObject();
  if (!root) {
    return NULL;
  }

  if (avil_topic) {
    ha_json_set_availability(root, topic_prefix, "true", "false");
  }
  ha_json_set_topic_base(root, topic_prefix);
  ha_json_set_device_info(root, row->sub_device_id);
  ha_json_set_name(root, name_if_empty, name_second_segment);
  ha_json_set_uniq_id(root, sub_id, set_sub_id);
  ha_json_set_qos(root);

  return root;
}

bool supla_mqtt_channel_message_provider::is_control_function(int function) {
  switch (function) {
    case SUPLA_CHANNELFNC_POWERSWITCH:
    case SUPLA_CHANNELFNC_LIGHTSWITCH:
    case SUPLA_CHANNELFNC_STAIRCASETIMER:
    case SUPLA_CHANNELFNC_CONTROLLINGTHEGATE:
    case SUPLA_CHANNELFNC_CONTROLLINGTHEGARAGEDOOR:
    case SUPLA_CHANNELFNC_CONTROLLINGTHEDOORLOCK:
    case SUPLA_CHANNELFNC_CONTROLLINGTHEGATEWAYLOCK:
    case SUPLA_CHANNELFNC_CONTROLLINGTHEROLLERSHUTTER:
    case SUPLA_CHANNELFNC_CONTROLLINGTHEROOFWINDOW:
    case SUPLA_CHANNELFNC_CONTROLLINGTHEFACADEBLIND:
    case SUPLA_CHANNELFNC_DIMMER:
    case SUPLA_CHANNELFNC_RGBLIGHTING:
    case SUPLA_CHANNELFNC_DIMMERANDRGBLIGHTING:
    case SUPLA_CHANNELFNC_HVAC_THERMOSTAT:
    case SUPLA_CHANNELFNC_HVAC_THERMOSTAT_HEAT_COOL:
    case SUPLA_CHANNELFNC_HVAC_THERMOSTAT_DIFFERENTIAL:
    case SUPLA_CHANNELFNC_HVAC_DOMESTIC_HOT_WATER:
    case SUPLA_CHANNELFNC_THERMOSTAT_HEATPOL_HOMEPLUS:
    case SUPLA_CHANNELFNC_VALVE_OPENCLOSE:
      return true;
    default:
      return false;
  }
}

supla_channel_availability_status
supla_mqtt_channel_message_provider::get_channel_availability_status() {
  supla_channel_property_getter getter;
  return getter.get_channel_availability_status(
      row->user_id, row->device_id, row->channel_id);
}

bool supla_mqtt_channel_message_provider::ha_get_message(
    cJSON *root, const char *component, int sub_id, bool set_sub_id,
    char **topic_name, void **message, size_t *message_size,
    const char *custom_object_id) {
  // Keep measurements and diagnostics, including extra HVAC sensor entities.
  const char *category = cJSON_GetStringValue(
      cJSON_GetObjectItem(root, "entity_category"));
  if (message && is_control_function(row->channel_func) &&
      strcmp(component, "sensor") != 0 &&
      strcmp(component, "binary_sensor") != 0 &&
      (!category || strcmp(category, "diagnostic") != 0) &&
      get_channel_availability_status().is_online_but_not_available()) {
    *message = nullptr;
    if (message_size) {
      *message_size = 0;
    }
    message = nullptr;
    message_size = nullptr;
  }
  if (message) {
    *message = cJSON_PrintUnformatted(root);

    if (*message == NULL) {
      return false;
    }

    if (message_size) {
      *message_size = strnlen((const char *)*message, MQTT_MAX_MESSAGE_SIZE);
    }
  }

  cJSON_Delete(root);

  char object_id[50];
  if (custom_object_id) {
    snprintf(object_id, sizeof(object_id), "%s", custom_object_id);
  } else if (set_sub_id) {
    snprintf(object_id, sizeof(object_id), "%i_%i", row->channel_id, sub_id);
  } else {
    snprintf(object_id, sizeof(object_id), "%i", row->channel_id);
  }

  const char fmt[] = "homeassistant/%s/%s/%s/config";
  int len = snprintf(NULL, 0, fmt, component, row->user_suid, object_id);

  if (len) {
    len++;
    *topic_name = (char *)malloc(len);
    if (*topic_name) {
      snprintf(*topic_name, len, fmt, component, row->user_suid, object_id);
      return true;
    }
  }

  if (message && *message) {
    free(*message);
    message = NULL;
  }

  if (message_size) {
    *message_size = 0;
  }

  return false;
}

bool supla_mqtt_channel_message_provider::ha_light_or_powerswitch(
    bool light, const char *topic_prefix, char **topic_name, void **message,
    size_t *message_size) {
  // https://www.home-assistant.io/integrations/switch.mqtt

  cJSON *root = ha_json_create_root(topic_prefix);
  if (!root) {
    return false;
  }

  ha_json_set_retain(root);
  ha_json_set_optimistic(root);

  ha_json_set_short_topic(root, "stat_t", "state/on");
  ha_json_set_short_topic(root, "cmd_t", "set/on");
  if (!light) {
    ha_json_set_string_param(root, "stat_on", "true");
    ha_json_set_string_param(root, "stat_off", "false");
  }
  ha_json_set_string_param(root, "pl_on", "true");
  ha_json_set_string_param(root, "pl_off", "false");

  return ha_get_message(root, light ? "light" : "switch", 0, false, topic_name,
                        message, message_size);
}

void supla_mqtt_channel_message_provider::ha_json_set_brightness(
    cJSON *root, const char *bri_cmd_t, const char *bti_stat_t) {
  ha_json_set_short_topic(root, "cmd_t", "execute_action");
  ha_json_set_string_param(root, "pl_on", "TURN_ON");
  ha_json_set_string_param(root, "pl_off", "TURN_OFF");

  ha_json_set_short_topic(root, "stat_t", "state/on");
  ha_json_set_string_param(
      root, "stat_val_tpl",
      "{% if value == \"true\" %}TURN_ON{% else %}TURN_OFF{% endif %}");

  // With "last", there were problems with RGB. Changed to "first".
  ha_json_set_string_param(root, "on_cmd_type", "first");

  ha_json_set_short_topic(root, "bri_cmd_t", bri_cmd_t);
  ha_json_set_int_param(root, "bri_scl", 100);
  ha_json_set_short_topic(root, "bri_stat_t", bti_stat_t);
}

bool supla_mqtt_channel_message_provider::ha_dimmer(int sub_id, bool set_sub_id,
                                                    const char *topic_prefix,
                                                    char **topic_name,
                                                    void **message,
                                                    size_t *message_size) {
  // https://www.home-assistant.io/integrations/light.mqtt
  cJSON *root = ha_json_create_root(topic_prefix, "Dimmer", NULL, true, sub_id,
                                    set_sub_id);
  if (!root) {
    return false;
  }

  ha_json_set_brightness(root, "set/brightness", "state/brightness");

  return ha_get_message(root, "light", sub_id, set_sub_id, topic_name, message,
                        message_size);
}

bool supla_mqtt_channel_message_provider::ha_rgb(int sub_id, bool set_sub_id,
                                                 const char *topic_prefix,
                                                 char **topic_name,
                                                 void **message,
                                                 size_t *message_size) {
  // https://www.home-assistant.io/integrations/light.mqtt
  cJSON *root = ha_json_create_root(topic_prefix, "RGB Lighting", NULL, true,
                                    sub_id, set_sub_id);
  if (!root) {
    return false;
  }

  ha_json_set_brightness(root, "set/color_brightness",
                         "state/color_brightness");
  ha_json_set_short_topic(root, "rgb_stat_t", "state/normalized_rgb");
  ha_json_set_short_topic(root, "rgb_cmd_t", "set/color");

  return ha_get_message(root, "light", sub_id, set_sub_id, topic_name, message,
                        message_size);
}

bool supla_mqtt_channel_message_provider::ha_binary_sensor(
    const char *device_class, const char *topic_prefix, char **topic_name,
    void **message, size_t *message_size, bool invert) {
  // https://www.home-assistant.io/integrations/binary_sensor

  cJSON *root = ha_json_create_root(topic_prefix);
  if (!root) {
    return false;
  }

  ha_json_set_short_topic(root, "stat_t", "state/hi");

  if (invert) {
    ha_json_set_string_param(root, "pl_on", "true");
    ha_json_set_string_param(root, "pl_off", "false");
  } else {
    ha_json_set_string_param(root, "pl_on", "false");
    ha_json_set_string_param(root, "pl_off", "true");
  }

  if (device_class) {
    ha_json_set_string_param(root, "device_class", device_class);
  }

  return ha_get_message(root, "binary_sensor", 0, false, topic_name, message,
                        message_size);
}

bool supla_mqtt_channel_message_provider::ha_sensor(
    const char *unit, int precision, int sub_id, bool set_sub_id,
    const char *state_topic, const char *name_if_empty,
    const char *name_second_segment, const char *value_tmpl,
    const char *device_class, ha_state_class_e state_class,
    const char *topic_prefix, char **topic_name, void **message,
    size_t *message_size) {
  // https://www.home-assistant.io/integrations/sensor.mqtt

  cJSON *root =
      ha_json_create_root(topic_prefix, name_if_empty, name_second_segment,
                          true, sub_id, set_sub_id);
  if (!root) {
    return false;
  }

  ha_json_set_string_param(root, "unit_of_meas",
                           !unit || unit[0] == 0 ? "" : unit);
  ha_json_set_short_topic(root, "stat_t", state_topic);

  if (value_tmpl) {
    ha_json_set_string_param(root, "val_tpl", value_tmpl);
  } else {
    char tpl[50];
    snprintf(tpl, sizeof(tpl), "{{ value | round(%i,default=None) }}",
             precision);

    ha_json_set_string_param(root, "val_tpl", tpl);
  }

  if (device_class) {
    ha_json_set_string_param(root, "dev_cla", device_class);
  }

  string state_class_str;
  switch (state_class) {
    case state_cls_total:
      state_class_str = "total";
      break;
    case state_cls_total_increasing:
      state_class_str = "total_increasing";
      break;
    case state_cls_measurement:
      state_class_str = "measurement";
      break;
  }

  ha_json_set_string_param(root, "state_class", state_class_str.c_str());

  return ha_get_message(root, "sensor", sub_id, set_sub_id, topic_name, message,
                        message_size);
}

bool supla_mqtt_channel_message_provider::ha_sensor_temperature(
    int sub_id, bool set_sub_id, const char *topic_prefix, char **topic_name,
    void **message, size_t *message_size) {
  return ha_sensor("Â°C", 1, sub_id, set_sub_id, "state/temperature",
                   "Temperature", NULL, NULL, "temperature",
                   state_cls_measurement, topic_prefix, topic_name, message,
                   message_size);
}

bool supla_mqtt_channel_message_provider::ha_sensor_humidity(
    int sub_id, bool set_sub_id, const char *topic_prefix, char **topic_name,
    void **message, size_t *message_size) {
  return ha_sensor("%", 1, sub_id, set_sub_id, "state/humidity", "Humidity",
                   NULL, NULL, NULL, state_cls_measurement, topic_prefix,
                   topic_name, message, message_size);
}

bool supla_mqtt_channel_message_provider::ha_gate(const char *topic_prefix,
                                                  char **topic_name,
                                                  void **message,
                                                  size_t *message_size,
                                                  const char *device_class) {
  cJSON *root = ha_json_create_root(topic_prefix, NULL, NULL, false);
  if (!root) {
    return false;
  }

  ha_json_set_retain(root);
  ha_json_set_optimistic(root);

  ha_json_set_short_topic(root, "cmd_t", "execute_action");
  ha_json_set_string_param(root, "dev_cla", device_class);
  ha_json_set_string_param(root, "pl_open", "OPEN");
  ha_json_set_null_param(root, "pl_stop");
  ha_json_set_string_param(root, "pl_cls", "CLOSE");

  ha_json_set_short_topic(root, "state_topic", "state/hi");
  ha_json_set_string_param(root, "state_open", "false");
  ha_json_set_string_param(root, "state_closed", "true");

  ha_json_set_short_topic(root, "avty_t", "state/connected");
  ha_json_set_string_param(root, "pl_avail", "true");
  ha_json_set_string_param(root, "pl_not_avail", "false");

  return ha_get_message(root, "cover", 0, false, topic_name, message,
                        message_size);
}

bool supla_mqtt_channel_message_provider::ha_door(const char *topic_prefix,
                                                  char **topic_name,
                                                  void **message,
                                                  size_t *message_size) {
  cJSON *root = ha_json_create_root(topic_prefix, NULL, NULL, false);
  if (!root) {
    return false;
  }

  ha_json_set_retain(root);
  ha_json_set_optimistic(root);

  ha_json_set_short_topic(root, "cmd_t", "execute_action");
  ha_json_set_string_param(root, "dev_cla", "door");
  ha_json_set_string_param(root, "pl_open", "OPEN");
  ha_json_set_null_param(root, "pl_stop");
  ha_json_set_null_param(root, "pl_cls");

  ha_json_set_short_topic(root, "state_topic", "state/hi");
  ha_json_set_string_param(root, "state_open", "false");
  ha_json_set_string_param(root, "state_closed", "true");

  ha_json_set_short_topic(root, "avty_t", "state/connected");
  ha_json_set_string_param(root, "pl_avail", "true");
  ha_json_set_string_param(root, "pl_not_avail", "false");

  return ha_get_message(root, "cover", 0, false, topic_name, message,
                        message_size);
}

bool supla_mqtt_channel_message_provider::ha_button(const char *topic_prefix,
                                                    char **topic_name,
                                                    void **message,
                                                    size_t *message_size,
                                                    const char *btn_name) {
  cJSON *root = ha_json_create_root(topic_prefix, NULL, NULL, false);
  if (!root) {
    return false;
  }

  ha_json_set_retain(root);
  ha_json_set_optimistic(root);

  ha_json_set_short_topic(root, "cmd_t", "execute_action");
  ha_json_set_string_param(root, "pl_prs", "OPEN_CLOSE");
  ha_json_set_string_param(root, "name", btn_name);

  ha_json_set_short_topic(root, "avty_t", "state/connected");
  ha_json_set_string_param(root, "pl_avail", "true");
  ha_json_set_string_param(root, "pl_not_avail", "false");

  return ha_get_message(root, "button", 0, false, topic_name, message,
                        message_size);
}

bool supla_mqtt_channel_message_provider::ha_cover(const char *topic_prefix,
                                                   char **topic_name,
                                                   void **message,
                                                   size_t *message_size,
                                                   bool tilting) {
  // https://www.home-assistant.io/integrations/cover.mqtt

  cJSON *root = ha_json_create_root(topic_prefix, NULL, NULL, false);
  if (!root) {
    return false;
  }

  ha_json_set_retain(root);
  ha_json_set_optimistic(root);

  ha_json_set_short_topic(root, "cmd_t", "execute_action");
  ha_json_set_string_param(root, "dev_cla", "shutter");
  ha_json_set_string_param(root, "pl_open", "REVEAL");
  ha_json_set_string_param(root, "pl_cls", "SHUT");
  ha_json_set_string_param(root, "pl_stop", "STOP");

  ha_json_set_short_topic(root, "set_pos_t", "set/closing_percentage");
  ha_json_set_short_topic(root, "pos_t", "state/shut");
  ha_json_set_int_param(root, "pos_open", 0);
  ha_json_set_int_param(root, "pos_clsd", 100);

  ha_json_set_short_topic(root, "avty_t", "state/connected");
  ha_json_set_string_param(root, "pl_avail", "true");
  ha_json_set_string_param(root, "pl_not_avail", "false");

  ha_json_set_string_param(
      root, "pos_tpl",
      "{% if int(value, default=0) <= 0 %}0{% elif value | int > 100 "
      "%}100{% else %}{{value | int}}{% endif %}");

  if (tilting) {
    ha_json_set_short_topic(root, "tilt_cmd_t", "set/tilt");
    ha_json_set_short_topic(root, "tilt_status_t", "state/tilt");

    ha_json_set_int_param(root, "tilt_min", 100);
    ha_json_set_int_param(root, "tilt_max", 0);

    ha_json_set_int_param(root, "tilt_opnd_val", 0);
    ha_json_set_int_param(root, "tilt_clsd_val", 100);

    ha_json_set_string_param(
        root, "tilt_status_tpl",
        "{% if int(value, default=0) <= 0 %}0{% elif value | int > 100 "
        "%}100{% else %}{{value | int}}{% endif %}");
  }

  return ha_get_message(root, "cover", 0, false, topic_name, message,
                        message_size);
}

bool supla_mqtt_channel_message_provider::ha_impulse_counter(
    unsigned short index, const char *topic_prefix, char **topic_name,
    void **message, size_t *message_size, int func) {
  bool result = false;
  if (index <= 1) {
    TDS_ImpulseCounter_Value v;
    memset(&v, 0, sizeof(TDS_ImpulseCounter_Value));

    supla_channel_ic_extended_value *icv = new supla_channel_ic_extended_value(
        row->channel_func, &v, &row->json_config);

    if (icv == NULL) {
      return false;
    }

    switch (index) {
      case 0: {
        char *device_class = NULL;
        char energy[] = "energy";
        char gas[] = "gas";
        char water[] = "water";

        if (func == SUPLA_CHANNELFNC_IC_ELECTRICITY_METER &&
            (icv->get_custom_unit() == "kWh" ||
             icv->get_custom_unit() == "Wh" ||
             icv->get_custom_unit() == "MWh" ||
             icv->get_custom_unit() == "MJ" ||
             icv->get_custom_unit() == "GJ")) {
          device_class = energy;
        } else if (func == SUPLA_CHANNELFNC_IC_GAS_METER &&
                   (icv->get_custom_unit() == "mÂł" ||
                    icv->get_custom_unit() == "m3" ||
                    icv->get_custom_unit() == "ftÂł" ||
                    icv->get_custom_unit() == "ft3" ||
                    icv->get_custom_unit() == "CCF")) {
          device_class = gas;
        } else if (func == SUPLA_CHANNELFNC_IC_WATER_METER &&
                   (icv->get_custom_unit() == "mÂł" ||
                    icv->get_custom_unit() == "m3" ||
                    icv->get_custom_unit() == "ftÂł" ||
                    icv->get_custom_unit() == "ft3" ||
                    icv->get_custom_unit() == "CCF" ||
                    icv->get_custom_unit() == "L" ||
                    icv->get_custom_unit() == "gal")) {
          device_class = water;
        }

        string custom_unit = icv->get_custom_unit();
        if (custom_unit == "m3") {
          custom_unit = "mÂł";
        }

        result = ha_sensor(custom_unit.c_str(), 3, 0, true,
                           "state/calculated_value", NULL, "Value", NULL,
                           device_class, state_cls_total_increasing,
                           topic_prefix, topic_name, message, message_size);
      } break;
      case 1:
        result = ha_sensor(icv->get_currency().c_str(), 2, 1, true,
                           "state/total_cost", NULL, "Total cost", NULL,
                           "monetary", state_cls_total, topic_prefix,
                           topic_name, message, message_size);
        break;
    }

    delete icv;
  }

  return result;
}

bool supla_mqtt_channel_message_provider::ha_phase_sensor(
    unsigned short index, unsigned short phase, const char *unit, int precision,
    const char *state_topic, const char *name_second_segment,
    const char *value_tmpl, const char *device_class,
    ha_state_class_e state_class, const char *topic_prefix, char **topic_name,
    void **message, size_t *message_size) {
  int st_len = snprintf(NULL, 0, state_topic, phase);
  if (st_len == 0) {
    return false;
  }

  st_len++;

  int nss_len = snprintf(NULL, 0, name_second_segment, phase);
  if (nss_len == 0) {
    return false;
  }

  nss_len++;

  char *_state_topic = (char *)malloc(st_len);
  if (_state_topic == NULL) {
    return false;
  }

  char *_name_second_segment = (char *)malloc(nss_len);
  if (_name_second_segment == NULL) {
    free(_state_topic);
    return false;
  }

  snprintf(_state_topic, st_len, state_topic, phase);
  snprintf(_name_second_segment, nss_len, name_second_segment, phase);

  bool result =
      ha_sensor(unit, precision, index, true, _state_topic, NULL,
                _name_second_segment, value_tmpl, device_class, state_class,
                topic_prefix, topic_name, message, message_size);

  free(_state_topic);
  free(_name_second_segment);

  return result;
}

bool supla_mqtt_channel_message_provider::ha_electricity_meter(
    unsigned short index, const char *topic_prefix, char **topic_name,
    void **message, size_t *message_size) {
  if (index >= 6 &&
      (row->channel_flags & SUPLA_CHANNEL_FLAG_PHASE1_UNSUPPORTED)) {
    index += 12;
  }

  if (index >= 18 &&
      (row->channel_flags & SUPLA_CHANNEL_FLAG_PHASE2_UNSUPPORTED)) {
    index += 12;
  }

  if (index >= 30 &&
      (row->channel_flags & SUPLA_CHANNEL_FLAG_PHASE3_UNSUPPORTED)) {
    index += 12;
  }

  short phase = (index - 6) / 12 + 1;

  switch (index) {
    case 0:
    case 1: {
      bool result = false;
      supla_channel_billing_value bil;

      switch (index) {
        case 0:
          result = ha_sensor(bil.get_currency(row->channel_text_param1).c_str(),
                             2, index, true, "state/total_cost", NULL,
                             "Total cost", NULL, "monetary", state_cls_total,
                             topic_prefix, topic_name, message, message_size);
          break;
        case 1:
          result = ha_sensor(bil.get_currency(row->channel_text_param1).c_str(),
                             2, index, true, "state/total_cost_balanced", NULL,
                             "Total cost - balanced", NULL, "monetary",
                             state_cls_total, topic_prefix, topic_name, message,
                             message_size);
          break;
      }

      return result;
    }
    case 2:
      return ha_sensor("kWh", 5, index, true,
                       "state/total_forward_active_energy", NULL,
                       "Total forward active energy", NULL, "energy",
                       state_cls_total_increasing, topic_prefix, topic_name,
                       message, message_size);
    case 3:
      return ha_sensor("kWh", 5, index, true,
                       "state/total_reverse_active_energy", NULL,
                       "Total reverse active energy", NULL, "energy",
                       state_cls_total_increasing, topic_prefix, topic_name,
                       message, message_size);
    case 4:
      return ha_sensor("kWh", 5, index, true,
                       "state/total_forward_active_energy_balanced", NULL,
                       "Total forward active energy - balanced", NULL, "energy",
                       state_cls_total_increasing, topic_prefix, topic_name,
                       message, message_size);
    case 5:
      return ha_sensor("kWh", 5, index, true,
                       "state/total_reverse_active_energy_balanced", NULL,
                       "Total reverse active energy - balanced", NULL, "energy",
                       state_cls_total_increasing, topic_prefix, topic_name,
                       message, message_size);

    case 6:
    case 18:
    case 30:
      return ha_phase_sensor(index, phase, "kWh", 5,
                             "state/phases/%i/total_forward_active_energy",
                             "Total forward active energy - Phase %i", NULL,
                             "energy", state_cls_total_increasing, topic_prefix,
                             topic_name, message, message_size);

    case 7:
    case 19:
    case 31:
      return ha_phase_sensor(index, phase, "kWh", 5,
                             "state/phases/%i/total_reverse_active_energy",
                             "Total reverse active energy - Phase %i", NULL,
                             "energy", state_cls_total_increasing, topic_prefix,
                             topic_name, message, message_size);

    case 8:
    case 20:
    case 32:
      return ha_phase_sensor(index, phase, "kvarh", 5,
                             "state/phases/%i/total_forward_reactive_energy",
                             "Total forward reactive energy - Phase %i", NULL,
                             NULL, state_cls_total_increasing, topic_prefix,
                             topic_name, message, message_size);

    case 9:
    case 21:
    case 33:
      return ha_phase_sensor(index, phase, "kvarh", 5,
                             "state/phases/%i/total_reverse_reactive_energy",
                             "Total reverse reactive energy - Phase %i", NULL,
                             NULL, state_cls_total_increasing, topic_prefix,
                             topic_name, message, message_size);

    case 10:
    case 22:
    case 34:
      return ha_phase_sensor(index, phase, "Hz", 2, "state/phases/%i/frequency",
                             "Frequency - Phase %i", NULL, NULL,
                             state_cls_measurement, topic_prefix, topic_name,
                             message, message_size);

    case 11:
    case 23:
    case 35:
      return ha_phase_sensor(index, phase, "V", 2, "state/phases/%i/voltage",
                             "Voltage - Phase %i", NULL, "voltage",
                             state_cls_measurement, topic_prefix, topic_name,
                             message, message_size);

    case 12:
    case 24:
    case 36:
      return ha_phase_sensor(index, phase, "A", 3, "state/phases/%i/current",
                             "Current - Phase %i", NULL, "current",
                             state_cls_measurement, topic_prefix, topic_name,
                             message, message_size);

    case 13:
    case 25:
    case 37:
      return ha_phase_sensor(
          index, phase, "W", 5, "state/phases/%i/power_active",
          "Power active - Phase %i", NULL, "power", state_cls_measurement,
          topic_prefix, topic_name, message, message_size);

    case 14:
    case 26:
    case 38:
      return ha_phase_sensor(
          index, phase, "var", 5, "state/phases/%i/power_reactive",
          "Power reactive - Phase %i", NULL, NULL, state_cls_measurement,
          topic_prefix, topic_name, message, message_size);

    case 15:
    case 27:
    case 39:
      return ha_phase_sensor(
          index, phase, "VA", 5, "state/phases/%i/power_apparent",
          "Power apparent - Phase %i", NULL, NULL, state_cls_measurement,
          topic_prefix, topic_name, message, message_size);

    case 16:
    case 28:
    case 40:
      return ha_phase_sensor(
          index, phase, "%", 3, "state/phases/%i/power_factor",
          "Power factor - Phase %i",
          "{% if float(value, default=None) == None %}None{% else "
          "%}{{float(value) * 100.0 | round(5)}}{% endif %}",
          "power_factor", state_cls_measurement, topic_prefix, topic_name,
          message, message_size);

    case 17:
    case 29:
    case 41:
      return ha_phase_sensor(
          index, phase, "Â°", 1, "state/phases/%i/phase_angle",
          "Phase angle - Phase %i", NULL, NULL, state_cls_measurement,
          topic_prefix, topic_name, message, message_size);
  }

  return false;
}

bool supla_mqtt_channel_message_provider::ha_device_trigger(
    unsigned short index, const char *topic_prefix, char **topic_name,
    void **message, size_t *message_size, unsigned int cap) {
  // https://www.home-assistant.io/integrations/device_trigger.mqtt/

  cJSON *root =
      ha_json_create_root(topic_prefix, NULL, NULL, false, index, true);
  if (!root) {
    return false;
  }

  char component[] = "device_automation";

  if (!cap) {
    if (message_size) {
      *message_size = 0;
    }
    return ha_get_message(root, component, index, true, topic_name, NULL, NULL);
  }

  char topic[15] = {};
  char actiontopic[30] = {};
  char type[30] = {};
  char subtype[20] = {};

  // Also note that the combination of type and subtype should be unique for a
  // device.

  snprintf(subtype, sizeof(subtype), "button_%i", row->channel_number + 1);

  switch (cap) {
    case SUPLA_ACTION_CAP_TURN_ON:
      snprintf(topic, sizeof(topic), "turn_on");
      break;
    case SUPLA_ACTION_CAP_TURN_OFF:
      snprintf(topic, sizeof(topic), "turn_off");
      break;
    case SUPLA_ACTION_CAP_TOGGLE_x1:
      snprintf(topic, sizeof(topic), "toggle_x1");
      break;
    case SUPLA_ACTION_CAP_TOGGLE_x2:
      snprintf(topic, sizeof(topic), "toggle_x2");
      break;
    case SUPLA_ACTION_CAP_TOGGLE_x3:
      snprintf(topic, sizeof(topic), "toggle_x3");
      break;
    case SUPLA_ACTION_CAP_TOGGLE_x4:
      snprintf(topic, sizeof(topic), "toggle_x4");
      break;
    case SUPLA_ACTION_CAP_TOGGLE_x5:
      snprintf(topic, sizeof(topic), "toggle_x5");
      break;
    case SUPLA_ACTION_CAP_HOLD:
      snprintf(topic, sizeof(topic), "hold");
      break;
    case SUPLA_ACTION_CAP_SHORT_PRESS_x1:
      snprintf(topic, sizeof(topic), "press_x1");
      break;
    case SUPLA_ACTION_CAP_SHORT_PRESS_x2:
      snprintf(topic, sizeof(topic), "press_x2");
      break;
    case SUPLA_ACTION_CAP_SHORT_PRESS_x3:
      snprintf(topic, sizeof(topic), "press_x3");
      break;
    case SUPLA_ACTION_CAP_SHORT_PRESS_x4:
      snprintf(topic, sizeof(topic), "press_x4");
      break;
    case SUPLA_ACTION_CAP_SHORT_PRESS_x5:
      snprintf(topic, sizeof(topic), "press_x5");
      break;
  }

  switch (cap) {
    case SUPLA_ACTION_CAP_TURN_ON:
      snprintf(type, sizeof(type), "button_turn_on");
      break;
    case SUPLA_ACTION_CAP_TURN_OFF:
      snprintf(type, sizeof(type), "button_turn_off");
      break;
    case SUPLA_ACTION_CAP_TOGGLE_x1:
    case SUPLA_ACTION_CAP_SHORT_PRESS_x1:
      snprintf(type, sizeof(type), "button_short_press");
      break;
    case SUPLA_ACTION_CAP_TOGGLE_x2:
    case SUPLA_ACTION_CAP_SHORT_PRESS_x2:
      snprintf(type, sizeof(type), "button_double_press");
      break;
    case SUPLA_ACTION_CAP_TOGGLE_x3:
    case SUPLA_ACTION_CAP_SHORT_PRESS_x3:
      snprintf(type, sizeof(type), "button_triple_press");
      break;
    case SUPLA_ACTION_CAP_TOGGLE_x4:
    case SUPLA_ACTION_CAP_SHORT_PRESS_x4:
      snprintf(type, sizeof(type), "button_quadruple_press");
      break;
    case SUPLA_ACTION_CAP_TOGGLE_x5:
    case SUPLA_ACTION_CAP_SHORT_PRESS_x5:
      snprintf(type, sizeof(type), "button_quintuple_press");
      break;
    case SUPLA_ACTION_CAP_HOLD:
      snprintf(type, sizeof(type), "button_long_press");
      break;
  }

  snprintf(actiontopic, sizeof(actiontopic), "action/%s", topic);

  ha_json_set_string_param(root, "atype", "trigger");
  ha_json_set_short_topic(root, "t", actiontopic);
  ha_json_set_string_param(root, "type", type);
  ha_json_set_string_param(root, "stype", subtype);
  ha_json_set_string_param(root, "pl", topic);

  return ha_get_message(root, component, index, true, topic_name, message,
                        message_size);
}

bool supla_mqtt_channel_message_provider::ha_action_trigger(
    unsigned short index, const char *topic_prefix, char **topic_name,
    void **message, size_t *message_size) {
  if (index > 12) {
    return false;
  }

  unsigned int cap = 0;

  action_trigger_config at_config(&row->json_config);
  unsigned int active = at_config.get_active_actions();

  switch (index) {
    case 0:
      cap = SUPLA_ACTION_CAP_TURN_ON;
      break;
    case 1:
      cap = SUPLA_ACTION_CAP_TURN_OFF;
      break;
    case 2:
      cap = (active & SUPLA_ACTION_CAP_TOGGLE_x1)
                ? SUPLA_ACTION_CAP_TOGGLE_x1
                : SUPLA_ACTION_CAP_SHORT_PRESS_x1;
      break;
    case 3:
      cap = (active & SUPLA_ACTION_CAP_TOGGLE_x2)
                ? SUPLA_ACTION_CAP_TOGGLE_x2
                : SUPLA_ACTION_CAP_SHORT_PRESS_x2;
      break;
    case 4:
      cap = (active & SUPLA_ACTION_CAP_TOGGLE_x3)
                ? SUPLA_ACTION_CAP_TOGGLE_x3
                : SUPLA_ACTION_CAP_SHORT_PRESS_x3;
      break;
    case 5:
      cap = (active & SUPLA_ACTION_CAP_TOGGLE_x4)
                ? SUPLA_ACTION_CAP_TOGGLE_x4
                : SUPLA_ACTION_CAP_SHORT_PRESS_x4;
      break;
    case 6:
      cap = (active & SUPLA_ACTION_CAP_TOGGLE_x5)
                ? SUPLA_ACTION_CAP_TOGGLE_x5
                : SUPLA_ACTION_CAP_SHORT_PRESS_x5;
      break;
    case 7:
      cap = SUPLA_ACTION_CAP_HOLD;
      break;
  }

  at_config.set_active_cap(cap);
  if (at_config.get_action_id() != ACTION_FORWARD_OUTSIDE) {
    cap = 0;
  }

  return ha_device_trigger(index, topic_prefix, topic_name, message,
                           message_size, cap);
}

bool supla_mqtt_channel_message_provider::ha_valve(const char *topic_prefix,
                                                   char **topic_name,
                                                   void **message,
                                                   size_t *message_size) {
  cJSON *root = ha_json_create_root(topic_prefix, NULL, NULL, false);
  if (!root) {
    return false;
  }

  ha_json_set_retain(root);
  ha_json_set_optimistic(root);

  ha_json_set_short_topic(root, "cmd_t", "execute_action");
  ha_json_set_short_topic(root, "stat_t", "state/closed");
  ha_json_set_string_param(root, "stat_open", "false");
  ha_json_set_string_param(root, "stat_clsd", "true");

  ha_json_set_short_topic(root, "avty_t", "state/connected");
  ha_json_set_string_param(root, "pl_avail", "true");
  ha_json_set_string_param(root, "pl_not_avail", "false");

  return ha_get_message(root, "valve", 0, false, topic_name, message,
                        message_size);
}

supla_channel_fragment
supla_mqtt_channel_message_provider::get_channel_fragment(int device_id,
                                                          int channel_id) {
  supla_channel_fragment result;
  supla_user *user = supla_user::find(row->user_id, false);
  if (user) {
    result = user->get_devices()->get_channel_fragment(channel_id);
  }
  return result;
}

bool supla_mqtt_channel_message_provider::ha_climate_thermostat(
    unsigned short index, const char *topic_prefix, char **topic_name,
    void **message, size_t *message_size) {
  const bool is_hvac = row->channel_type == SUPLA_CHANNELTYPE_HVAC;
  const bool has_battery_cover =
      is_hvac &&
      (row->channel_flags & SUPLA_CHANNEL_FLAG_BATTERY_COVER_AVAILABLE);
  if (has_battery_cover && index == 1) {
    const int battery_cover_problem_id = 2;
    cJSON *root = ha_json_create_root(topic_prefix, nullptr,
                                     "Battery cover problem", true,
                                     battery_cover_problem_id, true);
    if (!root) {
      return false;
    }

    ha_json_set_short_topic(root, "stat_t", "state/battery_cover_open");
    ha_json_set_string_param(root, "pl_on", "true");
    ha_json_set_string_param(root, "pl_off", "false");
    ha_json_set_string_param(root, "device_class", "problem");
    ha_json_set_string_param(root, "entity_category", "diagnostic");
    return ha_get_message(root, "binary_sensor", battery_cover_problem_id,
                          true, topic_name, message, message_size);
  }

  if (is_hvac && valve_opening_supported &&
      index == (has_battery_cover ? 2 : 1)) {
    const int percentage_id = 3;
    cJSON *root = ha_json_create_root(topic_prefix, nullptr, "Valve opening",
                                     true, percentage_id, true);
    if (!root) {
      return false;
    }

    ha_json_set_short_topic(root, "stat_t", "state/percentage");
    ha_json_set_string_param(root, "val_tpl",
                             "{{ value if value else 'None' }}");
    ha_json_set_string_param(root, "unit_of_meas", "%");
    ha_json_set_string_param(root, "entity_category", "diagnostic");
    return ha_get_message(root, "sensor", percentage_id, true, topic_name,
                          message, message_size);
  }

  if (index != 0) {
    return false;
  }
  cJSON *root = ha_json_create_root(topic_prefix, NULL, NULL, true);
  if (!root) {
    return false;
  }

  TChannelConfig_HVAC hvac_raw_cfg = {};

  if (row->channel_func != SUPLA_CHANNELFNC_THERMOSTAT_HEATPOL_HOMEPLUS) {
    hvac_config cfg(&row->json_config);
    cfg.get_config(&hvac_raw_cfg);
  }

  ha_json_set_retain(root);
  ha_json_set_optimistic(root);

  ha_json_set_short_topic(root, "act_t", "state/action");

  bool temperature_topic_is_set = false;
  bool humidity_topic_is_set = false;

  if (row->channel_func == SUPLA_CHANNELFNC_THERMOSTAT_HEATPOL_HOMEPLUS) {
    ha_json_set_short_topic(root, "curr_temp_t", "state/temperature");
    temperature_topic_is_set = true;
  } else {
    if (hvac_raw_cfg.MainThermometerChannelId != 0) {
      supla_channel_fragment f =
          get_channel_fragment(0, hvac_raw_cfg.MainThermometerChannelId);
      if (f.get_channel_id()) {
        switch (f.get_function()) {
          case SUPLA_CHANNELFNC_THERMOMETER:
          case SUPLA_CHANNELFNC_HUMIDITYANDTEMPERATURE:
            ha_json_set_full_topic(f.get_device_id(), f.get_channel_id(), root,
                                   "curr_temp_t", topic_prefix,
                                   "state/temperature");
            temperature_topic_is_set = true;
            break;
        }

        switch (f.get_function()) {
          case SUPLA_CHANNELFNC_HUMIDITY:
          case SUPLA_CHANNELFNC_HUMIDITYANDTEMPERATURE:
            ha_json_set_full_topic(f.get_device_id(), f.get_channel_id(), root,
                                   "current_humidity_topic", topic_prefix,
                                   "state/humidity");
            humidity_topic_is_set = true;
            break;
        }
      }
    }
  }

  if (!temperature_topic_is_set) {
    ha_json_set_string_param(root, "curr_temp_t", "None");
  }

  if (!humidity_topic_is_set) {
    ha_json_set_string_param(root, "current_humidity_topic", "None");
  }

  if (row->channel_func == SUPLA_CHANNELFNC_THERMOSTAT_HEATPOL_HOMEPLUS) {
    ha_json_set_string_param(root, "min_temp", "10");
    ha_json_set_string_param(root, "max_temp", "30");
  } else {
    char min_temp[30] = {};
    snprintf(min_temp, sizeof(min_temp), "%.2f",
             (hvac_raw_cfg.Temperatures.Index & TEMPERATURE_ROOM_MIN)
                 ? hvac_raw_cfg.Temperatures.Temperature[10] / 100.00
                 : 0);
    ha_json_set_string_param(root, "min_temp", min_temp);

    char max_temp[30] = {};
    snprintf(max_temp, sizeof(max_temp), "%.2f",
             (hvac_raw_cfg.Temperatures.Index & TEMPERATURE_ROOM_MAX)
                 ? hvac_raw_cfg.Temperatures.Temperature[11] / 100.00
                 : 0);
    ha_json_set_string_param(root, "max_temp", max_temp);
  }

  cJSON *modes = cJSON_CreateArray();

  cJSON_AddItemToArray(modes, cJSON_CreateString("off"));
  cJSON_AddItemToArray(modes, cJSON_CreateString("auto"));

  if (row->channel_func == SUPLA_CHANNELFNC_HVAC_THERMOSTAT_HEAT_COOL ||
      row->channel_func == SUPLA_CHANNELFNC_THERMOSTAT_HEATPOL_HOMEPLUS ||
      hvac_raw_cfg.Subfunction == SUPLA_HVAC_SUBFUNCTION_HEAT) {
    cJSON_AddItemToArray(modes, cJSON_CreateString("heat"));
  }

  if (row->channel_func == SUPLA_CHANNELFNC_HVAC_THERMOSTAT_HEAT_COOL ||
      hvac_raw_cfg.Subfunction == SUPLA_HVAC_SUBFUNCTION_COOL) {
    cJSON_AddItemToArray(modes, cJSON_CreateString("cool"));
  }

  if (row->channel_func == SUPLA_CHANNELFNC_HVAC_THERMOSTAT_HEAT_COOL) {
    cJSON_AddItemToArray(modes, cJSON_CreateString("heat_cool"));
  }

  cJSON_AddItemToObject(root, "modes", modes);

  ha_json_set_short_topic(root, "mode_stat_t", "state/mode");
  ha_json_set_short_topic(root, "mode_cmd_t", "execute_action");
  ha_json_set_short_topic(root, "power_command_topic", "execute_action");
  ha_json_set_string_param(root, "pl_on", "TURN_ON");
  ha_json_set_string_param(root, "pl_off", "TURN_OFF");
  ha_json_set_string_param(root, "temp_unit", "C");
  ha_json_set_string_param(root, "temp_step", "0.1");

  if (row->channel_func == SUPLA_CHANNELFNC_HVAC_THERMOSTAT_HEAT_COOL) {
    ha_json_set_short_topic(root, "temp_hi_cmd_t",
                            "set/temperature_setpoint_cool");
    ha_json_set_short_topic(root, "temp_hi_stat_t",
                            "state/temperature_setpoint_cool");
    ha_json_set_short_topic(root, "temp_lo_cmd_t",
                            "set/temperature_setpoint_heat");
    ha_json_set_short_topic(root, "temp_lo_stat_t",
                            "state/temperature_setpoint_heat");
  } else {
    ha_json_set_short_topic(root, "temp_cmd_t", "set/temperature_setpoint");
    ha_json_set_short_topic(root, "temp_stat_t", "state/temperature_setpoint");
  }

  return ha_get_message(root, "climate", 0, false, topic_name, message,
                        message_size);
}

bool supla_mqtt_channel_message_provider::ha_gpm(unsigned short index,
                                                 const char *topic_prefix,
                                                 char **topic_name,
                                                 void **message,
                                                 size_t *message_size) {
  if (index != 0) {
    return false;
  }

  general_purpose_measurement_config cfg(&row->json_config);

  string val_tmpl =
      "{% if float(value, default=None) == None or value == 'nan' %}None{% "
      "else %}{{";

  if (cfg.get_precision() > 0) {
    val_tmpl.append("value | round(");
    val_tmpl.append(std::to_string(cfg.get_precision()));
    val_tmpl.append(")");
  } else {
    val_tmpl.append("value | int");
  }

  val_tmpl.append("}}{% endif %}");

  return ha_sensor(cfg.get_unit().c_str(), 0, 0, false, "state/value", NULL,
                   NULL, val_tmpl.c_str(), NULL,
                   row->channel_func == SUPLA_CHANNELFNC_GENERAL_PURPOSE_METER
                       ? state_cls_total_increasing
                       : state_cls_measurement,
                   topic_prefix, topic_name, message, message_size);
}

bool supla_mqtt_channel_message_provider::get_home_assistant_cfgitem(
    unsigned short index, const char *topic_prefix, char **topic_name,
    void **message, size_t *message_size) {
  if (!row->device_enabled || row->channel_hidden || topic_name == NULL) {
    return false;
  }

  switch (row->channel_func) {
    case SUPLA_CHANNELFNC_ELECTRICITY_METER:
    case SUPLA_CHANNELFNC_IC_ELECTRICITY_METER:
    case SUPLA_CHANNELFNC_IC_GAS_METER:
    case SUPLA_CHANNELFNC_IC_WATER_METER:
    case SUPLA_CHANNELFNC_IC_HEAT_METER:
      break;
    case SUPLA_CHANNELFNC_DIMMERANDRGBLIGHTING:
    case SUPLA_CHANNELFNC_HUMIDITYANDTEMPERATURE:
      if (index > 1) {
        return false;
      }
      break;
    case SUPLA_CHANNELFNC_HVAC_THERMOSTAT:
    case SUPLA_CHANNELFNC_HVAC_THERMOSTAT_HEAT_COOL:
    case SUPLA_CHANNELFNC_HVAC_THERMOSTAT_DIFFERENTIAL:
    case SUPLA_CHANNELFNC_HVAC_DOMESTIC_HOT_WATER:
      if (index > 2) {
        return false;
      }
      break;
    case SUPLA_CHANNELFNC_ACTIONTRIGGER:
      if (index > 7) {
        return false;
      }
      break;
    case SUPLA_CHANNELFNC_CONTROLLINGTHEGATE:
    case SUPLA_CHANNELFNC_CONTROLLINGTHEGARAGEDOOR:
    case SUPLA_CHANNELFNC_CONTROLLINGTHEDOORLOCK:
      if (index > 1) {
        return false;
      }
      break;
    default:
      if (index != 0) {
        return false;
      }
  }

  switch (row->channel_func) {
    case SUPLA_CHANNELFNC_CONTROLLINGTHEGATE:
    case SUPLA_CHANNELFNC_CONTROLLINGTHEGARAGEDOOR:
      switch (index) {
        case 0:
          return ha_gate(
              topic_prefix, topic_name, message, message_size,
              row->channel_func == SUPLA_CHANNELFNC_CONTROLLINGTHEGATE
                  ? "gate"
                  : "garage");
        case 1:
          return ha_button(topic_prefix, topic_name, message, message_size,
                           "SBS");
      }
      break;
    case SUPLA_CHANNELFNC_CONTROLLINGTHEDOORLOCK:
      switch (index) {
        case 0:
          return ha_door(topic_prefix, topic_name, message, message_size);
        case 1:
          return ha_button(topic_prefix, topic_name, message, message_size,
                           "Open");
      }
      break;
    case SUPLA_CHANNELFNC_CONTROLLINGTHEGATEWAYLOCK:
      return ha_button(topic_prefix, topic_name, message, message_size, "Open");
    case SUPLA_CHANNELFNC_CONTROLLINGTHEROLLERSHUTTER:
    case SUPLA_CHANNELFNC_CONTROLLINGTHEROOFWINDOW:
    case SUPLA_CHANNELFNC_CONTROLLINGTHEFACADEBLIND:
      return ha_cover(
          topic_prefix, topic_name, message, message_size,
          row->channel_func == SUPLA_CHANNELFNC_CONTROLLINGTHEFACADEBLIND);
    case SUPLA_CHANNELFNC_THERMOMETER:
      return ha_sensor_temperature(0, false, topic_prefix, topic_name, message,
                                   message_size);

    case SUPLA_CHANNELFNC_HUMIDITY:
      return ha_sensor_humidity(0, true, topic_prefix, topic_name, message,
                                message_size);
      break;
    case SUPLA_CHANNELFNC_HUMIDITYANDTEMPERATURE:
      switch (index) {
        case 0:
          return ha_sensor_humidity(0, true, topic_prefix, topic_name, message,
                                    message_size);
        case 1:
          return ha_sensor_temperature(1, true, topic_prefix, topic_name,
                                       message, message_size);
      }
      break;
    case SUPLA_CHANNELFNC_NOLIQUIDSENSOR:
    case SUPLA_CHANNELFNC_MAILSENSOR:
    case SUPLA_CHANNELFNC_HOTELCARDSENSOR:
    case SUPLA_CHANNELFNC_ALARMARMAMENTSENSOR:
    case SUPLA_CHANNELFNC_BINARY_SENSOR:
    case SUPLA_CHANNELFNC_FLOOD_SENSOR:
    case SUPLA_CHANNELFNC_CONTAINER_LEVEL_SENSOR:
      return ha_binary_sensor(NULL, topic_prefix, topic_name, message,
                              message_size, true);
    case SUPLA_CHANNELFNC_SMOKE_SENSOR:
      return ha_binary_sensor("smoke", topic_prefix, topic_name, message,
                              message_size, true);
    case SUPLA_CHANNELFNC_CARBON_MONOXIDE_SENSOR:
      return ha_binary_sensor("carbon_monoxide", topic_prefix, topic_name,
                              message, message_size, true);
    case SUPLA_CHANNELFNC_GAS_SENSOR:
      return ha_binary_sensor("gas", topic_prefix, topic_name, message,
                              message_size, true);
    case SUPLA_CHANNELFNC_MOTION_SENSOR:
      return ha_binary_sensor("motion", topic_prefix, topic_name, message,
                              message_size, true);
    case SUPLA_CHANNELFNC_OPENINGSENSOR_GATE:
    case SUPLA_CHANNELFNC_OPENINGSENSOR_GATEWAY:
    case SUPLA_CHANNELFNC_OPENINGSENSOR_ROLLERSHUTTER:
    case SUPLA_CHANNELFNC_OPENINGSENSOR_ROOFWINDOW:
      return ha_binary_sensor("opening", topic_prefix, topic_name, message,
                              message_size, false);
    case SUPLA_CHANNELFNC_OPENINGSENSOR_GARAGEDOOR:
      return ha_binary_sensor("garage_door", topic_prefix, topic_name, message,
                              message_size, false);
    case SUPLA_CHANNELFNC_OPENINGSENSOR_DOOR:
      return ha_binary_sensor("door", topic_prefix, topic_name, message,
                              message_size, false);
    case SUPLA_CHANNELFNC_OPENINGSENSOR_WINDOW:
      return ha_binary_sensor("window", topic_prefix, topic_name, message,
                              message_size, false);
    case SUPLA_CHANNELFNC_POWERSWITCH:
      return ha_light_or_powerswitch(false, topic_prefix, topic_name, message,
                                     message_size);
    case SUPLA_CHANNELFNC_STAIRCASETIMER:
    case SUPLA_CHANNELFNC_LIGHTSWITCH:
      return ha_light_or_powerswitch(true, topic_prefix, topic_name, message,
                                     message_size);
    case SUPLA_CHANNELFNC_DIMMER:
      return ha_dimmer(0, false, topic_prefix, topic_name, message,
                       message_size);
    case SUPLA_CHANNELFNC_RGBLIGHTING:
      return ha_rgb(0, false, topic_prefix, topic_name, message, message_size);
    case SUPLA_CHANNELFNC_DIMMERANDRGBLIGHTING:
      switch (index) {
        case 0:
          return ha_dimmer(0, true, topic_prefix, topic_name, message,
                           message_size);
        case 1:
          return ha_rgb(1, true, topic_prefix, topic_name, message,
                        message_size);
      }
      break;
    case SUPLA_CHANNELFNC_DEPTHSENSOR:
      return ha_sensor("m", 2, 0, false, "state/depth", NULL, NULL, NULL, NULL,
                       state_cls_measurement, topic_prefix, topic_name, message,
                       message_size);
    case SUPLA_CHANNELFNC_DISTANCESENSOR:
      return ha_sensor("m", 2, 0, false, "state/distance", NULL, NULL, NULL,
                       NULL, state_cls_measurement, topic_prefix, topic_name,
                       message, message_size);
    case SUPLA_CHANNELFNC_WINDSENSOR:
      return ha_sensor("m/s", 1, 0, false, "state/value", NULL, NULL, NULL,
                       NULL, state_cls_measurement, topic_prefix, topic_name,
                       message, message_size);
    case SUPLA_CHANNELFNC_PRESSURESENSOR:
      return ha_sensor("hPa", 0, 0, false, "state/value", NULL, NULL, NULL,
                       NULL, state_cls_measurement, topic_prefix, topic_name,
                       message, message_size);
    case SUPLA_CHANNELFNC_RAINSENSOR:
      return ha_sensor("l/m", 2, 0, false, "state/value", NULL, NULL, NULL,
                       NULL, state_cls_measurement, topic_prefix, topic_name,
                       message, message_size);
    case SUPLA_CHANNELFNC_WEIGHTSENSOR:
      return ha_sensor("g", 0, 0, false, "state/value", NULL, NULL, NULL, NULL,
                       state_cls_measurement, topic_prefix, topic_name, message,
                       message_size);
    case SUPLA_CHANNELFNC_ELECTRICITY_METER:
      return ha_electricity_meter(index, topic_prefix, topic_name, message,
                                  message_size);

    case SUPLA_CHANNELFNC_IC_ELECTRICITY_METER:
    case SUPLA_CHANNELFNC_IC_GAS_METER:
    case SUPLA_CHANNELFNC_IC_WATER_METER:
    case SUPLA_CHANNELFNC_IC_HEAT_METER:
      return ha_impulse_counter(index, topic_prefix, topic_name, message,
                                message_size, row->channel_func);
    case SUPLA_CHANNELFNC_ACTIONTRIGGER:
      return ha_action_trigger(index, topic_prefix, topic_name, message,
                               message_size);
    case SUPLA_CHANNELFNC_HVAC_THERMOSTAT:
    case SUPLA_CHANNELFNC_HVAC_THERMOSTAT_HEAT_COOL:
    case SUPLA_CHANNELFNC_HVAC_THERMOSTAT_DIFFERENTIAL:
    case SUPLA_CHANNELFNC_HVAC_DOMESTIC_HOT_WATER:
    case SUPLA_CHANNELFNC_THERMOSTAT_HEATPOL_HOMEPLUS:
      return ha_climate_thermostat(index, topic_prefix, topic_name, message,
                                   message_size);
    case SUPLA_CHANNELFNC_GENERAL_PURPOSE_METER:
    case SUPLA_CHANNELFNC_GENERAL_PURPOSE_MEASUREMENT:
      return ha_gpm(index, topic_prefix, topic_name, message, message_size);
    case SUPLA_CHANNELFNC_VALVE_OPENCLOSE:
      return ha_valve(topic_prefix, topic_name, message, message_size);
  }
  return false;
}

void supla_mqtt_channel_message_provider::snapshot_diagnostics(
    bool topics_only) {
  batteries.clear();
  network.clear();
  diagnostic_connections.clear();
  valve_opening_supported = false;
  withdraw_valve_opening = false;

  if (topics_only || !row->device_enabled) {
    network.push_back(network_metadata(0, SUPLA_CHANNELSTATE_FIELD_IPV4));
    network.push_back(network_metadata(0, SUPLA_CHANNELSTATE_FIELD_WIFIRSSI));
    if (row->sub_device_id) {
      network.push_back(network_metadata(
          row->sub_device_id,
          SUPLA_CHANNELSTATE_FIELD_BRIDGENODESIGNALSTRENGTH));
    }
    if (row->sub_device_id) {
      diagnostic_connections.emplace_back(row->sub_device_id, false);
    }
    batteries.emplace_back(0, supla_device_channels::battery_missing);
    if (row->sub_device_id != 0) {
      batteries.emplace_back(row->sub_device_id,
                             supla_device_channels::battery_missing);
    }
  } else if (auto device =
                 supla_user::get_device(row->user_id, row->device_id, 0)) {
    auto *channels = device->get_channels();
    network = snapshot_network_diagnostics(channels, row->channel_id);
    for (const auto owner : channels->get_diagnostic_owners(row->channel_id)) {
      if (owner) {
        diagnostic_connections.emplace_back(
            owner, channels->is_diagnostic_connected(owner));
      }
    }
    for (const auto &battery : channels->get_batteries(row->channel_id)) {
      batteries.push_back(battery);
    }
  }

  if (diagnostic_owner >= 0) {
    const auto owner = static_cast<unsigned int>(diagnostic_owner);
    diagnostic_connections.erase(
        std::remove_if(diagnostic_connections.begin(),
                       diagnostic_connections.end(),
                       [owner](const auto &sample) {
                         return sample.first != owner;
                       }), diagnostic_connections.end());
    batteries.erase(std::remove_if(batteries.begin(), batteries.end(),
        [owner](const auto &sample) { return sample.first != owner; }),
        batteries.end());
    network.erase(std::remove_if(network.begin(), network.end(),
        [owner](const auto &sample) { return sample.owner != owner; }),
        network.end());
  }
  if (diagnostics_only || row->channel_type != SUPLA_CHANNELTYPE_HVAC) {
    return;
  }
  withdraw_valve_opening = !topics_only &&
                           (!row->device_enabled || row->channel_hidden);
  if (topics_only) {
    // The unpublisher needs topic names independently of live telemetry.
    valve_opening_supported = true;
  } else if (!withdraw_valve_opening) {
    supla_channel_property_getter getter;
    std::unique_ptr<supla_channel_hvac_value> value(
        getter.get_value_as<supla_channel_hvac_value>(
            row->user_id, row->device_id, row->channel_id));
    valve_opening_supported =
        value && value->get_opening_percentage() >= 0;
  }
}

bool supla_mqtt_channel_message_provider::ha_network_diagnostic(
    const network_diagnostic &data, const char *prefix, char **topic_name,
    void **message, size_t *message_size) {
  const string object_id = "network_" + std::to_string(row->device_id) + "_" +
                           std::to_string(data.owner) + "_" + data.key;
  if (!message || !row->device_enabled) {
    return ha_get_message(nullptr, "sensor", 0, false, topic_name, nullptr,
                          nullptr, object_id.c_str());
  }

  char *state_topic = nullptr;
  if (!create_network_message(data, prefix, row->user_suid, row->device_id,
                              &state_topic, nullptr, nullptr)) {
    return false;
  }
  cJSON *root = cJSON_CreateObject();
  if (!root) {
    free(state_topic);
    return false;
  }
  const string unique_id = string("supla_") + row->user_suid + "_" + object_id;
  ha_json_set_string_param(root, "uniq_id", unique_id.c_str());
  ha_json_set_string_param(root, "stat_t", state_topic);
  ha_json_set_string_param(root, "val_tpl",
                           "{{ value if value else 'None' }}");
  free(state_topic);
  ha_json_set_string_param(root, "name", data.label);
  ha_json_set_string_param(root, "entity_category", "diagnostic");
  if (data.unit) {
    ha_json_set_string_param(root, "unit_of_meas", data.unit);
  }
  if (data.device_class) {
    ha_json_set_string_param(root, "device_class", data.device_class);
  }
  if (data.owner) {
    ha_json_set_string_param(root, "icon", "mdi:signal");
    ha_diagnostic_availability(root, prefix, data.owner);
  } else if (strcmp(data.key, "ip_address") == 0) {
    ha_json_set_string_param(root, "icon", "mdi:ip-network");
  }
  ha_json_set_device_info(root, data.owner);
  ha_json_set_qos(root);
  return ha_get_message(root, "sensor", 0, false, topic_name, message,
                        message_size, object_id.c_str());
}

bool supla_mqtt_channel_message_provider::ha_battery(
    unsigned int owner, int level, const char *topic_prefix, char **topic_name,
    void **message, size_t *message_size) {
  const string object_id = "battery_" + std::to_string(row->device_id) + "_" +
                           std::to_string(owner);
  if (!message || level == supla_device_channels::battery_missing) {
    return ha_get_message(nullptr, "sensor", 0, false, topic_name, nullptr,
                          nullptr, object_id.c_str());
  }

  cJSON *root = cJSON_CreateObject();
  if (!root) {
    return false;
  }

  char *state_topic = nullptr;
  if (!create_battery_message(topic_prefix, row->user_suid, row->device_id,
                              owner, level, &state_topic, nullptr, nullptr)) {
    cJSON_Delete(root);
    return false;
  }
  const string unique_id = string("supla_") + row->user_suid + "_" + object_id;
  ha_json_set_string_param(root, "uniq_id", unique_id.c_str());
  ha_json_set_string_param(root, "stat_t", state_topic);
  ha_json_set_string_param(root, "val_tpl",
                           "{{ value if value else 'None' }}");
  free(state_topic);
  ha_json_set_string_param(root, "name", "Battery");
  if (owner != 0) {
    ha_diagnostic_availability(root, topic_prefix, owner);
  }
  ha_json_set_device_info(root, owner);
  ha_json_set_qos(root);
  ha_json_set_string_param(root, "device_class", "battery");
  ha_json_set_string_param(root, "unit_of_meas", "%");
  ha_json_set_string_param(root, "entity_category", "diagnostic");
  return ha_get_message(root, "sensor", 0, false, topic_name, message,
                        message_size, object_id.c_str());
}

bool supla_mqtt_channel_message_provider::get_message_at_index(
    unsigned short index, const char *topic_prefix, char **topic_name,
    void **message, size_t *message_size) {
  if (row != NULL) {
    if (index == 0) {
      snapshot_diagnostics(message == nullptr);
    }
    if (diagnostics_only) {
      index += 4;
    }
    switch (index) {
      case 0: {
        char channel_type[35];
        channel_type_to_string(row->channel_type, channel_type,
                               sizeof(channel_type));

        return create_message(topic_prefix, row->user_suid, topic_name, message,
                              message_size, channel_type, false,
                              "devices/%i/channels/%i/type", row->device_id,
                              row->channel_id);
      }
      case 1: {
        char channel_func[35];
        channel_function_to_string(row->channel_func, channel_func,
                                   sizeof(channel_func));
        return create_message(topic_prefix, row->user_suid, topic_name, message,
                              message_size, channel_func, false,
                              "devices/%i/channels/%i/function", row->device_id,
                              row->channel_id);
      }
      case 2:
        return create_message(topic_prefix, row->user_suid, topic_name, message,
                              message_size, row->channel_caption, false,
                              "devices/%i/channels/%i/caption", row->device_id,
                              row->channel_id);
      case 3:
        return create_message(
            topic_prefix, row->user_suid, topic_name, message, message_size,
            row->channel_hidden ? "true" : "false", false,
            "devices/%i/channels/%i/hidden", row->device_id, row->channel_id);
    }

    index -= 4;
    if (index < batteries.size() * 2) {
      const auto [owner, level] = batteries[index / 2];
      if (index % 2 == 0) {
        return ha_battery(owner, level, topic_prefix, topic_name, message,
                          message_size);
      }
      return create_battery_message(
          topic_prefix, row->user_suid, row->device_id, owner, level,
          topic_name, message, message_size);
    }
    index -= batteries.size() * 2;
    if (index < network.size() * 2) {
      const auto &data = network[index / 2];
      if (index % 2 == 0) {
        return ha_network_diagnostic(data, topic_prefix, topic_name, message,
                                     message_size);
      }
      return create_network_message(data, topic_prefix, row->user_suid,
                                    row->device_id, topic_name, message,
                                    message_size);
    }
    index -= network.size() * 2;
    if (index < diagnostic_connections.size()) {
      const auto [owner, connected] = diagnostic_connections[index];
      return create_message(
          topic_prefix, row->user_suid, topic_name, message, message_size,
          connected ? "true" : "false", false,
          "devices/%i/subdevices/%u/state/connected", row->device_id, owner);
    }
    index -= diagnostic_connections.size();
    if (diagnostics_only) {
      return false;
    }

    if (withdraw_valve_opening) {
      if (index == 0) {
        return ha_get_message(nullptr, "sensor", 3, true, topic_name, nullptr,
                              nullptr);
      }
      index--;
    }

    return get_home_assistant_cfgitem(index, topic_prefix, topic_name, message,
                                      message_size);
  }
  return false;
}

void supla_mqtt_channel_message_provider::set_diagnostics_only(
    unsigned int owner) {
  diagnostics_only = true;
  diagnostic_owner = owner;
}

void supla_mqtt_channel_message_provider::ha_diagnostic_availability(
    cJSON *root, const char *prefix, unsigned int owner) {
  cJSON *availability = cJSON_AddObjectToObject(root, "avty");
  if (!availability) {
    return;
  }
  char *topic = nullptr;
  if (create_message(prefix, row->user_suid, &topic, nullptr, nullptr, nullptr,
                     false, "devices/%i/subdevices/%u/state/connected",
                     row->device_id, owner)) {
    cJSON_AddStringToObject(availability, "topic", topic);
    free(topic);
  }
  cJSON_AddStringToObject(availability, "payload_available", "true");
  cJSON_AddStringToObject(availability, "payload_not_available", "false");
}

void supla_mqtt_channel_message_provider::set_data_row(
    _mqtt_db_data_row_channel_t *row) {
  this->row = row;
  reset_index();
}
