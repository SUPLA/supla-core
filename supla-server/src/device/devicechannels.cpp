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

#include "devicechannels.h"
#include "mqtt/mqtt_client_suite.h"

#include <math.h>
#include <string.h>

#include <list>
#include <map>
#include <memory>
#include <vector>

#include "actions/action_gate_openclose.h"
#include "actions/action_trigger.h"
#include "db/database.h"
#include "device.h"
#include "device/channel_property_getter.h"
#include "device/extended_value/channel_hp_thermostat_ev_decorator.h"
#include "device/extended_value/channel_ic_extended_value.h"
#include "device/value/channel_hvac_value.h"
#include "device/value/channel_rgbw_value.h"
#include "device/value/channel_valve_value.h"
#include "jsonconfig/channel/controlling_the_gate_config.h"
#include "jsonconfig/channel/hvac_config.h"
#include "jsonconfig/channel/roller_shutter_config.h"
#include "log.h"
#include "vbt/value_based_triggers.h"

using std::function;
using std::list;
using std::map;
using std::shared_ptr;
using std::vector;

supla_device_channels::supla_device_channels(
    supla_abstract_device_dao *dao, supla_device *device,
    TDS_SuplaDeviceChannel_B *schannel_b, TDS_SuplaDeviceChannel_E *schannel_e,
    int channel_count)
    : device(device), channel_config_sync_coordinator(device) {
  channels = dao->get_channels(device);

  for (int a = 0; a < channel_count; a++) {
    int type = 0;
    char *value = nullptr;
    unsigned char number = 0;
    unsigned int action_trigger_caps = 0;
    unsigned _supla_int64_t flags = 0;
    supla_channel_availability_status status;

    TActionTriggerProperties at_orops = {};

    if (schannel_b != nullptr) {
      type = schannel_b[a].Type;
      value = schannel_b[a].value;
      number = schannel_b[a].Number;
    } else {
      type = schannel_e[a].Type;
      value = schannel_e[a].value;
      number = schannel_e[a].Number;
      action_trigger_caps = schannel_e[a].ActionTriggerCaps;
      at_orops = schannel_e[a].actionTriggerProperties;
      flags = schannel_e[a].Flags;
      status.set_proto_offline(schannel_e[a].Offline);

      if (flags & SUPLA_CHANNEL_FLAG_OFFLINE_DURING_REGISTRATION) {
        status.set_offline(true);
      }
    }

    int channel_id = get_channel_id(number);

    supla_device_channel *channel = find_channel(channel_id);

    if (channel) {
      if (status.is_offline()) {
        channel->set_availability_status(status, false);
      } else {
        channel->set_value(value,
                           schannel_b == nullptr
                               ? &schannel_e[a].ValueValidityTimeSec
                               : nullptr,
                           schannel_b == nullptr ? &status : nullptr);
      }

      channel->add_init_flags(flags);

      if (type == SUPLA_CHANNELTYPE_ACTIONTRIGGER) {
        int actionTriggerRelatedChannelId = 0;
        if (at_orops.relatedChannelNumber > 0) {
          actionTriggerRelatedChannelId =
              get_channel_id(at_orops.relatedChannelNumber - 1);
        }
        channel->set_action_trigger_config(action_trigger_caps,
                                           actionTriggerRelatedChannelId,
                                           at_orops.disablesLocalOperation);
      }
    }
  }
  initialize_battery_channels();
}

supla_device_channels::~supla_device_channels() {
  for (auto it = channels.begin(); it != channels.end(); ++it) {
    delete *it;
  }
}

void *supla_device_channels::get_srpc(void) {
  if (device && device->get_connection()) {
    return device->get_connection()->get_srpc_adapter()->get_srpc();
  }

  return nullptr;
}

supla_device_channel *supla_device_channels::find_channel(int id) {
  if (id) {
    for (auto it = channels.begin(); it != channels.end(); ++it) {
      if ((*it)->get_id() == id) {
        return *it;
      }
    }
  }

  return nullptr;
}

supla_device_channel *supla_device_channels::find_channel_by_number(
    int number) {
  for (auto it = channels.begin(); it != channels.end(); ++it) {
    if ((*it)->get_channel_number() == number) {
      return *it;
    }
  }
  return nullptr;
}

void supla_device_channels::access_channel(
    int channel_id, function<void(supla_device_channel *)> on_channel) {
  supla_device_channel *channel = find_channel(channel_id);

  if (channel) {
    on_channel(channel);
  }
}

void supla_device_channels::for_each(
    function<void(supla_device_channel *, bool *)> on_channel) {
  for (auto it = channels.begin(); it != channels.end(); ++it) {
    bool will_continue = true;
    on_channel(*it, &will_continue);
    if (!will_continue) {
      break;
    }
  }
}

bool supla_device_channels::get_channel_value(
    int channel_id, char value[SUPLA_CHANNELVALUE_SIZE],
    supla_channel_availability_status *status,
    unsigned _supla_int_t *validity_time_sec,
    supla_abstract_channel_extended_value **extended_value, int *function,
    bool for_client) {
  supla_device_channel *channel = find_channel(channel_id);

  if (channel) {
    channel->get_value(value);
    if (status) {
      *status = channel->get_availability_status();
    }

    if (validity_time_sec) {
      *validity_time_sec = channel->get_value_validity_time_sec();
    }

    if (function) {
      *function = channel->get_func();
    }

    if (extended_value) {
      *extended_value =
          channel->get_extended_value<supla_abstract_channel_extended_value>(
              false);
    }

    if (for_client) {
      switch (channel->get_func()) {
        case SUPLA_CHANNELFNC_IC_ELECTRICITY_METER:
        case SUPLA_CHANNELFNC_IC_GAS_METER:
        case SUPLA_CHANNELFNC_IC_WATER_METER:
        case SUPLA_CHANNELFNC_IC_HEAT_METER: {
          memset(value, 0, SUPLA_CHANNELVALUE_SIZE);

          supla_channel_ic_extended_value *icv =
              channel->get_extended_value<supla_channel_ic_extended_value>(
                  false);
          if (icv) {
            TSC_ImpulseCounter_Value sc;
            sc.calculated_value = icv->get_calculated_value();
            memcpy(value, &sc, sizeof(TSC_ImpulseCounter_Value));
            delete icv;
          }

          break;
        }
      }
    }

    return true;
  }

  return false;
}

bool supla_device_channels::get_channel_double_value(int channel_id,
                                                     double *value) {
  supla_device_channel *channel = find_channel(channel_id);
  if (channel) {
    channel->get_double(value);
    return true;
  }

  return false;
}

bool supla_device_channels::get_channel_char_value(int channel_id,
                                                   char *value) {
  supla_device_channel *channel = find_channel(channel_id);

  if (channel) {
    channel->get_char(value);
    return true;
  }

  return false;
}

bool supla_device_channels::get_relay_value(int channel_id,
                                            TRelayChannel_Value *relay_value) {
  if (relay_value) {
    supla_device_channel *channel = find_channel(channel_id);

    if (channel &&
        supla_weekly_schedule_is_relay_function(channel->get_func())) {
      char value[SUPLA_CHANNELVALUE_SIZE];
      channel->get_value(value);
      memcpy(relay_value, value, sizeof(TRelayChannel_Value));
      return true;
    }
  }

  return false;
}

bool supla_device_channels::get_action_trigger_value(
    int channel_id, TActionTriggerProperties *at_value) {
  if (at_value) {
    supla_device_channel *channel = find_channel(channel_id);

    if (channel && channel->get_func() == SUPLA_CHANNELFNC_ACTIONTRIGGER) {
      char value[SUPLA_CHANNELVALUE_SIZE];
      channel->get_value(value);
      memcpy(at_value, value, sizeof(TActionTriggerProperties));
      return true;
    }
  }

  return false;
}

bool supla_device_channels::calcfg_cmd(int channel_id,
                                       unsigned _supla_int64_t flag,
                                       bool superuser_authorized,
                                       _supla_int_t cmd,
                                       unsigned _supla_int64_t *queued_at,
                                       bool *waiting_for_result) {
  supla_device_channel *channel = find_channel(channel_id);

  if (channel && ((!flag || (channel->get_flags() & flag)))) {
    TSD_DeviceCalCfgRequest request = {};

    request.ChannelNumber = channel->get_channel_number();
    request.Command = cmd;
    request.SuperUserAuthorized = superuser_authorized;

    return device->send_calcfg_request(&request, queued_at, waiting_for_result);
  }

  return false;
}

bool supla_device_channels::reset_counters(int channel_id,
                                           unsigned _supla_int64_t *queued_at,
                                           bool *waiting_for_result) {
  return calcfg_cmd(channel_id, SUPLA_CHANNEL_FLAG_CALCFG_RESET_COUNTERS, true,
                    SUPLA_CALCFG_CMD_RESET_COUNTERS, queued_at,
                    waiting_for_result);
}

