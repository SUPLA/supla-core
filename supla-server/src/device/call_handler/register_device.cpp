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

#include "device/call_handler/register_device.h"

#include <map>
#include <memory>

#include "conn/authkey_cache.h"
#include "conn/connection_dao.h"
#include "db/mariadb_access_provider.h"
#include "device/device.h"
#include "device/device_dao.h"
#include "log.h"
#include "suplan/server_peer_transport.h"
#include "user/channel_relation_index.h"
#include "user/user.h"

using std::shared_ptr;

supla_register_device::supla_register_device(void)
    : supla_abstract_register_device() {}

supla_register_device::~supla_register_device() {}

supla_authkey_cache *supla_register_device::get_authkey_cache(void) {
  return &supla_authkey_cache::get_global_instance();
}

int supla_register_device::get_user_id_by_email(
    const char email[SUPLA_EMAIL_MAXSIZE]) {
  return get_conn_dao()->get_user_id_by_email(email);
}

bool supla_register_device::get_object_id(int user_id,
                                          const char guid[SUPLA_GUID_SIZE],
                                          int *id) {
  return get_device_dao()->get_device_id(user_id, guid, id);
}

bool supla_register_device::get_authkey_hash(
    int id, char authkey_hash[BCRYPT_HASH_MAXSIZE], bool *is_null) {
  return get_device_dao()->get_authkey_hash(id, authkey_hash, is_null);
}

int supla_register_device::take_latest_calcfg_command_for_sleepers(void) {
  shared_ptr<supla_device> device = get_device().lock();
  return device ? device->take_latest_calcfg_command() : 0;
}

void supla_register_device::on_registration_success(void) {
  shared_ptr<supla_device> device = get_device().lock();

  device->set_id(get_device_id());
  device->set_guid(get_guid());
  device->set_authkey(get_authkey());
  device->set_user(supla_user::find(get_user_id(), true));
  device->set_flags(get_device_flags());
  device->set_manufacturer_id(get_manufacturer_id());

  if (!device->calcfg_queue.load()) {
    supla_log(LOG_WARNING, "Unable to load CALCFG queue for device %i",
              device->get_id());
  } else if (device->get_flags() & SUPLA_DEVICE_FLAG_SYNC_DONE_SUPPORTED) {
    if (!device->calcfg_queue.refresh_valid_until()) {
      supla_log(LOG_WARNING, "Unable to refresh CALCFG queue for device %i",
                device->get_id());
    }
  }

  supla_device_channels *channels = new supla_device_channels(
      get_device_dao(), device.get(), get_channels_b(), get_channels_e(),
      get_channel_count());
  device->set_channels(channels);

  device->set_registered(true);

  std::map<int, supla_channel_availability_status> previous_statuses;

  supla_user::add_device(device, get_user_id(), &previous_statuses);
  // The committed registration may change Source rows used by valid grants
  // and STREAM metadata (function, flags, protocol, FuncList, SubDeviceId),
  // also for legacy Devices without SupLAN or with zero flags.
  device->get_user()->get_suplan_peers()->stream_access_changed();
  // Reconnect is the accepted recovery boundary for a lost Cloud IPC hint.
  device->get_user()->get_relation_index()->invalidate();
  // Initialize once before value fan-out; otherwise it would fall back to
  // reparsing the runtime channels. Existing snapshots reload after the reply.
  if (!device->get_user()->get_relation_index()->snapshot())
    device->get_user()->refresh_channel_relations();
  device->get_user()->get_clients()->update_device_channels(
      get_location_id(), get_device_id(), is_new_device());

  device->get_channels()->on_device_registered(
      device->get_user(), get_device_id(), get_channels_b(), get_channels_e(),
      get_channel_count(), &previous_statuses);

  if (is_channel_added()) {
    device->get_user()->on_channels_added(
        get_device_id(), supla_caller(ctDevice, get_device_id()));
  }

  device->get_user()->on_device_registered(
      get_device_id(), supla_caller(ctDevice, get_device_id()));
}

void supla_register_device::after_registration_success(void) {
  shared_ptr<supla_device> device = get_device().lock();

  device->start_registration_sync(get_srpc_adapter(), get_device_identities());
}

void supla_register_device::register_device(
    std::weak_ptr<supla_device> device,
    TDS_SuplaRegisterDevice_C *register_device_c,
    TDS_SuplaRegisterDevice_G *register_device_g,
    supla_abstract_srpc_adapter *srpc_adapter, int client_sd, int client_ipv4,
    unsigned char activity_timeout) {
  {
    shared_ptr<supla_device> _device = device.lock();
    if (_device) {
      _device->reset_suplan_identity_bootstrap();
    }
    if (register_device_g &&
        (register_device_g->Flags & SUPLA_DEVICE_FLAG_SUPLAN_SUPPORTED) &&
        (!_device || !_device->get_connection() ||
         !_device->get_connection()->is_secure())) {
      TSD_SuplaRegisterDeviceResult result = {};
      result.result_code = SUPLA_RESULTCODE_TLS_REQUIRED;
      result.activity_timeout = activity_timeout;
      result.version_min = SUPLA_PROTO_VERSION_MIN;
      result.version = SUPLA_PROTO_VERSION;
      srpc_adapter->sd_async_registerdevice_result(&result);
      if (_device && _device->is_registered()) _device->terminate();
      return;
    }
    if (_device && _device->is_registered()) {
      _device->terminate();
      return;
    }
    if (register_device_g &&
        srpc_adapter->get_proto_version() < SUPLA_SUPLAN_MIN_PROTO_VERSION) {
      register_device_g->Flags &= ~SUPLA_DEVICE_FLAG_SUPLAN_SUPPORTED;
    }
  }

  supla_mariadb_access_provider dba;
  supla_connection_dao conn_dao(&dba);
  supla_device_dao device_dao(&dba);

  supla_abstract_register_device::register_device(
      device, register_device_c, register_device_g, srpc_adapter, &dba,
      &conn_dao, &device_dao, client_sd, client_ipv4, activity_timeout);

  // Disconnect the database connection before calling
  // on_object_registration_done()
  dba.disconnect();

  {
    shared_ptr<supla_device> _device = device.lock();
    if (_device) {
      _device->get_connection()->on_object_registration_done();
    }
  }
}
