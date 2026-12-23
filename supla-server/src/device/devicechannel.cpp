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

#include "devicechannel.h"

#include <assert.h>
#include <string.h>

#include <memory>
#include <mutex>
#include <vector>

#include "analyzer/data_analyzer_factory.h"
#include "db/database.h"
#include "device.h"
#include "device/device_dao.h"
#include "device/extended_value/channel_em_extended_value.h"
#include "device/extended_value/channel_extended_value_factory.h"
#include "device/value/channel_hvac_value.h"
#include "device/value/channel_value_factory.h"
#include "jsonconfig/channel/action_trigger_config.h"
#include "jsonconfig/channel/container_config.h"
#include "jsonconfig/channel/electricity_meter_config.h"
#include "jsonconfig/channel/hvac_config.h"
#include "jsonconfig/channel/impulse_counter_config.h"
#include "jsonconfig/channel/power_switch_config.h"
#include "jsonconfig/channel/roller_shutter_config.h"
#include "jsonconfig/channel/valve_config.h"
#include "jsonconfig/channel/weekly_schedule_config.h"
#include "jsonconfig/device/device_json_config.h"
#include "lck.h"
#include "mqtt/mqtt_client_suite.h"
#include "suplan/server_peer_transport.h"
#include "user/channel_relation_index.h"
#include "user/user.h"
#include "user/virtualchannel.h"
#include "value/channel_openclosed_value.h"
#include "vbt/value_based_triggers.h"

using std::function;
using std::list;
using std::shared_ptr;
using std::vector;

supla_device_channel::supla_device_channel(
    supla_device *device, int id, unsigned char channel_number, int type,
    int func, int param1, int param2, int param3, int param4,
    const char *text_param1, const char *text_param2, const char *text_param3,
    bool hidden, unsigned _supla_int64_t flags,
    const char value[SUPLA_CHANNELVALUE_SIZE],
    unsigned _supla_int_t validity_time_sec,
    supla_abstract_channel_extended_value *extended_value,
    const char *user_config, const char *properties, supla_channel_state *state)
    : supla_abstract_common_channel_properties(),
      id(id),
      channel_number(channel_number),
      type(type),
      param2(param2),
      param3(param3),
      param4(param4),
      hidden(hidden) {
  lck = lck_init();
  this->device = device;
  this->func = func;
  this->param1 = param1;
  this->text_param1 = text_param1 ? strndup(text_param1, 255) : nullptr;
  this->text_param2 = text_param2 ? strndup(text_param2, 255) : nullptr;
  this->text_param3 = text_param3 ? strndup(text_param3, 255) : nullptr;
  this->flags = flags;
  this->init_flags = flags;
  availability_status.set_offline(
      flags & SUPLA_CHANNEL_FLAG_OFFLINE_DURING_REGISTRATION);
  this->extended_value = extended_value;
  this->logger_purpose_extended_value = nullptr;
  this->value_valid_to.tv_sec = 0;
  this->value_valid_to.tv_usec = 0;
  this->json_config = nullptr;
  this->state = nullptr;
  this->data_analyzer = nullptr;
  this->state = state;

  if (validity_time_sec > 0) {
    stream_has_expiry = true;
    gettimeofday(&value_valid_to, nullptr);
    value_valid_to.tv_sec += validity_time_sec;
  }

  memcpy(this->value, value, SUPLA_CHANNELVALUE_SIZE);

  supla_json_config *json_config = new supla_json_config(nullptr);
  if (json_config) {
    json_config->set_properties(properties);
    json_config->set_user_config(user_config);
    set_json_config(json_config);
  }

  data_analyzer = supla_data_analyzer_factory::new_analyzer(id, func);
}

supla_device_channel::~supla_device_channel() {
  set_extended_value(nullptr);

  if (this->text_param1) {
    free(this->text_param1);
    this->text_param1 = nullptr;
  }

  if (this->text_param2) {
    free(this->text_param2);
    this->text_param2 = nullptr;
  }

  if (this->text_param3) {
    free(this->text_param3);
    this->text_param3 = nullptr;
  }

  if (json_config) {
    delete json_config;
  }

  if (logger_purpose_extended_value) {
    delete logger_purpose_extended_value;
    logger_purpose_extended_value = nullptr;
  }

  if (state) {
    delete state;
  }

  if (data_analyzer) {
    delete data_analyzer;
  }

  lck_free(lck);
}

// static
void supla_device_channel::get_defaults(int type, int func, int *param1,
                                        int *param2) {
  *param1 = 0;
  *param2 = 0;

  if (type == SUPLA_CHANNELTYPE_DIGIGLASS) {
    *param1 = 7;
    *param2 = 60;  // 1:00
  }

  switch (func) {
    case SUPLA_CHANNELFNC_CONTROLLINGTHEGATEWAYLOCK:
    case SUPLA_CHANNELFNC_CONTROLLINGTHEDOORLOCK:
      *param1 = 6000;
      break;
    case SUPLA_CHANNELFNC_CONTROLLINGTHEGARAGEDOOR:
    case SUPLA_CHANNELFNC_CONTROLLINGTHEGATE:
      *param1 = 500;
      break;
  }
}