bool supla_device_channels::take_ocr_photo(int channel_id,
                                           unsigned _supla_int64_t *queued_at,
                                           bool *waiting_for_result) {
  return calcfg_cmd(channel_id, 0, true, SUPLA_CALCFG_CMD_TAKE_OCR_PHOTO,
                    queued_at, waiting_for_result);
}

bool supla_device_channels::mute_alarm_sound(int channel_id,
                                             unsigned _supla_int64_t *queued_at,
                                             bool *waiting_for_result) {
  return calcfg_cmd(channel_id, 0, true, SUPLA_CALCFG_CMD_MUTE_ALARM_SOUND,
                    queued_at, waiting_for_result);
}

bool supla_device_channels::restart_subdevice(
    int channel_id, unsigned _supla_int64_t *queued_at,
    bool *waiting_for_result) {
  return calcfg_cmd(channel_id, SUPLA_CHANNEL_FLAG_CALCFG_RESTART_SUBDEVICE,
                    true, SUPLA_CALCFG_CMD_RESTART_SUBDEVICE, queued_at,
                    waiting_for_result);
}

bool supla_device_channels::identify_subdevice(
    int channel_id, unsigned _supla_int64_t *queued_at,
    bool *waiting_for_result) {
  return calcfg_cmd(channel_id, SUPLA_CHANNEL_FLAG_CALCFG_IDENTIFY_SUBDEVICE,
                    true, SUPLA_CALCFG_CMD_IDENTIFY_SUBDEVICE, queued_at,
                    waiting_for_result);
}

bool supla_device_channels::recalibrate(int channel_id,
                                        const supla_caller &caller,
                                        bool superuser_authorized,
                                        unsigned _supla_int64_t *queued_at,
                                        bool *waiting_for_result) {
  supla_device_channel *channel = find_channel(channel_id);

  if (channel &&
      (channel->get_flags() & SUPLA_CHANNEL_FLAG_CALCFG_RECALIBRATE)) {
    TSD_DeviceCalCfgRequest request = {};

    request.ChannelNumber = channel->get_channel_number();
    request.Command = SUPLA_CALCFG_CMD_RECALIBRATE;
    request.SenderID = caller.convert_to_sender_id();
    request.SuperUserAuthorized = superuser_authorized;

    int func = channel->get_func();

    if (func == SUPLA_CHANNELFNC_CONTROLLINGTHEROLLERSHUTTER ||
        func == SUPLA_CHANNELFNC_CONTROLLINGTHEROOFWINDOW ||
        func == SUPLA_CHANNELFNC_TERRACE_AWNING ||
        func == SUPLA_CHANNELFNC_PROJECTOR_SCREEN ||
        func == SUPLA_CHANNELFNC_CURTAIN ||
        func == SUPLA_CHANNELFNC_ROLLER_GARAGE_DOOR) {
      TCalCfg_RollerShutterSettings *settings =
          (TCalCfg_RollerShutterSettings *)request.Data;

      request.DataSize = sizeof(TCalCfg_RollerShutterSettings);
      request.DataType = SUPLA_CALCFG_DATATYPE_RS_SETTINGS;

      supla_json_config *config = channel->get_json_config();
      if (config) {
        roller_shutter_config rs_cfg(config);
        TChannelConfig_RollerShutter raw_cfg = {};
        rs_cfg.get_config(&raw_cfg);
        settings->FullOpeningTimeMS = raw_cfg.OpeningTimeMS;
        settings->FullClosingTimeMS = raw_cfg.ClosingTimeMS;
        delete config;
      }
    }

    return device->send_calcfg_request(&request, queued_at, waiting_for_result);
  }

  return false;
}

bool supla_device_channels::set_channel_value(
    int channel_id, char value[SUPLA_CHANNELVALUE_SIZE],
    const unsigned _supla_int_t *validity_time_sec,
    supla_channel_availability_status *status) {
  supla_device_channel *channel = find_channel(channel_id);
  if (channel) {
    return channel->set_value(value, validity_time_sec, status);
  }

  return false;
}

bool supla_device_channels::set_channel_availability_status(
    int channel_id, const supla_channel_availability_status &status) {
  bool result = false;
  access_channel(channel_id,
                 [&result, status](supla_device_channel *channel) -> void {
                   result = channel->set_availability_status(status, true);
                 });

  return result;
}

void supla_device_channels::set_channel_extendedvalue(
    int channel_id, TSuplaChannelExtendedValue *ev) {
  supla_device_channel *channel = find_channel(channel_id);
  if (channel) {
    channel->set_extended_value(ev);
  }
}

unsigned int supla_device_channels::get_channel_value_duration(int channel_id) {
  supla_device_channel *channel = find_channel(channel_id);

  if (channel) {
    return channel->get_value_duration();
  }

  return 0;
}

int supla_device_channels::get_channel_func(int channel_id) {
  supla_device_channel *channel = find_channel(channel_id);

  if (channel) {
    return channel->get_func();
  }

  return 0;
}

int supla_device_channels::get_channel_type(int channel_id) {
  supla_device_channel *channel = find_channel(channel_id);

  if (channel) {
    return channel->get_type();
  }

  return 0;
}

vector<supla_channel_relation> supla_device_channels::get_channel_relations(
    int channel_id, e_relation_kind kind) {
  vector<supla_channel_relation> result;

  supla_device_channel *channel = find_channel(channel_id);

  if (channel) {
    result = channel->get_channel_relations(kind);
  }

  return result;
}

bool supla_device_channels::channel_exists(int channel_id) {
  return find_channel(channel_id) != nullptr;
}

supla_channel_availability_status
supla_device_channels::get_channel_availability_status(int channel_id) {
  supla_channel_availability_status result(true);

  access_channel(channel_id, [&result](supla_device_channel *channel) -> void {
    result = channel->get_availability_status();
  });
  return result;
}

void supla_device_channels::on_device_registered(
    supla_user *user, int device_id, TDS_SuplaDeviceChannel_B *schannel_b,
    TDS_SuplaDeviceChannel_E *schannel_e, int count,
    std::map<int, supla_channel_availability_status> *previous_statuses) {
  int channel_id = 0;

  for (int a = 0; a < count; a++) {
    if (schannel_b != nullptr) {
      channel_id = get_channel_id(schannel_b[a].Number);
    } else {
      channel_id = get_channel_id(schannel_e[a].Number);
    }

    if (channel_id) {
      user->on_channel_become_online(device_id, channel_id);
    }
  }

  for_each([previous_statuses, user](supla_device_channel *channel,
                                     bool *will_continue) -> void {
    supla_channel_availability_status previous(true);

    if (auto it = previous_statuses->find(channel->get_id());
        it != previous_statuses->end()) {
      previous = it->second;
    }
    auto current = channel->get_availability_status();
    if (previous != current) {
      user->get_value_based_triggers()->on_value_changed(
          supla_caller(ctChannel, channel->get_id()), channel->get_id(),
          &previous, &current);
    }
  });
}

int supla_device_channels::get_channel_id(unsigned char channel_number) {
  supla_device_channel *channel = find_channel_by_number(channel_number);

  if (channel) {
    return channel->get_id();
  }

  return 0;
}

void supla_device_channels::async_set_channel_value(
    supla_device_channel *channel, const supla_caller &caller, int group_id,
    unsigned char eol, const char value[SUPLA_CHANNELVALUE_SIZE],
    unsigned int duration_ms, bool cancel_tasks) {
  if (cancel_tasks) {
    switch (channel->get_func()) {
      case SUPLA_CHANNELFNC_CONTROLLINGTHEGATE:
      case SUPLA_CHANNELFNC_CONTROLLINGTHEGARAGEDOOR:
        supla_action_gate_openclose::cancel_tasks(
            device->get_user_id(), device->get_id(), channel->get_id());
        break;
    }
  }

  if (group_id && srpc_get_proto_version(get_srpc()) >= 13) {
    TSD_SuplaChannelGroupNewValue s;
    memset(&s, 0, sizeof(TSD_SuplaChannelGroupNewValue));

    s.ChannelNumber = channel->get_channel_number();
    s.DurationMS = duration_ms;
    s.SenderID = caller.convert_to_sender_id();
    s.GroupID = group_id;
    s.EOL = eol;
    memcpy(s.value, value, SUPLA_CHANNELVALUE_SIZE);

    srpc_sd_async_set_channelgroup_value(get_srpc(), &s);
  } else {
    TSD_SuplaChannelNewValue s;
    memset(&s, 0, sizeof(TSD_SuplaChannelNewValue));

    s.ChannelNumber = channel->get_channel_number();
    s.DurationMS = duration_ms;
    s.SenderID = group_id ? 0 : caller.convert_to_sender_id();
    memcpy(s.value, value, SUPLA_CHANNELVALUE_SIZE);

    srpc_sd_async_set_channel_value(get_srpc(), &s);
  }
}

void supla_device_channels::async_set_channel_value(
    supla_device_channel *channel, const supla_caller &caller, int group_id,
    unsigned char eol, const char value[SUPLA_CHANNELVALUE_SIZE],
    bool cancel_tasks) {
  async_set_channel_value(channel, caller, group_id, eol, value,
                          channel->get_value_duration(), cancel_tasks);
}

void supla_device_channels::set_device_channel_value(
    const supla_caller &caller, int channel_id, int group_id, unsigned char eol,
    const char value[SUPLA_CHANNELVALUE_SIZE]) {
  supla_device_channel *channel = find_channel(channel_id);

  if (channel && channel->is_value_writable()) {
    async_set_channel_value(channel, caller, group_id, eol, value);
  }
}

bool supla_device_channels::set_device_channel_char_value(
    const supla_caller &caller, supla_device_channel *channel, int group_id,
    unsigned char eol, const char value, bool cancel_tasks) {
  bool result = false;

  if (channel) {
    if (channel->is_rgbw_value_writable()) {
      int color = 0;
      char color_brightness = 0;
      char brightness = 0;
      char white_temperature = 0;

      supla_channel_rgbw_value *rgbw_value =
          channel->get_value<supla_channel_rgbw_value>();
      if (rgbw_value) {
        rgbw_value->get_rgbw(&color, &color_brightness, &brightness,
                             &white_temperature);
        delete rgbw_value;

        if (value > 0) {
          color_brightness = 100;
          brightness = 100;
        } else {
          color_brightness = 0;
          brightness = 0;
        }

        result = set_device_channel_rgbw_value(
            caller, channel->get_id(), group_id, eol, color, color_brightness,
            brightness, 1, 0, white_temperature);
      }

    } else if (channel->is_char_value_writable()) {
      char v[SUPLA_CHANNELVALUE_SIZE] = {};
      channel->get_value(v);
      v[0] = value;

      async_set_channel_value(channel, caller, group_id, eol, v, cancel_tasks);

      result = true;
    }
  }

  return result;
}

bool supla_device_channels::set_device_channel_char_value(
    const supla_caller &caller, int channel_id, int group_id, unsigned char eol,
    const char value) {
  return set_device_channel_char_value(caller, find_channel(channel_id),
                                       group_id, eol, value);
}

bool supla_device_channels::set_device_channel_rgbw_value(
    const supla_caller &caller, int channel_id, int group_id, unsigned char eol,
    int color, char color_brightness, char brightness, char on_off,
    char command, char white_temperature) {
  supla_device_channel *channel = find_channel(channel_id);

  if (channel && channel->is_rgbw_value_writable()) {
    char v[SUPLA_CHANNELVALUE_SIZE];
    memset(v, 0, SUPLA_CHANNELVALUE_SIZE);

    channel->assign_rgbw_value(v, color, color_brightness, brightness, on_off,
                               command, white_temperature);

    async_set_channel_value(channel, caller, group_id, eol, v);
    return true;
  }

  return false;
}

void supla_device_channels::get_channel_values(
    vector<supla_abstract_channel_value_envelope *> *result,
    function<bool(supla_device_channel *channel,
                  supla_abstract_channel_value *)>
        filter) {
  for (auto it = channels.begin(); it != channels.end(); ++it) {
    supla_abstract_channel_value *value =
        (*it)->get_value<supla_abstract_channel_value>();
    if (value) {
      if (filter(*it, value)) {
        result->push_back(
            new supla_abstract_channel_value_envelope((*it)->get_id(), value));
      } else {
        delete value;
      }
    }
  }
}

void supla_device_channels::get_channel_extended_values(
    vector<supla_abstract_channel_extended_value_envelope *> *result,
    function<bool(supla_abstract_channel_extended_value *)> filter,
    bool for_data_logger_purposes) {
  for (auto it = channels.begin(); it != channels.end(); ++it) {
    supla_abstract_channel_extended_value *value =
        (*it)->get_extended_value<supla_abstract_channel_extended_value>(
            for_data_logger_purposes);
    if (value) {
      if (filter(value)) {
        result->push_back(new supla_abstract_channel_extended_value_envelope(
            (*it)->get_id(), value));
      } else {
        delete value;
      }
    }
  }
}

bool supla_device_channels::calcfg_request(const supla_caller &caller,
                                           int channel_id,
                                           bool superuser_authorized,
                                           TCS_DeviceCalCfgRequest_B *request) {
  if (request == nullptr) {
    return false;
  }

  if (request->Command == SUPLA_CALCFG_CMD_RECALIBRATE) {
    return recalibrate(channel_id, caller, superuser_authorized);
  }

  supla_device_channel *channel = find_channel(channel_id);

  if (channel) {
    TSD_DeviceCalCfgRequest drequest;
    memset(&drequest, 0, sizeof(TSD_DeviceCalCfgRequest));

    drequest.SenderID = caller.convert_to_sender_id();
    drequest.ChannelNumber = channel->get_channel_number();
    drequest.Command = request->Command;
    drequest.SuperUserAuthorized = superuser_authorized;
    drequest.DataType = request->DataType;
    drequest.DataSize = request->DataSize > SUPLA_CALCFG_DATA_MAXSIZE
                            ? SUPLA_CALCFG_DATA_MAXSIZE
                            : request->DataSize;
    memcpy(drequest.Data, request->Data, SUPLA_CALCFG_DATA_MAXSIZE);

    return device->send_calcfg_request(&drequest);
  }

  return false;
}

namespace {
unsigned int battery_owner(supla_device_channel *channel,
                           const TDSC_ChannelState &state) {
  return state.Fields & SUPLA_CHANNELSTATE_FIELD_DEVICE_BATTERYLEVEL
             ? 0 : channel->sub_device_id;
}

}  // namespace

void supla_device_channels::initialize_battery_channels() {
  if (channels.empty()) {
    return;
  }
  battery_anchors.emplace(0, channels.front()->get_id());
  for (auto *channel : channels) {
    // The anchor only routes the publication. It is not part of the MQTT ID.
    battery_anchors.emplace(channel->sub_device_id, channel->get_id());

    TDSC_ChannelState state = {};
    if (!channel->get_state(&state)) {
      continue;
    }
    on_network_report(channel, state, true);
    if (supla_channel_state::has_valid_battery_level(state)) {
      battery_reports.emplace(channel->get_id(),
                              battery_report{battery_owner(channel, state), 0});
    }
  }
  for (const auto &[owner, anchor] : battery_anchors) {
    battery_owners[anchor].push_back(owner);
    select_battery_source(owner);
  }
}

void supla_device_channels::select_battery_source(unsigned int owner) {
  supla_device_channel *best = nullptr;
  uint64_t sequence = 0;
  bool conflict = false;
  int restored_level = battery_missing;
  for (const auto &[id, report] : battery_reports) {
    if (report.owner != owner || report.sequence < sequence) {
      continue;
    }
    auto *channel = find_channel(id);
    TDSC_ChannelState state = {};
    if (!channel || !channel->get_state(&state) ||
        !supla_channel_state::has_valid_battery_level(state) ||
        battery_owner(channel, state) != owner) {
      continue;
    }
    if (report.sequence == 0 && best && state.BatteryLevel != restored_level) {
      // Historical ChannelState has no timestamp for the battery field.
      conflict = true;
    }
    best = channel;
    sequence = report.sequence;
    restored_level = state.BatteryLevel;
  }

  if (!best) {
    battery_sources.erase(owner);
  } else {
    battery_sources[owner] = sequence == 0 && conflict ? nullptr : best;
  }
}

void supla_device_channels::on_battery_report(
    supla_device_channel *channel, const TDSC_ChannelState &report,
    const TDSC_ChannelState &previous) {
  const int id = channel->get_id();
  const auto owner = battery_owner(channel, report);
  const bool valid = supla_channel_state::has_valid_battery_level(report);
  if (!valid) {
    return;  // Invalid samples must not displace the last valid owner.
  }
  bool discovery_changed = false;
  unsigned int old_owner_to_publish = owner;
  int anchor_to_publish = 0;
  {
    std::lock_guard<std::mutex> lock(battery_channels_mutex);
    const auto prior_report = battery_reports.find(id);
    if (prior_report != battery_reports.end() &&
        (!valid || prior_report->second.owner != owner)) {
      const auto old_owner = prior_report->second.owner;
      old_owner_to_publish = old_owner;
      battery_reports.erase(prior_report);
      const auto source = battery_sources.find(old_owner);
      if (source != battery_sources.end() &&
          (!source->second || source->second == channel)) {
        select_battery_source(old_owner);
        // Reconcile the old owner's topics, even when it has no source left.
        discovery_changed = true;
      }
    }

    if (valid) {
      const auto source = battery_sources.find(owner);
      int previous_level = battery_missing;
      if (source != battery_sources.end() && source->second) {
        if (source->second == channel) {
          if (supla_channel_state::has_valid_battery_level(previous) &&
              battery_owner(channel, previous) == owner) {
            previous_level = previous.BatteryLevel;
          }
        } else {
          TDSC_ChannelState old_source = {};
          if (source->second->get_state(&old_source) &&
              supla_channel_state::has_valid_battery_level(old_source)) {
            previous_level = old_source.BatteryLevel;
          }
        }
      }

      discovery_changed |= source == battery_sources.end() || !source->second;
      battery_reports[id] = {owner, ++battery_sequence};
      battery_sources[owner] = channel;
      if (previous_level != report.BatteryLevel) {
        anchor_to_publish = battery_anchors.at(owner);
      }
    }
  }

  auto *mqtt = supla_mqtt_client_suite::globalInstance();
  if (discovery_changed || anchor_to_publish) {
    mqtt->onDiagnosticsChanged(device->get_user_id(), device->get_id(), owner);
    if (old_owner_to_publish != owner) {
      mqtt->onDiagnosticsChanged(device->get_user_id(), device->get_id(),
                                 old_owner_to_publish);
    }
  }
}