// static
void supla_device_channel::trim_alt_icon_index(int func,
                                               unsigned char *alt_icon) {
  if (!alt_icon) {
    return;
  }

  int max = 0;

  switch (func) {
    case SUPLA_CHANNELFNC_STAIRCASETIMER:
    case SUPLA_CHANNELFNC_DIGIGLASS_VERTICAL:
    case SUPLA_CHANNELFNC_DIGIGLASS_HORIZONTAL:
    case SUPLA_CHANNELFNC_ELECTRICITY_METER:
    case SUPLA_CHANNELFNC_SEPTIC_TANK:
      max = 1;
      break;
    case SUPLA_CHANNELFNC_LIGHTSWITCH:
    case SUPLA_CHANNELFNC_CONTROLLINGTHEGATE:
    case SUPLA_CHANNELFNC_OPENINGSENSOR_GATE:
      max = 2;
      break;
    case SUPLA_CHANNELFNC_HVAC_THERMOSTAT:
    case SUPLA_CHANNELFNC_THERMOSTAT_HEATPOL_HOMEPLUS:
    case SUPLA_CHANNELFNC_ALARMARMAMENTSENSOR:
    case SUPLA_CHANNELFNC_CONTAINER:
    case SUPLA_CHANNELFNC_WATER_TANK:
      max = 3;
      break;
    case SUPLA_CHANNELFNC_MOTION_SENSOR:
      max = 4;
      break;
    case SUPLA_CHANNELFNC_HEATORCOLDSOURCESWITCH:
      max = 5;
      break;
    case SUPLA_CHANNELFNC_POWERSWITCH:
    case SUPLA_CHANNELFNC_THERMOMETER:
    case SUPLA_CHANNELFNC_HUMIDITYANDTEMPERATURE:
      max = 7;
      break;
    case SUPLA_CHANNELFNC_BINARY_SENSOR:
      max = 9;
      break;
    case SUPLA_CHANNELFNC_GENERAL_PURPOSE_METER:
      max = 14;
      break;
    case SUPLA_CHANNELFNC_GENERAL_PURPOSE_MEASUREMENT:
    case SUPLA_CHANNELFNC_ACTIONTRIGGER:
      max = 45;
      break;
  }

  if (*alt_icon > max) {
    *alt_icon = 0;
  }
}

// static
int supla_device_channel::func_list_filter(int func_list, int type) {
  switch (type) {
    case SUPLA_CHANNELTYPE_ACTIONTRIGGER:
      func_list = 0;
      break;
  }

  return func_list;
}

void supla_device_channel::lock(void) { lck_lock(lck); }

void supla_device_channel::unlock(void) { lck_unlock(lck); }

std::mutex &supla_device_channel::get_config_mutex() { return config_mutex; }

int supla_device_channel::get_id(void) { return id; }

int supla_device_channel::get_device_id(void) { return get_device()->get_id(); }

unsigned char supla_device_channel::get_channel_number(void) {
  return channel_number;
}

int supla_device_channel::get_func(void) {
  lock();
  int result = func;
  unlock();
  return result;
}

supla_device *supla_device_channel::get_device() { return device; }

supla_user *supla_device_channel::get_user(void) {
  return device ? device->get_user() : nullptr;
}

int supla_device_channel::get_user_id(void) {
  supla_user *user = get_user();
  if (user) {
    return user->getUserID();
  }

  return 0;
}

void supla_device_channel::set_func(int func) {
  lock();
  bool changed = this->func != func;
  if (changed) {
    this->func = func;

    if (data_analyzer) {
      delete data_analyzer;
      data_analyzer = supla_data_analyzer_factory::new_analyzer(id, func);
    }
  }
  unlock();
  if (changed && get_user())
    get_user()->get_suplan_peers()->stream_access_changed();
}

int supla_device_channel::get_type(void) { return type; }

int supla_device_channel::get_param1(void) {
  lock();
  int result = param1;
  unlock();
  return result;
}

int supla_device_channel::get_param2(void) { return param2; }

int supla_device_channel::get_param3(void) { return param3; }

int supla_device_channel::get_param4(void) { return param4; }

bool supla_device_channel::is_hidden(void) { return hidden; }

unsigned _supla_int64_t supla_device_channel::get_flags() {
  lock();
  unsigned _supla_int64_t result = flags;
  unlock();
  return result;
}

void supla_device_channel::add_init_flags(unsigned _supla_int64_t flags) {
  if ((init_flags | flags) != init_flags) {
    init_flags |= flags;
    lock();
    this->flags |= flags;
    this->init_flags |= flags;
    unlock();

    database *db = new database();

    if (db) {
      if (db->connect() == true) {
        db->update_channel_flags(get_id(), get_user_id(), init_flags);
      }
      delete db;
      db = nullptr;
    }
    if (get_user()) get_user()->get_suplan_peers()->stream_dirty(get_id());
  }
}

const char *supla_device_channel::get_text_param1(void) { return text_param1; }

const char *supla_device_channel::get_text_param2(void) { return text_param2; }

const char *supla_device_channel::get_text_param3(void) { return text_param3; }

supla_channel_availability_status supla_device_channel::get_availability_status(
    void) {
  lock();
  supla_channel_availability_status result = availability_status;

  if (result.is_offline() &&
      (value_valid_to.tv_sec > 0 || value_valid_to.tv_usec)) {
    struct timeval now;
    gettimeofday(&now, nullptr);

    if (!(now.tv_sec * 1000000LL + now.tv_usec) -
            (value_valid_to.tv_sec * 1000000LL + value_valid_to.tv_usec) >
        0) {
      result.set_offline(false);
    }
  }
  unlock();

  return result;
}

bool supla_device_channel::set_availability_status(
    supla_channel_availability_status status, bool raise_change_event) {
  bool result = false;
  lock();
  supla_channel_availability_status old = availability_status;
  if (availability_status != status) {
    availability_status = status;
    result = true;
  }
  unlock();

  if (result) {
    if (device->get_channels()) {
      device->get_channels()->on_diagnostic_availability_changed(sub_device_id);
    }
    if (get_user()) get_user()->get_suplan_peers()->stream_dirty(get_id());
    if (raise_change_event) {
      on_value_changed(nullptr, nullptr, true, false);
    }

    get_user()->get_value_based_triggers()->on_value_changed(
        supla_caller(ctChannel, get_id()), get_id(), &old, &status);
  }

  return result;
}