std::vector<std::pair<unsigned int, int>> supla_device_channels::get_batteries(
    int channel_id) {
  std::vector<std::pair<unsigned int, int>> result;
  std::lock_guard<std::mutex> lock(battery_channels_mutex);
  const auto owners = battery_owners.find(channel_id);
  if (owners == battery_owners.end()) {
    return result;
  }
  for (const auto owner : owners->second) {
    int level = battery_missing;
    const auto source = battery_sources.find(owner);
    if (source != battery_sources.end()) {
      TDSC_ChannelState state = {};
      if (!source->second) {
        level = battery_conflicting;
      } else if (source->second->get_state(&state) &&
                 supla_channel_state::has_valid_battery_level(state) &&
                 battery_owner(source->second, state) == owner) {
        level = state.BatteryLevel;
      }
    }
    result.emplace_back(owner, level);
  }
  return result;
}

void supla_device_channels::on_network_report(
    supla_device_channel *channel, const TDSC_ChannelState &state,
    bool restoring) {
  const auto fields = state.Fields;
  const auto sub_device_id = channel->sub_device_id;
  const int rssi = static_cast<signed char>(state.WiFiRSSI);
  const bool ip = (fields & SUPLA_CHANNELSTATE_FIELD_IPV4) &&
                  state.IPv4 != 0 && state.IPv4 != UINT32_MAX;
  const bool wifi = (fields & SUPLA_CHANNELSTATE_FIELD_WIFIRSSI) && rssi <= 0;
  const bool radio =
      sub_device_id != 0 &&
      (fields & SUPLA_CHANNELSTATE_FIELD_BRIDGENODESIGNALSTRENGTH) &&
      state.BridgeNodeSignalStrength <= 100;
  const bool online =
      sub_device_id != 0 &&
      (fields & SUPLA_CHANNELSTATE_FIELD_BRIDGENODEONLINE);
  if (!ip && !wifi && !radio && !online) {
    return;
  }

  bool root_changed = false;
  bool child_changed = false;
  {
    std::lock_guard<std::mutex> lock(battery_channels_mutex);
    auto update = [&](unsigned int owner, int field, int64_t value) {
      auto &metrics = network_values[owner];
      auto [it, inserted] = metrics.emplace(field, value);
      if (restoring && !inserted && it->second != value) {
        it->second = INT64_MIN;
        return false;
      }
      if (inserted || restoring || it->second == value) {
        return inserted;
      }
      it->second = value;
      return true;
    };
    if (online && !restoring) {
      const bool connected = state.BridgeNodeOnline != 0;
      auto [it, inserted] = bridge_online.emplace(sub_device_id, connected);
      child_changed = inserted || it->second != connected;
      it->second = connected;
    }
    if (ip) {
      root_changed |= update(0, SUPLA_CHANNELSTATE_FIELD_IPV4, state.IPv4);
    }
    if (wifi) {
      root_changed |= update(0, SUPLA_CHANNELSTATE_FIELD_WIFIRSSI, rssi);
    }
    if (radio) {
      child_changed |= update(sub_device_id,
                             SUPLA_CHANNELSTATE_FIELD_BRIDGENODESIGNALSTRENGTH,
                             state.BridgeNodeSignalStrength);
    }
  }

  if (restoring) {
    return;
  }
  auto *mqtt = supla_mqtt_client_suite::globalInstance();
  if (root_changed) {
    mqtt->onDiagnosticsChanged(device->get_user_id(), device->get_id(), 0);
  }
  if (sub_device_id && child_changed) {
    mqtt->onDiagnosticsChanged(device->get_user_id(), device->get_id(),
                               sub_device_id);
  }
}

std::vector<supla_device_channels::network_sample>
supla_device_channels::get_network_samples(int channel_id) {
  std::vector<network_sample> result;
  std::lock_guard<std::mutex> lock(battery_channels_mutex);
  const auto owners = battery_owners.find(channel_id);
  if (owners != battery_owners.end()) {
    for (const auto owner : owners->second) {
      const auto values = network_values.find(owner);
      if (values != network_values.end()) {
        for (const auto &[field, value] : values->second) {
          result.push_back({owner, field, value});
        }
      }
    }
  }
  return result;
}

std::vector<unsigned int> supla_device_channels::get_diagnostic_owners(
    int channel_id) {
  const auto found = battery_owners.find(channel_id);
  return found == battery_owners.end() ? std::vector<unsigned int>{}
                                       : found->second;
}

bool supla_device_channels::is_diagnostic_connected(unsigned int owner) {
  if (owner == 0) {
    return true;  // This object belongs to a connected main device.
  }
  {
    std::lock_guard<std::mutex> lock(battery_channels_mutex);
    const auto found = bridge_online.find(owner);
    if (found != bridge_online.end()) {
      return found->second;
    }
  }
  for (auto *channel : channels) {
    if (channel->sub_device_id == owner &&
        channel->get_availability_status().is_connected()) {
      return true;
    }
  }
  return false;
}

void supla_device_channels::on_diagnostic_availability_changed(
    unsigned int owner) {
  if (owner) {
    supla_mqtt_client_suite::globalInstance()->onDiagnosticsChanged(
        device->get_user_id(), device->get_id(), owner);
  }
}

void supla_device_channels::set_channel_state(int channel_id,
                                              TDSC_ChannelState *state) {
  access_channel(channel_id,
                 [this, state](supla_device_channel *channel) -> void {
    channel->set_state(state);
    if (state) {
      on_network_report(channel, *state, false);
    }
  });
}

bool supla_device_channels::get_channel_state(int channel_id,
                                              TDSC_ChannelState *state) {
  bool result = false;
  access_channel(channel_id,
                 [state, &result](supla_device_channel *channel) -> void {
                   result = channel->get_state(state);
                 });

  return result;
}

bool supla_device_channels::get_channel_state_async(
    const supla_caller &caller, TCSD_ChannelStateRequest *request) {
  if (request == nullptr) {
    return false;
  }

  supla_device_channel *channel = find_channel(request->ChannelID);

  if (channel) {
    TCSD_ChannelStateRequest drequest;
    memcpy(&drequest, request, sizeof(TCSD_ChannelStateRequest));

    drequest.SenderID = caller.convert_to_sender_id();
    drequest.ChannelID = 0;  // Clear ChannelId before assigning Channel number.
    drequest.ChannelNumber = channel->get_channel_number();

    srpc_csd_async_get_channel_state(get_srpc(), &drequest);

    return true;
  }

  return false;
}

std::map<int, supla_channel_availability_status>
supla_device_channels::get_all_statuses(void) {
  std::map<int, supla_channel_availability_status> result;

  for (auto it = channels.begin(); it != channels.end(); ++it) {
    result[(*it)->get_id()] = (*it)->get_availability_status();
  }

  return result;
}

void supla_device_channels::set_channel_function(int channel_id, int func) {
  supla_device_channel *channel = find_channel(channel_id);

  if (channel) {
    channel->set_func(func);
  }
}

map<int, int> supla_device_channels::get_functions(void) {
  map<int, int> result;

  for (auto it = channels.begin(); it != channels.end(); ++it) {
    result.insert({(*it)->get_channel_number(), (*it)->get_func()});
  }

  return result;
}

bool supla_device_channels::get_channel_config(unsigned char channel_number,
                                               unsigned char type,
                                               unsigned _supla_int_t flags,
                                               TSD_ChannelConfig *config) {
  if (config == nullptr) {
    return false;
  }

  supla_device_channel *channel = find_channel_by_number(channel_number);

  if (channel) {
    if (!channel->get_config(config, type, flags) ||
        !channel->is_config_identity_ready(type)) {
      if (device->get_suplan_root_epoch()) {
        device->reset_suplan_identity_bootstrap();
        device->terminate();
      }
      return false;
    }
    return true;
  }

  return false;
}

void supla_device_channels::action_trigger(TDS_ActionTrigger *at) {
  if (!at) {
    return;
  }

  int channel_id = 0;
  int user_id = 0;
  supla_json_config *json_config = nullptr;

  supla_device_channel *channel = find_channel_by_number(at->ChannelNumber);
  if (channel) {
    channel_id = channel->get_id();
    user_id = channel->get_user_id();
    json_config = channel->get_json_config();
  }

  if (channel_id) {
    supla_action_executor *aexec = new supla_action_executor();
    action_trigger_config *at_config = new action_trigger_config(json_config);
    supla_channel_property_getter *property_getter =
        new supla_channel_property_getter();

    if (aexec && at_config && property_getter) {
      at_config->set_channel_id_if_subject_not_set(channel_id);

      supla_action_trigger *trigger =
          new supla_action_trigger(aexec, at_config, property_getter);
      if (trigger) {
        trigger->execute_actions(channel_id, user_id, at->ActionTrigger);
        delete trigger;
      }
    }

    if (property_getter) {
      delete property_getter;
      property_getter = nullptr;
    }

    if (aexec) {
      delete aexec;
      aexec = nullptr;
    }

    if (at_config) {
      delete at_config;
      at_config = nullptr;
    }
  }

  if (json_config) {
    delete json_config;
  }
}

bool supla_device_channels::set_on(const supla_caller &caller, int channel_id,
                                   int group_id, unsigned char eol, bool on,
                                   bool toggle) {
  bool result = false;
  supla_device_channel *channel = find_channel(channel_id);
  if (channel) {
    switch (channel->get_func()) {
      case SUPLA_CHANNELFNC_POWERSWITCH:
      case SUPLA_CHANNELFNC_LIGHTSWITCH:
      case SUPLA_CHANNELFNC_STAIRCASETIMER:
      case SUPLA_CHANNELFNC_THERMOSTAT_HEATPOL_HOMEPLUS: {
        char c = on ? 1 : 0;
        if (toggle) {
          channel->get_char(&c);
          c = c ? 0 : 1;
        }
        result =
            set_device_channel_char_value(caller, channel, group_id, eol, c);
        break;
      }

      case SUPLA_CHANNELFNC_DIMMER:
      case SUPLA_CHANNELFNC_DIMMER_CCT:
      case SUPLA_CHANNELFNC_DIMMER_CCT_AND_RGB:
      case SUPLA_CHANNELFNC_RGBLIGHTING:
      case SUPLA_CHANNELFNC_DIMMERANDRGBLIGHTING: {
        int color = 0;
        char color_brightness = 0;
        char brightness = 0;
        char white_temperature = 0;

        supla_channel_rgbw_value *rgbw_value =
            channel->get_value<supla_channel_rgbw_value>();
        if (rgbw_value) {
          rgbw_value->get_rgbw(&color, &color_brightness, &brightness,
                               &white_temperature);
          delete rgbw_value;

          if (toggle) {
            if (!color_brightness && !brightness) {
              color_brightness = 100;
              brightness = 100;
            } else {
              color_brightness = 0;
              brightness = 0;
            }
          } else {
            color_brightness = on ? 100 : 0;
            brightness = on ? 100 : 0;
          }

          result = set_device_channel_rgbw_value(
              caller, channel->get_id(), group_id, eol, color, color_brightness,
              brightness, RGBW_BRIGHTNESS_ONOFF | RGBW_COLOR_ONOFF, 0,
              white_temperature);
        }
        break;
      }

      case SUPLA_CHANNELFNC_HVAC_THERMOSTAT:
      case SUPLA_CHANNELFNC_HVAC_THERMOSTAT_HEAT_COOL:
      case SUPLA_CHANNELFNC_HVAC_THERMOSTAT_DIFFERENTIAL:
      case SUPLA_CHANNELFNC_HVAC_DOMESTIC_HOT_WATER: {
        supla_channel_hvac_value *hvac_value =
            channel->get_value<supla_channel_hvac_value>();
        if (hvac_value) {
          if (toggle) {
            hvac_value->toggle();
          } else if (on) {
            hvac_value->turn_on();
          } else {
            hvac_value->turn_off();
          }

          char v[SUPLA_CHANNELVALUE_SIZE] = {};
          hvac_value->get_raw_value(v);
          async_set_channel_value(channel, caller, group_id, eol, v, false);
          result = true;

          delete hvac_value;
        }
      } break;
    }
  }

  return result;
}

bool supla_device_channels::is_on(int channel_id) {
  bool result = false;

  supla_device_channel *channel = find_channel(channel_id);
  if (channel) {
    switch (channel->get_func()) {
      case SUPLA_CHANNELFNC_POWERSWITCH:
      case SUPLA_CHANNELFNC_LIGHTSWITCH:
      case SUPLA_CHANNELFNC_STAIRCASETIMER:
      case SUPLA_CHANNELFNC_THERMOSTAT_HEATPOL_HOMEPLUS: {
        char c = 0;
        channel->get_char(&c);
        result = c;
        break;
      }

      case SUPLA_CHANNELFNC_DIMMER:
      case SUPLA_CHANNELFNC_DIMMER_CCT:
      case SUPLA_CHANNELFNC_DIMMER_CCT_AND_RGB:
      case SUPLA_CHANNELFNC_RGBLIGHTING:
      case SUPLA_CHANNELFNC_DIMMERANDRGBLIGHTING: {
        int color = 0;
        char color_brightness = 0;
        char brightness = 0;
        char white_temperature = 0;

        supla_channel_rgbw_value *rgbw_value =
            channel->get_value<supla_channel_rgbw_value>();
        if (rgbw_value) {
          rgbw_value->get_rgbw(&color, &color_brightness, &brightness,
                               &white_temperature);
          delete rgbw_value;
          result = color_brightness > 0 || brightness > 0;
        }

        break;
      }
    }
  }

  return result;
}

bool supla_device_channels::set_on(const supla_caller &caller, int channel_id,
                                   int group_id, unsigned char eol, bool on) {
  return set_on(caller, channel_id, group_id, eol, on, false);
}

bool supla_device_channels::set_rgbw(const supla_caller &caller, int channel_id,
                                     int group_id, unsigned char eol,
                                     unsigned int *color,
                                     char *color_brightness, char *brightness,
                                     char *on_off, char *command,
                                     char *white_temperature) {
  supla_device_channel *channel = find_channel(channel_id);
  if (channel && channel->is_rgbw_value_writable()) {
    int _color = 0;
    char _color_brightness = 0;
    char _brightness = 0;
    char _white_temperature = 0;

    supla_channel_rgbw_value *rgbw_value =
        channel->get_value<supla_channel_rgbw_value>();
    if (rgbw_value) {
      rgbw_value->get_rgbw(&_color, &_color_brightness, &_brightness,
                           &_white_temperature);
      delete rgbw_value;
      return set_device_channel_rgbw_value(
          caller, channel_id, group_id, eol, color ? *color : _color,
          color_brightness ? *color_brightness : _color_brightness,
          brightness ? *brightness : _brightness, on_off ? *on_off : 0,
          command ? *command : 0,
          white_temperature ? *white_temperature : _white_temperature);
    }
  }

  return false;
}

bool supla_device_channels::set_color(const supla_caller &caller,
                                      int channel_id, int group_id,
                                      unsigned char eol, unsigned int color) {
  return set_rgbw(caller, channel_id, group_id, eol, &color, nullptr, nullptr,
                  nullptr, nullptr, nullptr);
}

bool supla_device_channels::set_color_brightness(const supla_caller &caller,
                                                 int channel_id, int group_id,
                                                 unsigned char eol,
                                                 char brightness) {
  return set_rgbw(caller, channel_id, group_id, eol, nullptr, &brightness,
                  nullptr, nullptr, nullptr, nullptr);
}

bool supla_device_channels::set_brightness(const supla_caller &caller,
                                           int channel_id, int group_id,
                                           unsigned char eol, char brightness) {
  return set_rgbw(caller, channel_id, group_id, eol, nullptr, nullptr,
                  &brightness, nullptr, nullptr, nullptr);
}

bool supla_device_channels::set_dgf_transparency(const supla_caller &caller,
                                                 int channel_id,
                                                 unsigned short active_bits,
                                                 unsigned short mask) {
  supla_device_channel *channel = find_channel(channel_id);
  if (channel &&
      (channel->get_func() == SUPLA_CHANNELFNC_DIGIGLASS_HORIZONTAL ||
       channel->get_func() == SUPLA_CHANNELFNC_DIGIGLASS_VERTICAL)) {
    unsigned short scope = (unsigned short)(pow(2, channel->get_param1()) - 1);
    active_bits &= scope;
    mask &= scope;

    char value[SUPLA_CHANNELVALUE_SIZE];
    memset(value, 0, SUPLA_CHANNELVALUE_SIZE);

    TCSD_Digiglass_NewValue *new_value = (TCSD_Digiglass_NewValue *)value;
    new_value->active_bits = active_bits;
    new_value->mask = mask;
    async_set_channel_value(channel, caller, 0, 0, value);
    return true;
  }

  return false;
}