void supla_device_channel::get_value(char value[SUPLA_CHANNELVALUE_SIZE]) {
  lock();
  memcpy(value, this->value, SUPLA_CHANNELVALUE_SIZE);
  unlock();
}

void supla_device_channel::get_stream_value(TDS_SuplaDeviceChannel_E *out,
                                             bool *has_expiry,
                                             int64_t *remaining_usec) {
  lock();
  *out = {};
  out->Number = 0xFF;
  out->Type = type;
  out->Default = func;
  out->Flags = flags;
  memcpy(out->value, value, sizeof(out->value));
  out->Offline = availability_status.get_proto_offline();
  *has_expiry = stream_has_expiry;
  struct timeval now;
  gettimeofday(&now, nullptr);
  *remaining_usec = (value_valid_to.tv_sec - now.tv_sec) * 1000000LL +
                    value_valid_to.tv_usec - now.tv_usec;
  if (*has_expiry) {
    if (*remaining_usec <= 0) out->Offline = 1;
    else if (out->Offline == 1) out->Offline = 0;
    out->ValueValidityTimeSec = *remaining_usec > 0
                                   ? (*remaining_usec + 999999) / 1000000 : 0;
  }
  unlock();
}

unsigned _supla_int_t supla_device_channel::get_value_validity_time_sec(void) {
  unsigned _supla_int_t result = 0;
  lock();
  result = supla_virtual_channel::get_value_validity_time_sec(value_valid_to);
  unlock();
  return result;
}

supla_abstract_channel_extended_value *
supla_device_channel::_get_extended_value(bool for_data_logger_purposes) {
  supla_abstract_channel_extended_value *result = nullptr;
  lock();

  if (for_data_logger_purposes) {
    result =
        get_availability_status().is_online() && logger_purpose_extended_value
            ? logger_purpose_extended_value->copy()
            : nullptr;
  } else {
    result = extended_value ? extended_value->copy() : nullptr;
  }

  unlock();
  return result;
}

void supla_device_channel::get_double(double *value) {
  if (value == nullptr) return;

  char current_value[SUPLA_CHANNELVALUE_SIZE] = {};
  get_value(current_value);

  switch (type) {
    case SUPLA_CHANNELTYPE_BINARYSENSOR:
    case SUPLA_CHANNELTYPE_SENSORNC:
      *value = current_value[0] == 1 ? 1 : 0;
      break;
    case SUPLA_CHANNELTYPE_THERMOMETER:
    case SUPLA_CHANNELTYPE_THERMOMETERDS18B20:
    case SUPLA_CHANNELTYPE_DISTANCESENSOR:
    case SUPLA_CHANNELTYPE_WINDSENSOR:
    case SUPLA_CHANNELTYPE_PRESSURESENSOR:
    case SUPLA_CHANNELTYPE_RAINSENSOR:
    case SUPLA_CHANNELTYPE_WEIGHTSENSOR:
      memcpy(value, current_value, sizeof(double));
      break;
    default:
      *value = 0;
  }
}

void supla_device_channel::get_char(char *value) {
  if (value == nullptr) return;

  char current_value[SUPLA_CHANNELVALUE_SIZE] = {};
  get_value(current_value);

  switch (get_func()) {
    case SUPLA_CHANNELFNC_THERMOSTAT_HEATPOL_HOMEPLUS: {
      TThermostat_Value *tv = (TThermostat_Value *)current_value;
      *value = tv->IsOn;
    } break;
    default:
      *value = current_value[0];
      break;
  }
}

channel_reference_encoding supla_device_channel::device_reference_encoding() {
  return device &&
                 device->get_protocol_version() >=
                     SUPLA_SUPLAN_MIN_PROTO_VERSION &&
                 (device->get_flags() & SUPLA_DEVICE_FLAG_SUPLAN_SUPPORTED)
             ? channel_reference_encoding::server_channel_id
             : channel_reference_encoding::device_channel_number;
}

bool supla_device_channel::get_config(TSD_ChannelConfig *config,
                                      unsigned char config_type,
                                      unsigned _supla_int_t flags) {
  // Config producers update the existing cache. Serialization never reads DB.
  std::lock_guard<supla_device_channel> guard(*this);
  supla_abstract_common_channel_properties::get_config(
      config->Config, &config->ConfigSize, config_type, flags,
      device_reference_encoding(), true);

  if (get_type() == SUPLA_CHANNELTYPE_HVAC &&
      config_type == SUPLA_CONFIG_TYPE_DEFAULT && !config->ConfigSize) {
    std::unique_ptr<supla_json_config> current(get_json_config());
    hvac_config hvac(current.get());
    for (size_t field = 0; field < 6; ++field) {
      if (hvac.reference(field)) return false;
    }
  }
  config->Func = get_func();
  config->ChannelNumber = get_channel_number();
  config->ConfigType = config_type;
  return true;
}

void supla_device_channel::set_json_config(supla_json_config *json_config) {
  lock();

  if (this->json_config) {
    delete this->json_config;
  }

  this->json_config = json_config;
  if (json_config && type == SUPLA_CHANNELTYPE_ELECTRICITY_METER) {
    electricity_meter_config *config =
        new electricity_meter_config(json_config);
    this->flags |= config->get_channel_user_flags();
    delete config;
  }

  unlock();
}

void supla_device_channel::db_set_properties(supla_json_config *config) {
  if (config) {
    supla_mariadb_access_provider dba;
    supla_device_dao dao(&dba);
    dao.set_channel_properties(get_user_id(), get_id(), config);
  }
}