bool supla_device_channels::action_toggle(const supla_caller &caller,
                                          int channel_id, int group_id,
                                          unsigned char eol) {
  return set_on(caller, channel_id, group_id, eol, false, true);
}

bool supla_device_channels::shading_system_action(
    const supla_caller &caller, int channel_id, int group_id, unsigned char eol,
    int action, const supla_action_shading_system_parameters *params) {
  bool result = false;

  if (!params) {
    return result;
  }

  access_channel(
      channel_id,
      [&result, this, caller, group_id, eol, action,
       params](supla_device_channel *channel) -> void {
        char value[SUPLA_CHANNELVALUE_SIZE] = {};
        channel->get_value(value);

        if (params->apply_on_value(action, value, channel->get_func(),
                                   channel->get_flags())) {
          async_set_channel_value(channel, caller, group_id, eol, value, true);
          result = true;
        }
      });

  return result;
}

bool supla_device_channels::shading_system_action(const supla_caller &caller,
                                                  int channel_id, int group_id,
                                                  unsigned char eol,
                                                  int action) {
  supla_action_shading_system_parameters params;
  return shading_system_action(caller, channel_id, group_id, eol, action,
                               &params);
}

bool supla_device_channels::action_shut(
    const supla_caller &caller, int channel_id, int group_id, unsigned char eol,
    const supla_action_shading_system_parameters *params) {
  supla_action_shading_system_parameters _params;
  _params.set_percentage(100);

  if (params == nullptr) {
    params = &_params;
  }

  return shading_system_action(caller, channel_id, group_id, eol, ACTION_SHUT,
                               params);
}

bool supla_device_channels::action_reveal(const supla_caller &caller,
                                          int channel_id, int group_id,
                                          unsigned char eol) {
  return shading_system_action(caller, channel_id, group_id, eol,
                               ACTION_REVEAL);
}

bool supla_device_channels::action_stop(const supla_caller &caller,
                                        int channel_id, int group_id,
                                        unsigned char eol) {
  return shading_system_action(caller, channel_id, group_id, eol, ACTION_STOP);
}

bool supla_device_channels::action_up(const supla_caller &caller,
                                      int channel_id, int group_id,
                                      unsigned char eol) {
  return shading_system_action(caller, channel_id, group_id, eol, ACTION_UP);
}

bool supla_device_channels::action_down(const supla_caller &caller,
                                        int channel_id, int group_id,
                                        unsigned char eol) {
  return shading_system_action(caller, channel_id, group_id, eol, ACTION_DOWN);
}

bool supla_device_channels::action_up_or_stop(const supla_caller &caller,
                                              int channel_id, int group_id,
                                              unsigned char eol) {
  return shading_system_action(caller, channel_id, group_id, eol,
                               ACTION_UP_OR_STOP);
}

bool supla_device_channels::action_down_or_stop(const supla_caller &caller,
                                                int channel_id, int group_id,
                                                unsigned char eol) {
  return shading_system_action(caller, channel_id, group_id, eol,
                               ACTION_DOWN_OR_STOP);
}

bool supla_device_channels::action_step_by_step(const supla_caller &caller,
                                                int channel_id, int group_id,
                                                unsigned char eol) {
  return shading_system_action(caller, channel_id, group_id, eol,
                               ACTION_STEP_BY_STEP);
}

bool supla_device_channels::action_open_close(const supla_caller &caller,
                                              int channel_id, int group_id,
                                              unsigned char eol, bool unknown,
                                              bool open, bool cancel_tasks) {
  bool result = false;
  supla_device_channel *channel = find_channel(channel_id);
  if (channel && channel->is_char_value_writable()) {
    if (unknown) {
      // You don't know whether you are opening or closing
      switch (channel->get_func()) {
        case SUPLA_CHANNELFNC_CONTROLLINGTHEGATE:
        case SUPLA_CHANNELFNC_CONTROLLINGTHEGARAGEDOOR:
        case SUPLA_CHANNELFNC_CONTROLLINGTHEGATEWAYLOCK:
        case SUPLA_CHANNELFNC_CONTROLLINGTHEDOORLOCK:
          result = set_device_channel_char_value(caller, channel, group_id, eol,
                                                 1, cancel_tasks);
          break;
      }
    } else {
      switch (channel->get_func()) {
        case SUPLA_CHANNELFNC_CONTROLLINGTHEGATE:
        case SUPLA_CHANNELFNC_CONTROLLINGTHEGARAGEDOOR: {
          supla_action_gate_openclose::open_close(caller, device->get_user_id(),
                                                  device->get_id(),
                                                  channel->get_id(), open);
          result = true;
        } break;
        case SUPLA_CHANNELFNC_CONTROLLINGTHEDOORLOCK:
        case SUPLA_CHANNELFNC_CONTROLLINGTHEGATEWAYLOCK:
          result = set_device_channel_char_value(caller, channel, group_id, eol,
                                                 1, cancel_tasks);
          break;
        case SUPLA_CHANNELFNC_VALVE_OPENCLOSE:
          result = set_device_channel_char_value(caller, channel, group_id, eol,
                                                 open ? 1 : 0, false);
          break;
      }
    }
  }

  return result;
}

bool supla_device_channels::action_open(const supla_caller &caller,
                                        int channel_id, int group_id,
                                        unsigned char eol) {
  return action_open_close(caller, channel_id, group_id, eol, false, true);
}

bool supla_device_channels::action_close(const supla_caller &caller,
                                         int channel_id, int group_id,
                                         unsigned char eol) {
  return action_open_close(caller, channel_id, group_id, eol, false, false);
}

bool supla_device_channels::action_close(const supla_caller &caller,
                                         int channel_id) {
  return action_open_close(caller, channel_id, 0, 0, false, false);
}

bool supla_device_channels::action_open_close(const supla_caller &caller,
                                              int channel_id, int group_id,
                                              unsigned char eol) {
  return action_open_close(caller, channel_id, group_id, eol, true, false);
}

bool supla_device_channels::action_open_close_without_canceling_tasks(
    const supla_caller &caller, int channel_id, int group_id,
    unsigned char eol) {
  return action_open_close(caller, channel_id, group_id, eol, true, false,
                           false);
}

bool supla_device_channels::action_hvac(
    const supla_caller &caller, int channel_id, int group_id, unsigned char eol,
    unsigned int duration,
    function<bool(supla_device_channel *, supla_channel_hvac_value *)>
        on_value) {
  bool result = false;

  access_channel(channel_id, [&](supla_device_channel *channel) -> void {
    supla_channel_hvac_value *hvac_value =
        channel->get_value<supla_channel_hvac_value>();
    if (hvac_value) {
      if (on_value(channel, hvac_value)) {
        char value[SUPLA_CHANNELVALUE_SIZE] = {};
        hvac_value->get_raw_value(value);

        async_set_channel_value(channel, caller, group_id, eol, value, duration,
                                false);
        result = true;
      }
      delete hvac_value;
    }
  });

  return result;
}

bool supla_device_channels::action_weekly_schedule_switch_to_mode(
    const supla_caller &caller, int channel_id, int group_id, unsigned char eol,
    unsigned char relay_mode, unsigned char button_mode, bool *function_match) {
  bool result = false;
  *function_match = false;

  access_channel(channel_id, [&](supla_device_channel *channel) -> void {
    unsigned char mode_type =
        supla_weekly_schedule_get_program_mode_type(channel->get_func());

    if (mode_type != SUPLA_WEEKLY_SCHEDULE_PROGRAM_MODE_TYPE_RELAY &&
        mode_type != SUPLA_WEEKLY_SCHEDULE_PROGRAM_MODE_TYPE_BUTTON) {
      return;
    }

    *function_match = true;

    if (!(channel->get_flags() & SUPLA_CHANNEL_FLAG_WEEKLY_SCHEDULE)) {
      return;
    }

    char value[SUPLA_CHANNELVALUE_SIZE] = {};
    if (mode_type == SUPLA_WEEKLY_SCHEDULE_PROGRAM_MODE_TYPE_RELAY) {
      ((TRelayChannel_Value *)value)->RelayMode = relay_mode;
    } else {
      ((TActionTriggerProperties *)value)->ButtonMode = button_mode;
    }

    async_set_channel_value(channel, caller, group_id, eol, value, 0, false);
    result = true;
  });

  return result;
}