void supla_device_channel::db_set_params(int param1, int param2, int param3,
                                         int param4) {
  database *db = new database();

  if (db) {
    if (db->connect() == true) {
      db->update_channel_params(get_id(), get_user_id(), param1, param2, param3,
                                param4);
    }
    delete db;
    db = nullptr;
  }
}

void supla_device_channel::set_action_trigger_config(
    unsigned int capabilities, int related_channel_id,
    unsigned int disables_local_operation) {
  if (type != SUPLA_CHANNELTYPE_ACTIONTRIGGER) {
    return;
  }

  lock();
  action_trigger_config *at_config = new action_trigger_config(json_config);
  if (at_config) {
    if (!json_config) {
      json_config = at_config;
    }

    bool at_config_changed = at_config->set_capabilities(capabilities);

    if (at_config->set_caps_that_disables_local_operation(
            disables_local_operation)) {
      at_config_changed = true;
    }

    if (at_config_changed) {
      db_set_properties(at_config);
    }

    if (related_channel_id != get_param1()) {
      lock();
      param1 = related_channel_id;
      unlock();
      db_set_params(related_channel_id, param2, param3, param4);
    }

    if (at_config != json_config) {
      delete at_config;
      at_config = nullptr;
    }
  }
  unlock();
}

bool supla_device_channel::set_value(
    const char value[SUPLA_CHANNELVALUE_SIZE],
    const unsigned _supla_int_t *validity_time_sec,
    supla_channel_availability_status *status) {
  lock();

  if ((!status || status->is_offline()) && availability_status.is_offline()) {
    unlock();
    return false;
  }

  if (validity_time_sec == nullptr &&
      (value_valid_to.tv_usec || value_valid_to.tv_sec)) {
    struct timeval now;
    gettimeofday(&now, nullptr);

    if ((value_valid_to.tv_sec * 1000000LL + value_valid_to.tv_usec) -
            (now.tv_sec * 1000000LL + now.tv_usec) >
        0) {
      unlock();
      return false;
    }

    value_valid_to.tv_sec = 0;
    value_valid_to.tv_usec = 0;
  }

  supla_abstract_channel_value *old_value = _get_value();
  memcpy(this->value, value, SUPLA_CHANNELVALUE_SIZE);
  supla_abstract_channel_value *new_value = _get_value();

  new_value->apply_channel_properties(
      type, get_device()->get_connection()->get_protocol_version(), param1,
      param2, param3, param4, json_config);

  new_value->get_raw_value(this->value);

  if (validity_time_sec) {
    stream_has_expiry = *validity_time_sec > 0;
    gettimeofday(&value_valid_to, nullptr);
    value_valid_to.tv_sec += (*validity_time_sec);
  } else {
    stream_has_expiry = false;
  }

  bool significant_change = false;
  bool differ = new_value->is_differ(old_value, &significant_change);

  if (status && set_availability_status(*status, false)) {
    differ = true;
    significant_change = true;
  }

  if (data_analyzer) {
    data_analyzer->add_sample(new_value, json_config);
  }

  unlock();

  if (get_user()) get_user()->get_suplan_peers()->stream_dirty(get_id());

  if (differ || validity_time_sec) {
    char current_value[SUPLA_CHANNELVALUE_SIZE] = {};
    new_value->get_raw_value(current_value);

    supla_mariadb_access_provider dba;
    supla_device_dao dao(&dba);
    dao.update_channel_value(get_id(), get_user_id(), current_value,
                             validity_time_sec ? *validity_time_sec : 0);
  }

  supla_abstract_channel_extended_value *eval = new_value->convert2extended(
      json_config, func, &logger_purpose_extended_value);

  if (eval) {
    set_extended_value(nullptr, eval);
  }

  if (differ) {
    on_value_changed(old_value, new_value, significant_change, eval != nullptr);
  }

  if (new_value) {
    delete new_value;
  }

  if (old_value) {
    delete old_value;
  }

  return differ;
}

void supla_device_channel::on_value_changed(
    supla_abstract_channel_value *old_value,
    supla_abstract_channel_value *new_value, bool significant_change,
    bool convertible2extended) {
  switch (get_func()) {
    case SUPLA_CHANNELFNC_OPENINGSENSOR_GARAGEDOOR:
    case SUPLA_CHANNELFNC_OPENINGSENSOR_GATE:
      if (get_param1()) {
        shared_ptr<supla_device> rel_device =
            get_device()->get_user()->get_device(device->get_user_id(), 0,
                                                 get_param1());
        if (rel_device) {
          rel_device->get_channels()->on_related_sensor_value_changed(
              get_param1(), get_id(), value[0] == 0);
        }
      }
      break;
  }

  auto *old_hvac = dynamic_cast<supla_channel_hvac_value *>(old_value);
  auto *new_hvac = dynamic_cast<supla_channel_hvac_value *>(new_value);
  if (new_hvac && new_hvac->get_opening_percentage() >= 0 &&
      (!old_hvac || old_hvac->get_opening_percentage() < 0)) {
    supla_mqtt_client_suite::globalInstance()->onDeviceSettingsChanged(
        get_user_id(), get_device()->get_id());
  }

  get_device()->get_user()->on_channel_value_changed(
      supla_caller(ctChannel, get_id()), get_device()->get_id(), get_id(),
      false, significant_change);

  if (convertible2extended) {
    get_device()->get_user()->on_channel_value_changed(
        supla_caller(ctChannel, get_id()), get_device()->get_id(), get_id(),
        true);
  }

  if (old_value && new_value) {
    get_device()->get_user()->get_value_based_triggers()->on_value_changed(
        supla_caller(ctChannel, get_id()), get_id(), old_value, new_value);
  }
}

void supla_device_channel::on_extended_value_changed(
    supla_abstract_channel_extended_value *old_value,
    supla_abstract_channel_extended_value *new_value) {
  get_device()->get_user()->get_value_based_triggers()->on_value_changed(
      supla_caller(ctChannel, get_id()), get_id(), old_value, new_value);
}

void supla_device_channel::set_extended_value(
    TSuplaChannelExtendedValue *ev,
    supla_abstract_channel_extended_value *new_value) {
  lock();

  supla_abstract_channel_extended_value *old_value = extended_value;

  if (ev) {
    new_value = supla_abstract_channel_extended_value_factory::new_value(
        ev, text_param1, param2, get_user());
    supla_channel_em_extended_value *em =
        dynamic_cast<supla_channel_em_extended_value *>(new_value);

    if (em) {
      electricity_meter_config *config =
          new electricity_meter_config(json_config);

      if (config->update_available_counters(em)) {
        db_set_properties(config);
      }

      if (!config->should_be_added_to_history()) {
        if (logger_purpose_extended_value) {
          delete logger_purpose_extended_value;
        }

        logger_purpose_extended_value = em->copy();
      }

      {
        TElectricityMeter_ExtendedValue_V3 em_ev;
        if (em->get_raw_value(&em_ev)) {
          config->add_initial_values(flags, &em_ev);

          delete em;
          em = new supla_channel_em_extended_value(&em_ev, text_param1, param2);
          new_value = em;
        }
      }

      if (config->should_be_added_to_history()) {
        if (logger_purpose_extended_value) {
          delete logger_purpose_extended_value;
        }

        logger_purpose_extended_value = em->copy();
      }

      delete config;
    }
  }

  extended_value = new_value;

  if (new_value) {
    if (data_analyzer) {
      data_analyzer->add_sample(flags, json_config, new_value);
    }
  }

  if (new_value &&
      (!old_value || (old_value && new_value->is_differ(old_value)))) {
    new_value =
        new_value
            ->copy();  // We create a copy to save the data to the database or
                       // call on_extended_value_changed after leaving the lock
  } else {
    new_value = nullptr;
  }

  unlock();

  if (new_value) {  // That means there are differences
    supla_mariadb_access_provider dba;
    supla_device_dao dao(&dba);
    dao.update_channel_extended_value(get_id(), get_user_id(), new_value);

    if (old_value) {
      on_extended_value_changed(old_value, new_value);
    }

    delete new_value;  // This is a copy of the new value
  }

  if (old_value) {
    delete old_value;
  }
}

void supla_device_channel::set_extended_value(TSuplaChannelExtendedValue *ev) {
  set_extended_value(ev, nullptr);
}

void supla_device_channel::for_each(
    bool any_device,
    function<void(supla_abstract_common_channel_properties *, bool *)>
        on_channel_properties) {
  get_device()->get_channels()->for_each(
      [on_channel_properties](supla_device_channel *channel,
                              bool *will_continue) -> void {
        on_channel_properties(channel, will_continue);
      });

  if (any_device && get_user()) {
    get_user()->get_devices()->for_each(
        [this, on_channel_properties](shared_ptr<supla_device> device,
                                      bool *will_continue) -> void {
          if (device->get_id() != get_device_id()) {
            device->get_channels()->for_each(
                [on_channel_properties](supla_device_channel *channel,
                                        bool *will_continue) -> void {
                  on_channel_properties(channel, will_continue);
                });
          }
        });
  }
}

unsigned char supla_device_channel::get_protocol_version(void) {
  if (get_device() && get_device()->get_connection()) {
    return get_device()->get_connection()->get_protocol_version();
  }

  return 0;
}

void supla_device_channel::assign_rgbw_value(
    char value[SUPLA_CHANNELVALUE_SIZE], int color, char color_brightness,
    char brightness, char on_off, char command, char white_temperature) {
  int func = get_func();

  if (func == SUPLA_CHANNELFNC_DIMMER || func == SUPLA_CHANNELFNC_DIMMER_CCT ||
      func == SUPLA_CHANNELFNC_DIMMER_CCT_AND_RGB ||
      func == SUPLA_CHANNELFNC_DIMMERANDRGBLIGHTING) {
    if (brightness < 0 || brightness > 100) brightness = 0;

    value[0] = brightness;
  }

  if (func == SUPLA_CHANNELFNC_RGBLIGHTING ||
      func == SUPLA_CHANNELFNC_DIMMERANDRGBLIGHTING ||
      func == SUPLA_CHANNELFNC_DIMMER_CCT_AND_RGB) {
    if (color_brightness < 0 || color_brightness > 100) color_brightness = 0;

    value[1] = color_brightness;
    value[2] = (char)((color & 0x000000FF));
    value[3] = (char)((color & 0x0000FF00) >> 8);
    value[4] = (char)((color & 0x00FF0000) >> 16);
  }

  if (on_off) {
    switch (get_func()) {
      case SUPLA_CHANNELFNC_DIMMERANDRGBLIGHTING:
      case SUPLA_CHANNELFNC_DIMMER_CCT_AND_RGB:
        on_off = RGBW_COLOR_ONOFF | RGBW_BRIGHTNESS_ONOFF;
        break;
      case SUPLA_CHANNELFNC_RGBLIGHTING:
        on_off = RGBW_COLOR_ONOFF;
        break;
      default:
        on_off = RGBW_BRIGHTNESS_ONOFF;
        break;
    }
  }

  value[5] = on_off;
  value[6] = command;

  if (func == SUPLA_CHANNELFNC_DIMMER_CCT ||
      func == SUPLA_CHANNELFNC_DIMMER_CCT_AND_RGB) {
    value[7] = white_temperature;
  }
}