bool supla_device_channels::action_hvac_set_parameters(
    const supla_caller &caller, int channel_id, int group_id, unsigned char eol,
    const supla_action_hvac_parameters *params) {
  if (!params) {
    return false;
  }

  bool hp_match = false;
  bool result = hp_action(
      channel_id, &hp_match,
      [params, this](supla_device_channel *channel,
                     TSD_DeviceCalCfgRequest *req) -> bool {
        switch (params->get_mode()) {
          case SUPLA_HVAC_MODE_HEAT:
          case SUPLA_HVAC_MODE_CMD_SWITCH_TO_MANUAL:
            req->Command = SUPLA_THERMOSTAT_CMD_SET_MODE_NORMAL;
            req->Data[0] = 1;
            req->DataSize = 1;
            break;
          case SUPLA_HVAC_MODE_OFF:
            req->Command = SUPLA_THERMOSTAT_CMD_TURNON;
            req->Data[0] = 0;  // 0 == off
            req->DataSize = 1;
            break;
          case SUPLA_HVAC_MODE_CMD_WEEKLY_SCHEDULE:
            req->Command = SUPLA_THERMOSTAT_CMD_SET_MODE_AUTO;
            req->Data[0] = 1;
            req->DataSize = 1;
            break;
        }

        if (params->get_flags() &
            SUPLA_HVAC_VALUE_FLAG_SETPOINT_TEMP_HEAT_SET) {
          if (req->Command != SUPLA_THERMOSTAT_CMD_SET_MODE_NORMAL) {
            supla_channel_thermostat_extended_value *th =
                channel->get_extended_value<
                    supla_channel_thermostat_extended_value>(false);
            if (th) {
              supla_channel_hp_thermostat_ev_decorator decorator(th);
              if (decorator.get_state_flags() & HP_STATUS_PROGRAMMODE) {
                // When setting the temperature, force switching to manual
                // mode.
                req->Command = SUPLA_THERMOSTAT_CMD_SET_MODE_NORMAL;
                req->Data[0] = 0;  // Do not force the power on
                req->DataSize = 1;
              }
              delete th;
            }
          }

          if (req->Command && device) {
            device->send_calcfg_request(req);
          }

          req->Command = SUPLA_THERMOSTAT_CMD_SET_TEMPERATURE;
          req->DataSize = sizeof(TThermostatTemperatureCfg);

          TThermostatTemperatureCfg *cfg =
              (TThermostatTemperatureCfg *)req->Data;

          memset(cfg, 0, sizeof(TThermostatTemperatureCfg));
          cfg->Index = TEMPERATURE_INDEX1;
          cfg->Temperature[0] = params->get_setpoint_temperature_heat();
        }

        return req->Command;
      });

  if (hp_match) {
    return result;
  }

  return action_hvac(caller, channel_id, group_id, eol,
                     params->get_duration_sec(),
                     [&](supla_device_channel *channel,
                         supla_channel_hvac_value *value) -> bool {
                       value->clear();
                       params->apply_on(value);
                       return true;
                     });
}

bool supla_device_channels::action_set_at_parameters(
    const supla_caller &caller, int channel_id, int group_id, unsigned char eol,
    const supla_action_mode_parameters *params) {
  if (!params) {
    return false;
  }

  bool result = false;
  access_channel(channel_id, [&](supla_device_channel *channel) -> void {
    unsigned char mode = params->get_mode();
    unsigned _supla_int_t duration_sec = params->get_duration_sec();
    if (channel->get_func() != SUPLA_CHANNELFNC_ACTIONTRIGGER ||
        !(channel->get_flags() & SUPLA_CHANNEL_FLAG_BUTTON_MODE_SUPPORTED)) {
      return;
    }

    switch (mode) {
      case SUPLA_BUTTON_MODE_NOT_SET:
      case SUPLA_BUTTON_MODE_LOCKED:
        if (duration_sec) return;
        break;
      case SUPLA_BUTTON_MODE_LOCKED_TEMPORARY_UNLOCK_ALLOWED:
      case SUPLA_BUTTON_MODE_CMD_TEMPORARY_UNLOCK:
        if (!(channel->get_flags() &
              SUPLA_CHANNEL_FLAG_BUTTON_TEMPORARY_UNLOCK_SUPPORTED) ||
            duration_sec > SUPLA_BUTTON_TEMPORARY_UNLOCK_MAX_DURATION_SEC ||
            (mode == SUPLA_BUTTON_MODE_LOCKED_TEMPORARY_UNLOCK_ALLOWED &&
             duration_sec)) {
          return;
        }
        if (mode == SUPLA_BUTTON_MODE_CMD_TEMPORARY_UNLOCK) {
          char current_value[SUPLA_CHANNELVALUE_SIZE] = {};
          channel->get_value(current_value);
          if (((TActionTriggerProperties *)current_value)->ButtonMode !=
              SUPLA_BUTTON_MODE_LOCKED_TEMPORARY_UNLOCK_ALLOWED) {
            return;
          }
        }
        break;
      default:
        return;
    }

    char value[SUPLA_CHANNELVALUE_SIZE] = {};
    ((TActionTriggerProperties *)value)->ButtonMode = mode;
    // The duration field is in seconds for this AT command (proto >= 29).
    async_set_channel_value(channel, caller, group_id, eol, value,
                            duration_sec, false);
    result = true;
  });

  return result;
}

bool supla_device_channels::action_set_relay_parameters(
    const supla_caller &caller, int channel_id, int group_id, unsigned char eol,
    const supla_action_mode_parameters *params) {
  if (!params) {
    return false;
  }

  bool result = false;
  access_channel(channel_id, [&](supla_device_channel *channel) -> void {
    if (!supla_weekly_schedule_is_relay_function(channel->get_func()) ||
        params->get_duration_sec()) {
      return;
    }

    unsigned char mode = params->get_mode();
    unsigned _supla_int64_t flags = channel->get_flags();
    bool supported = false;
    switch (mode) {
      case SUPLA_RELAY_MODE_NOT_SET:
        supported = flags & SUPLA_CHANNEL_FLAG_RELAY_MODE_NOT_SET_SUPPORTED;
        break;
      case SUPLA_RELAY_MODE_START_ON:
      case SUPLA_RELAY_MODE_START_OFF:
        supported = flags & SUPLA_CHANNEL_FLAG_RELAY_MODE_START_SUPPORTED;
        break;
      case SUPLA_RELAY_MODE_FORCED_ON:
      case SUPLA_RELAY_MODE_FORCED_OFF:
        supported = flags & SUPLA_CHANNEL_FLAG_RELAY_MODE_FORCED_SUPPORTED;
        break;
      case SUPLA_RELAY_MODE_AUTOMATIC:
        supported = flags & SUPLA_CHANNEL_FLAG_RELAY_MODE_AUTOMATIC_SUPPORTED;
        break;
    }

    if (!supported) {
      return;
    }

    char value[SUPLA_CHANNELVALUE_SIZE] = {};
    ((TRelayChannel_Value *)value)->RelayMode = mode;
    async_set_channel_value(channel, caller, group_id, eol, value, 0, false);
    result = true;
  });

  return result;
}

bool supla_device_channels::hp_action(
    int channel_id, bool *function_match,
    function<bool(supla_device_channel *, TSD_DeviceCalCfgRequest *req)>
        on_calcfg) {
  bool result = false;

  access_channel(channel_id,
                 [&function_match, &result, on_calcfg,
                  this](supla_device_channel *channel) -> void {
                   if (channel->get_func() ==
                       SUPLA_CHANNELFNC_THERMOSTAT_HEATPOL_HOMEPLUS) {
                     *function_match = true;

                     TSD_DeviceCalCfgRequest req = {};
                     req.ChannelNumber = channel->get_channel_number();

                     if (device && on_calcfg(channel, &req) &&
                         device->send_calcfg_request(&req)) {
                       result = true;
                     }
                   }
                 });

  return result;
}

bool supla_device_channels::action_switch_to_manual_mode(
    const supla_caller &caller, int channel_id, int group_id,
    unsigned char eol) {
  bool function_match = false;
  bool result = action_weekly_schedule_switch_to_mode(
      caller, channel_id, group_id, eol,
      SUPLA_RELAY_MODE_CMD_SWITCH_TO_MANUAL,
      SUPLA_BUTTON_MODE_CMD_SWITCH_TO_MANUAL, &function_match);

  if (function_match) {
    return result;
  }

  bool hp_match = false;
  result = hp_action(
      channel_id, &hp_match,
      [](supla_device_channel *channel, TSD_DeviceCalCfgRequest *req) -> bool {
        req->Command = SUPLA_THERMOSTAT_CMD_SET_MODE_NORMAL;
        req->Data[0] = 1;
        req->DataSize = 1;
        return true;
      });

  if (hp_match) {
    return result;
  }

  return action_hvac(caller, channel_id, group_id, eol, 0,
                     [&](supla_device_channel *channel,
                         supla_channel_hvac_value *value) -> bool {
                       value->clear();
                       value->switch_to_manual();
                       return true;
                     });
}