bool supla_device_channel::is_value_writable(void) {
  switch (get_func()) {
    case SUPLA_CHANNELFNC_CONTROLLINGTHEGATEWAYLOCK:
    case SUPLA_CHANNELFNC_CONTROLLINGTHEGATE:
    case SUPLA_CHANNELFNC_CONTROLLINGTHEGARAGEDOOR:
    case SUPLA_CHANNELFNC_CONTROLLINGTHEDOORLOCK:
    case SUPLA_CHANNELFNC_CONTROLLINGTHEROLLERSHUTTER:
    case SUPLA_CHANNELFNC_CONTROLLINGTHEROOFWINDOW:
    case SUPLA_CHANNELFNC_CONTROLLINGTHEFACADEBLIND:
    case SUPLA_CHANNELFNC_TERRACE_AWNING:
    case SUPLA_CHANNELFNC_PROJECTOR_SCREEN:
    case SUPLA_CHANNELFNC_CURTAIN:
    case SUPLA_CHANNELFNC_VERTICAL_BLIND:
    case SUPLA_CHANNELFNC_ROLLER_GARAGE_DOOR:
    case SUPLA_CHANNELFNC_POWERSWITCH:
    case SUPLA_CHANNELFNC_LIGHTSWITCH:
    case SUPLA_CHANNELFNC_DIMMER:
    case SUPLA_CHANNELFNC_RGBLIGHTING:
    case SUPLA_CHANNELFNC_DIMMERANDRGBLIGHTING:
    case SUPLA_CHANNELFNC_DIMMER_CCT_AND_RGB:
    case SUPLA_CHANNELFNC_DIMMER_CCT:
    case SUPLA_CHANNELFNC_STAIRCASETIMER:
    case SUPLA_CHANNELFNC_VALVE_OPENCLOSE:
    case SUPLA_CHANNELFNC_VALVE_PERCENTAGE:
    case SUPLA_CHANNELFNC_DIGIGLASS_VERTICAL:
    case SUPLA_CHANNELFNC_DIGIGLASS_HORIZONTAL:
      return true;
  }

  return false;
}

bool supla_device_channel::is_char_value_writable(void) {
  switch (get_func()) {
    case SUPLA_CHANNELFNC_CONTROLLINGTHEGATEWAYLOCK:
    case SUPLA_CHANNELFNC_CONTROLLINGTHEGATE:
    case SUPLA_CHANNELFNC_CONTROLLINGTHEGARAGEDOOR:
    case SUPLA_CHANNELFNC_CONTROLLINGTHEDOORLOCK:
    case SUPLA_CHANNELFNC_CONTROLLINGTHEROLLERSHUTTER:
    case SUPLA_CHANNELFNC_CONTROLLINGTHEROOFWINDOW:
    case SUPLA_CHANNELFNC_CONTROLLINGTHEFACADEBLIND:
    case SUPLA_CHANNELFNC_TERRACE_AWNING:
    case SUPLA_CHANNELFNC_PROJECTOR_SCREEN:
    case SUPLA_CHANNELFNC_CURTAIN:
    case SUPLA_CHANNELFNC_VERTICAL_BLIND:
    case SUPLA_CHANNELFNC_ROLLER_GARAGE_DOOR:
    case SUPLA_CHANNELFNC_POWERSWITCH:
    case SUPLA_CHANNELFNC_LIGHTSWITCH:
    case SUPLA_CHANNELFNC_STAIRCASETIMER:
    case SUPLA_CHANNELFNC_THERMOMETER:
    case SUPLA_CHANNELFNC_THERMOSTAT_HEATPOL_HOMEPLUS:
    case SUPLA_CHANNELFNC_VALVE_OPENCLOSE:
    case SUPLA_CHANNELFNC_VALVE_PERCENTAGE:
      return true;
  }

  return false;
}

bool supla_device_channel::is_rgbw_value_writable(void) {
  switch (get_func()) {
    case SUPLA_CHANNELFNC_DIMMER:
    case SUPLA_CHANNELFNC_RGBLIGHTING:
    case SUPLA_CHANNELFNC_DIMMERANDRGBLIGHTING:
    case SUPLA_CHANNELFNC_DIMMER_CCT_AND_RGB:
    case SUPLA_CHANNELFNC_DIMMER_CCT:
      return 1;

      break;
  }

  return 0;
}

unsigned int supla_device_channel::get_value_duration(void) {
  switch (get_func()) {
    case SUPLA_CHANNELFNC_CONTROLLINGTHEGATEWAYLOCK:
    case SUPLA_CHANNELFNC_CONTROLLINGTHEGATE:
    case SUPLA_CHANNELFNC_CONTROLLINGTHEGARAGEDOOR:
    case SUPLA_CHANNELFNC_CONTROLLINGTHEDOORLOCK:
      return get_param1();

    case SUPLA_CHANNELFNC_STAIRCASETIMER: {
      int result = 0;

      lock();
      power_switch_config config(json_config);
      result = config.get_relay_time_ms();
      unlock();

      return result;
    }

    case SUPLA_CHANNELFNC_CONTROLLINGTHEROLLERSHUTTER:
    case SUPLA_CHANNELFNC_CONTROLLINGTHEROOFWINDOW:
    case SUPLA_CHANNELFNC_CONTROLLINGTHEFACADEBLIND:
    case SUPLA_CHANNELFNC_TERRACE_AWNING:
    case SUPLA_CHANNELFNC_PROJECTOR_SCREEN:
    case SUPLA_CHANNELFNC_CURTAIN:
    case SUPLA_CHANNELFNC_VERTICAL_BLIND:
    case SUPLA_CHANNELFNC_ROLLER_GARAGE_DOOR: {
      unsigned int result = 0;

      lock();
      roller_shutter_config config(json_config);
      result = config.get_value_duration();
      unlock();

      return result;
    }
  }

  return 0;
}

supla_json_config *supla_device_channel::get_json_config(void) {
  supla_json_config *result = nullptr;

  lock();
  if (json_config) {
    result = new supla_json_config(json_config, true);
  }
  unlock();

  return result;
}

bool supla_device_channel::is_config_identity_ready(unsigned char config_type) {
  if (config_type == SUPLA_CONFIG_TYPE_DEFAULT && device &&
      device->get_protocol_version() >= SUPLA_SUPLAN_MIN_PROTO_VERSION &&
      (device->get_flags() & SUPLA_DEVICE_FLAG_SUPLAN_SUPPORTED) &&
      !device->get_suplan_root_epoch()) {
    std::unique_ptr<supla_json_config> current(get_json_config());
    if (get_type() == SUPLA_CHANNELTYPE_HVAC) {
      hvac_config parsed(current.get());
      for (size_t field = 0; field < 6; ++field) {
        if (parsed.reference(field)) {
          return false;
        }
      }
    } else if (get_type() == SUPLA_CHANNELTYPE_CONTAINER) {
      TChannelConfig_Container parsed = {};
      container_config(current.get()).get_config(&parsed);
      for (const auto &entry : parsed.SensorInfo) {
        if (entry.ChannelId) {
          return false;
        }
      }
    } else if (get_type() == SUPLA_CHANNELTYPE_VALVE_OPENCLOSE ||
               get_type() == SUPLA_CHANNELTYPE_VALVE_PERCENTAGE) {
      TChannelConfig_Valve parsed = {};
      valve_config(current.get()).get_config(&parsed);
      for (const auto &entry : parsed.SensorInfo) {
        if (entry.ChannelId) {
          return false;
        }
      }
    }
  }
  return true;
}

bool supla_device_channel::prepare_config_for_device(
    unsigned char config_type, TSDS_SetChannelConfig *config, bool *failed) {
  if (failed) *failed = false;
  if (!config) {
    if (failed) *failed = true;
    return false;
  }

  if ((get_flags() & SUPLA_CHANNEL_FLAG_RUNTIME_CHANNEL_CONFIG_UPDATE) &&
      get_protocol_version() >= 21) {
    *config = {};
    if (!get_config(config, config_type, 0)) {
      if (failed) *failed = true;
      return false;
    }
    if (!is_config_identity_ready(config_type)) {
      if (failed) {
        *failed = true;
      }
      return false;
    }

    if (config->ConfigSize > 0 || config_type == SUPLA_CONFIG_TYPE_DEFAULT) {
      return true;
    }
  }

  return false;
}

bool supla_device_channel::prepare_config_for_device(
    vector<TSDS_SetChannelConfig> *configs, bool *failed) {
  if (failed) *failed = false;
  if (!configs) {
    return false;
  }

  // One cached root/function for all ConfigTypes in the registration batch.
  std::lock_guard<supla_device_channel> guard(*this);
  configs->clear();

  if (!(get_flags() & SUPLA_CHANNEL_FLAG_RUNTIME_CHANNEL_CONFIG_UPDATE) ||
      get_protocol_version() < 21) {
    return false;
  }

  TSDS_SetChannelConfig config = {};
  // Optional absence is legal; failed authoritative preparation aborts the
  // entire replay batch, including any configurations prepared before it.
  auto append = [&](unsigned char type) {
    bool preparation_failed = false;
    if (prepare_config_for_device(type, &config, &preparation_failed)) {
      configs->push_back(config);
    } else if (preparation_failed || type == SUPLA_CONFIG_TYPE_DEFAULT) {
      configs->clear();
      if (failed) *failed = true;
      return false;
    }
    return true;
  };
  if (!append(SUPLA_CONFIG_TYPE_DEFAULT)) return false;

  if ((get_flags() & SUPLA_CHANNEL_FLAG_WEEKLY_SCHEDULE) &&
      supla_weekly_schedule_is_function_supported(get_func())) {
    if (!append(SUPLA_CONFIG_TYPE_WEEKLY_SCHEDULE)) return false;
    if (get_func() == SUPLA_CHANNELFNC_HVAC_THERMOSTAT &&
        !append(SUPLA_CONFIG_TYPE_ALT_WEEKLY_SCHEDULE))
      return false;
  }

  if (get_type() == SUPLA_CHANNELTYPE_IMPULSE_COUNTER &&
      get_protocol_version() >= 25) {
    if (!append(SUPLA_CONFIG_TYPE_OCR)) return false;
  } else if (get_func() == SUPLA_CHANNELFNC_STAIRCASETIMER) {
    if (!append(SUPLA_CONFIG_TYPE_EXTENDED)) return false;
  }

  return true;
}

bool supla_device_channel::request_config_publication(
    unsigned char config_type) {
  static_assert(ATOMIC_INT_LOCK_FREE == 2,
                "Channel config mailbox requires lock-free unsigned atomics");
  switch (config_type) {
    case SUPLA_CONFIG_TYPE_DEFAULT:
    case SUPLA_CONFIG_TYPE_WEEKLY_SCHEDULE:
    case SUPLA_CONFIG_TYPE_ALT_WEEKLY_SCHEDULE:
    case SUPLA_CONFIG_TYPE_OCR:
    case SUPLA_CONFIG_TYPE_EXTENDED:
      break;
    default:
      return false;
  }
  pending_config_types.fetch_or(1u << config_type);
  // Linux eventfd is nonblocking. Its saturation cannot lose the intent;
  // the normal connection iteration also checks this fixed-capacity mailbox.
  if (device && device->get_connection()) {
    device->get_connection()->raise_event();
  }
  return true;
}