bool supla_device_channels::action_switch_to_program_mode(
    const supla_caller &caller, int channel_id, int group_id,
    unsigned char eol) {
  bool function_match = false;
  bool result = action_weekly_schedule_switch_to_mode(
      caller, channel_id, group_id, eol, SUPLA_RELAY_MODE_CMD_WEEKLY_SCHEDULE,
      SUPLA_BUTTON_MODE_CMD_WEEKLY_SCHEDULE, &function_match);

  if (function_match) {
    return result;
  }

  bool hp_match = false;
  result = hp_action(
      channel_id, &hp_match,
      [](supla_device_channel *channel, TSD_DeviceCalCfgRequest *req) -> bool {
        req->Command = SUPLA_THERMOSTAT_CMD_SET_MODE_AUTO;
        req->Data[0] = 1;
        req->DataSize = 1;
        return true;
      });

  if (hp_match) {
    return result;
  }

  return action_hvac(caller, channel_id, group_id, eol, 0,
                     [&](supla_device_channel *channel,
                         supla_channel_hvac_value *value) -> bool {
                       value->clear();
                       value->switch_to_program();
                       return true;
                     });
}

bool supla_device_channels::action_hvac_set_temperature(
    const supla_caller &caller, int channel_id, int group_id, unsigned char eol,
    const supla_action_hvac_setpoint_temperature *temperature) {
  if (!temperature) {
    return false;
  }

  bool hp_match = false;
  bool result = hp_action(
      channel_id, &hp_match,
      [temperature, this](supla_device_channel *channel,
                          TSD_DeviceCalCfgRequest *req) -> bool {
        req->Command = SUPLA_THERMOSTAT_CMD_SET_TEMPERATURE;
        req->DataSize = sizeof(TThermostatTemperatureCfg);

        TThermostatTemperatureCfg *cfg = (TThermostatTemperatureCfg *)req->Data;

        cfg->Index = TEMPERATURE_INDEX1;
        cfg->Temperature[0] = temperature->get_temperature();

        supla_channel_thermostat_extended_value *th =
            channel
                ->get_extended_value<supla_channel_thermostat_extended_value>(
                    false);
        if (th) {
          supla_channel_hp_thermostat_ev_decorator decorator(th);
          if (decorator.get_state_flags() & HP_STATUS_PROGRAMMODE) {
            // When setting the temperature, force switching to manual mode.
            if (device && device->send_calcfg_request(req)) {
              req->Command = SUPLA_THERMOSTAT_CMD_SET_MODE_NORMAL;
              req->Data[0] = 0;  // Do not force the power on
              req->DataSize = 1;
            }
          }
          delete th;
        }

        return true;
      });

  if (hp_match) {
    return result;
  }

  return action_hvac(
      caller, channel_id, group_id, eol, 0,
      [&](supla_device_channel *channel,
          supla_channel_hvac_value *value) -> bool {
        unsigned char mode = value->get_mode();
        value->clear();
        bool result = false;
        switch (channel->get_func()) {
          case SUPLA_CHANNELFNC_HVAC_THERMOSTAT_DIFFERENTIAL:
          case SUPLA_CHANNELFNC_HVAC_DOMESTIC_HOT_WATER:
            value->set_setpoint_temperature_heat(
                temperature->get_temperature());
            result = true;
            break;
          case SUPLA_CHANNELFNC_HVAC_THERMOSTAT: {
            supla_json_config *json_config = channel->get_json_config();
            if (json_config) {
              hvac_config hvac(json_config);
              TChannelConfig_HVAC raw = {};
              if (hvac.get_config(&raw)) {
                if (raw.Subfunction == SUPLA_HVAC_SUBFUNCTION_HEAT) {
                  value->set_setpoint_temperature_heat(
                      temperature->get_temperature());
                  result = true;
                } else if (raw.Subfunction == SUPLA_HVAC_SUBFUNCTION_COOL) {
                  value->set_setpoint_temperature_cool(
                      temperature->get_temperature());
                  result = true;
                }
              }
              delete json_config;
            }
          } break;
          case SUPLA_CHANNELFNC_HVAC_THERMOSTAT_HEAT_COOL: {
            if (mode == SUPLA_HVAC_MODE_COOL) {
              value->set_setpoint_temperature_cool(
                  temperature->get_temperature());
              result = true;
            } else {
              value->set_setpoint_temperature_heat(
                  temperature->get_temperature());
              result = true;
            }
          } break;
        }

        return result;
      });
}

bool supla_device_channels::action_hvac_set_temperatures(
    const supla_caller &caller, int channel_id, int group_id, unsigned char eol,
    const supla_action_hvac_setpoint_temperatures *temperatures) {
  if (!temperatures) {
    return false;
  }

  return action_hvac(
      caller, channel_id, group_id, eol, 0,
      [&](supla_device_channel *channel,
          supla_channel_hvac_value *value) -> bool {
        bool result = false;
        if (channel->get_func() == SUPLA_CHANNELFNC_HVAC_THERMOSTAT_HEAT_COOL) {
          value->clear();
          short temperature = 0;
          if (temperatures->get_heating_temperature(&temperature)) {
            value->set_setpoint_temperature_heat(temperature);
            result = true;
          }

          if (temperatures->get_cooling_temperature(&temperature)) {
            value->set_setpoint_temperature_cool(temperature);
            result = true;
          }
        }

        return result;
      });
}

void supla_device_channels::timer_arm(const supla_caller &caller,
                                      int channel_id, int group_id,
                                      unsigned char eol, unsigned char on,
                                      unsigned int duration_ms) {
  supla_device_channel *channel = find_channel(channel_id);
  char value[SUPLA_CHANNELVALUE_SIZE] = {};

  if (channel) {
    switch (channel->get_func()) {
      case SUPLA_CHANNELFNC_POWERSWITCH:
      case SUPLA_CHANNELFNC_LIGHTSWITCH:
      case SUPLA_CHANNELFNC_STAIRCASETIMER:
        value[0] = on ? 1 : 0;
        break;
      case SUPLA_CHANNELFNC_HVAC_THERMOSTAT:
      case SUPLA_CHANNELFNC_HVAC_THERMOSTAT_HEAT_COOL:
      case SUPLA_CHANNELFNC_HVAC_DOMESTIC_HOT_WATER: {
        supla_channel_hvac_value *hvac_value =
            channel->get_value<supla_channel_hvac_value>();
        if (hvac_value) {
          if (on) {
            hvac_value->turn_on();
          } else {
            hvac_value->turn_off();
          }
          hvac_value->get_raw_value(value);
          delete hvac_value;
        } else {
          return;
        }
      } break;
      default:
        return;
    }
  }

  async_set_channel_value(channel, caller, group_id, eol, value, duration_ms);
}

supla_json_config *supla_device_channels::get_json_config(int channel_id) {
  supla_json_config *result = nullptr;
  access_channel(channel_id, [&result](supla_device_channel *channel) -> void {
    result = channel->get_json_config();
  });

  return result;
}

unsigned int supla_device_channels::get_value_validity_time_left_msec(void) {
  unsigned int result = 0;
  for_each(
      [&result](supla_device_channel *channel, bool *will_continue) -> void {
        unsigned int time = channel->get_value_validity_time_left_msec();
        if (time > result) {
          result = time;
        }
      });
  return result;
}

void supla_device_channels::on_related_sensor_value_changed(
    int control_channel_id, int sensor_id, bool is_open) {
  supla_json_config *config = nullptr;
  access_channel(control_channel_id,
                 [&config](supla_device_channel *channel) -> void {
                   switch (channel->get_func()) {
                     case SUPLA_CHANNELFNC_CONTROLLINGTHEGATE:
                     case SUPLA_CHANNELFNC_CONTROLLINGTHEGARAGEDOOR:
                       config = channel->get_json_config();
                       break;
                   }
                 });

  if (config) {
    controlling_the_gate_config *gcfg = new controlling_the_gate_config(config);
    if (gcfg->is_active_state_verification_method_enabled()) {
      supla_action_gate_openclose::cancel_tasks(
          device->get_user_id(), device->get_id(), control_channel_id, is_open);
    }
    delete gcfg;
    delete config;
  }
}

vector<supla_channel_fragment> supla_device_channels::get_fragments(void) {
  vector<supla_channel_fragment> result;
  result.reserve(channels.size());

  for_each(
      [&result](supla_device_channel *channel, bool *will_continue) -> void {
        supla_channel_fragment f;
        f = channel;
        result.push_back(f);
      });

  return result;
}

void supla_device_channels::send_configs_to_device(
    std::function<void(supla_device *)> on_finished) {
  channel_config_sync_coordinator.start(&channels, on_finished);
}

void supla_device_channels::on_set_channel_config_result(
    TSDS_SetChannelConfigResult *result) {
  channel_config_sync_coordinator.on_set_channel_config_result(result);
}

void supla_device_channels::iterate(void) {
  channel_config_sync_coordinator.iterate();
  // Registration replay and its results belong to this same connection thread.
  // Keep pending pushes until replay completes so their ACKs cannot satisfy it.
  if (!channel_config_sync_coordinator.is_finished()) return;
  for (auto channel : channels) {
    channel->publish_pending_config();
  }
}

unsigned _supla_int64_t
supla_device_channels::channel_config_batch_time_left_usec(void) {
  return channel_config_sync_coordinator.time_left_usec();
}