void supla_device_channel::publish_pending_config() {
  unsigned int pending = pending_config_types.exchange(0);
  if (!pending) return;
  constexpr unsigned char limit = SUPLA_CONFIG_TYPE_EXTENDED + 1;
  unsigned char type = next_config_type;
  // A fixed fair scan over the bounded supported ConfigType bitset.
  for (unsigned char checked = 0; checked < limit; ++checked) {
    if (pending & (1u << type)) break;
    type = (type + 1) % limit;
  }
  next_config_type = (type + 1) % limit;
  pending &= ~(1u << type);
  if (pending) {
    pending_config_types.fetch_or(pending);
    // eventfd coalesces producer wakeups. The next intent needs its own wakeup
    // even when this optional config is absent and enqueues no SRPC packet.
    if (device && device->get_connection()) {
      device->get_connection()->raise_event();
    }
  }
  // Preserve ordinary runtime publication behavior: unsupported/absent config
  // or a failed enqueue does not reset identity or force a reconnect. Required
  // registration replay keeps its separate fail-closed policy.
  send_config_to_device(type);
}

bool supla_device_channel::send_config_to_device(unsigned char config_type,
                                                 bool *failed) {
  TSDS_SetChannelConfig config = {};
  if (!prepare_config_for_device(config_type, &config, failed)) return false;

  bool sent = get_device()->get_connection()->get_srpc_adapter()
                  ->sd_async_set_channel_config_request(&config) > 0;
  if (!sent && failed) *failed = true;
  return sent;
}

bool supla_device_channel::send_configs_to_device(
    vector<TSDS_SetChannelConfig> *configs) {
  if (!configs) {
    return false;
  }

  bool sent = true;
  for (auto it = configs->begin(); it != configs->end(); ++it) {
    if (get_device()
        ->get_connection()
        ->get_srpc_adapter()
        ->sd_async_set_channel_config_request(&(*it)) <= 0) {
      sent = false;
    }
  }

  TSD_ChannelConfigFinished fin = {};
  fin.ChannelNumber = get_channel_number();

  if (get_device()
      ->get_connection()
      ->get_srpc_adapter()
      ->sd_async_channel_config_finished(&fin) <= 0) {
    sent = false;
  }
  return sent;
}

unsigned int supla_device_channel::send_config_to_device(void) {
  vector<TSDS_SetChannelConfig> configs;

  if (!prepare_config_for_device(&configs)) {
    return 0;
  }

  send_configs_to_device(&configs);

  return configs.size();
}

unsigned int supla_device_channel::get_value_validity_time_left_msec(void) {
  unsigned int result = 0;
  lock();
  if (value_valid_to.tv_sec || value_valid_to.tv_usec) {
    struct timeval now;
    gettimeofday(&now, nullptr);

    unsigned long long now_msec =
        (now.tv_sec * 1000ULL + now.tv_usec / 1000ULL);
    unsigned long long valid_to_msec =
        (value_valid_to.tv_sec * 1000ULL + value_valid_to.tv_usec / 1000ULL);

    if (now_msec < valid_to_msec) {
      result = valid_to_msec - now_msec;
    }
  }

  unlock();
  return result;
}

void supla_device_channel::set_state(TDSC_ChannelState *state) {
  supla_channel_state new_state(state);
  supla_channel_state old_state;
  bool differ = false;

  lock();
  if (this->state == nullptr) {
    this->state = new supla_channel_state();
  }

  old_state = *this->state;
  new_state.merge_old_if_needed(&old_state);

  if (!new_state.equal_fields(&old_state)) {
    *this->state = new_state;
    differ = true;
  }
  unlock();

  if (differ) {
    supla_mariadb_access_provider dba;
    supla_device_dao dao(&dba);
    dao.update_channel_state(get_id(), get_user_id(), &new_state);
    get_device()->get_user()->get_value_based_triggers()->on_value_changed(
        supla_caller(ctChannel, get_id()), get_id(), &old_state, &new_state);
  }

  if (state && (state->Fields & SUPLA_CHANNELSTATE_FIELD_BATTERYLEVEL)) {
    get_device()->get_channels()->on_battery_report(
        this, *state, *old_state.get_state());
  }
}

bool supla_device_channel::get_state(TDSC_ChannelState *state) {
  bool result = false;
  lock();
  if (this->state) {
    *state = *this->state->get_state();
    state->ChannelID = get_id();
    result = true;
  }
  unlock();

  return result;
}

void supla_device_channel::access_data_analyzer(
    std::function<void(supla_abstract_data_analyzer *analyzer)>
        on_data_analyzer) {
  lock();
  if (data_analyzer) {
    on_data_analyzer(data_analyzer);
  }
  unlock();
}

supla_abstract_channel_value *supla_device_channel::_get_value(void) {
  char value[SUPLA_CHANNELVALUE_SIZE] = {};
  get_value(value);
  int func = get_func();

  lock();
  supla_abstract_channel_value *result =
      supla_abstract_channel_value_factory::new_value(
          value, type, func, get_user(), param2, param3);
  unlock();

  return result;
}

bool supla_device_channel::indexed_relations(
    std::vector<supla_channel_relation> *relations, e_relation_kind kind) {
  if (kind != relation_with_sub_channel &&
      (get_func() == SUPLA_CHANNELFNC_FLOOD_SENSOR ||
       get_func() == SUPLA_CHANNELFNC_CONTAINER_LEVEL_SENSOR))
    return false;
  auto user = get_user();
  auto index = user ? user->get_relation_index()->snapshot() : nullptr;
  if (!index) return false;
  auto visible = [&](const supla_relation_edge &edge) {
    return !(edge.directions & 4) || kind == relation_with_sub_channel ||
           user->get_devices()->get(0, edge.parent) != nullptr;
  };
  for (auto &relation :
       index->get(get_id(), kind, get_protocol_version(), visible))
    add_relation(relations, relation.get_id(), relation.get_parent_id(),
                 relation.get_relation_type());
  return true;
}
