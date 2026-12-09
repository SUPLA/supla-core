// SPDX-FileCopyrightText: AC SOFTWARE SP. Z O.O.
// SPDX-License-Identifier: GPL-2.0-or-later
#include "suplan/peer_dao.h"

#include <algorithm>
#include <string>
#include <vector>
// Validity predicates shared by the read-only PEER, STREAM and binding
// checks. Cloud SQL owns canonical projection and writes to these entries.
static constexpr char accepted_entries[] =
    " FROM supla_suplan_acl a "
    "LEFT JOIN supla_dev_channel cfg ON cfg.id=a.configuration_channel_id "
    "AND cfg.user_id=a.user_id "
    "LEFT JOIN supla_dev_channel b ON b.id=a.binding_target_channel_id "
    "AND b.user_id=a.user_id AND b.iodevice_id=a.destination_device_id "
    "WHERE a.user_id=c.user_id AND a.source_channel_id=c.id "
    "AND a.source_device_id=c.iodevice_id AND a.source_type=c.type "
    "AND a.source_function=c.func AND c.func<>0 AND a.status=2 "
    "AND a.permissions BETWEEN 1 AND 7 "
    "AND ((a.origin=2 AND a.configuration_channel_id IS NULL "
    "AND a.configuration_key IS NULL AND a.binding_target_channel_id IS NULL) "
    "OR (a.origin=1 AND a.permissions=1 AND a.configuration_key IS NOT NULL "
    "AND ((a.binding_target_channel_id IS NULL "
    "AND cfg.iodevice_id=a.destination_device_id) "
    "OR (a.binding_target_channel_id IS NOT NULL AND cfg.id=c.id "
    "AND b.type=2900 AND ((a.configuration_key='pumpSwitchChannelId' "
    "AND b.func=960) OR (a.configuration_key='heatOrColdSourceSwitchChannelId' "
    "AND b.func=970)))))) "
    "AND ((a.permissions & 4)=0 OR (c.type=11000 AND c.func=700 AND "
    "CASE WHEN JSON_VALID(c.properties) THEN COALESCE(JSON_LENGTH("
    "JSON_EXTRACT(c.properties,'$.actionTriggerCapabilities')),0)>0 "
    "ELSE FALSE END)) ";

namespace supla_suplan {
using std::to_string;
static std::string hex(const std::vector<unsigned char> &data) {
  static const char digits[] = "0123456789ABCDEF";
  std::string out = "X'";
  for (auto b : data) {
    out += digits[b >> 4];
    out += digits[b & 15];
  }
  return out + "'";
}
peer_dao::peer_dao(int user) : user(user) {}
peer_dao::~peer_dao() { rollback(); }
std::string peer_dao::scope() const { return "user_id=" + to_string(user); }
bool peer_dao::start_transaction() {
  if (!dba.is_connected() && !dba.connect()) return false;
  if (dba.query("START TRANSACTION", true)) return false;
  transaction = true;
  return true;
}
bool peer_dao::call(const std::string &sql) {
  MYSQL_STMT *statement = nullptr;
  if (!dba.stmt_execute(reinterpret_cast<void **>(&statement), sql.c_str(),
                        nullptr, 0, true)) return false;
  int status;
  do {
    mysql_stmt_free_result(statement);
    status = mysql_stmt_next_result(statement);
  } while (status == 0);
  mysql_stmt_close(statement);
  return status == -1;
}
bool peer_dao::call_transaction(const std::string &sql) {
  if (!start_transaction()) return false;
  if (call(sql) && commit()) return true;
  rollback();
  return false;
}
bool peer_dao::select(const std::string &sql,
                      std::vector<std::vector<uint64_t>> *rows,
                      size_t columns) {
  rows->clear();
  if (!dba.is_connected() && !dba.connect()) return false;
  MYSQL_STMT *stmt = nullptr;
  if (!dba.stmt_execute(reinterpret_cast<void **>(&stmt), sql.c_str(), nullptr,
                        0, true))
    return false;
  std::vector<uint64_t> values(columns);
  std::vector<MYSQL_BIND> binds(columns);
  for (size_t i = 0; i < columns; ++i) {
    binds[i] = {};
    binds[i].buffer_type = MYSQL_TYPE_LONGLONG;
    binds[i].buffer = &values[i];
    binds[i].is_unsigned = true;
  }
  bool ok = !mysql_stmt_bind_result(stmt, binds.data());
  int status = MYSQL_NO_DATA;
  while (ok && (status = mysql_stmt_fetch(stmt)) == 0) rows->push_back(values);
  ok = ok && status == MYSQL_NO_DATA;
  mysql_stmt_close(stmt);
  return ok;
}
bool peer_dao::read(const std::string &where, association_t *a, bool lock) {
  *a = {};
  if (!dba.is_connected() && !dba.connect()) return false;
  const std::string sql =
      "SELECT "
      "id,source_device_id,destination_device_id,lifecycle,peer_generation,"
      "acl_revision,provisioned_root_epoch,provisioned_peer_generation,"
      "source_empty_acked,destination_empty_acked,source_removed,destination_"
      "removed,IF(dirty,change_revision,0),"
      "canonical_acl FROM supla_suplan_peer_state WHERE " +
      scope() + " AND " + where + (lock ? " FOR UPDATE" : "");
  MYSQL_STMT *stmt = nullptr;
  if (!dba.stmt_execute(reinterpret_cast<void **>(&stmt), sql.c_str(), nullptr,
                        0, true))
    return false;
  uint64_t values[13] = {};
  unsigned char blob[SUPLA_SUPLAN_MAX_ACL_ENTRIES * 6] = {};
  unsigned long size = 0;
  MYSQL_BIND binds[14] = {};
  for (size_t i = 0; i < 13; ++i) {
    binds[i].buffer_type = MYSQL_TYPE_LONGLONG;
    binds[i].buffer = &values[i];
    binds[i].is_unsigned = true;
  }
  binds[13].buffer_type = MYSQL_TYPE_BLOB;
  binds[13].buffer = blob;
  binds[13].buffer_length = sizeof(blob);
  binds[13].length = &size;
  bool ok = !mysql_stmt_bind_result(stmt, binds);
  int status = ok ? mysql_stmt_fetch(stmt) : 1;
  if (status == 0) {
    a->id = values[0];
    a->source = values[1];
    a->destination = values[2];
    a->lifecycle = static_cast<lifecycle_t>(values[3]);
    a->generation = values[4];
    a->revision = values[5];
    a->root = values[6];
    a->provisioned_generation = values[7];
    a->source_acked = values[8];
    a->destination_acked = values[9];
    a->source_removed = values[10];
    a->destination_removed = values[11];
    a->dirty_revision = values[12];
    ok = size <= sizeof(blob) && decode_acl(blob, size, &a->acl) &&
         a->generation && a->revision && values[3] >= 1 && values[3] <= 3;
  } else {
    ok = status == MYSQL_NO_DATA;
  }
  mysql_stmt_close(stmt);
  return ok;
}
bool peer_dao::begin(uint64_t id, association_t *a) {
  if (!transaction && !start_transaction()) return false;
  std::vector<std::vector<uint64_t>> rows;
  return select("SELECT id FROM supla_user WHERE id=" + to_string(user) +
                " FOR UPDATE", &rows, 1) && rows.size() == 1 &&
         read("id=" + to_string(id), a, true) && a->id;
}
bool peer_dao::load(uint64_t id, association_t *a) {
  return read("id=" + to_string(id), a, false);
}
bool peer_dao::find(int source, int destination, association_t *a) {
  return read("source_device_id=" + to_string(source) +
                  " AND destination_device_id=" + to_string(destination),
              a, false);
}
bool peer_dao::acknowledge(const association_t &a, uint32_t root,
                           peer_ack_t ack) {
  const char *args = ",1,0)";
  if (ack == peer_ack_t::empty_source) args = ",1,1)";
  if (ack == peer_ack_t::empty_destination) args = ",2,1)";
  return transaction &&
         call("CALL supla_suplan_peer_ack(" + to_string(user) + "," +
              to_string(a.id) + "," + to_string(root) + "," +
              to_string(a.generation) + "," + to_string(a.revision) + args);
}
bool peer_dao::commit() {
  if (!transaction || dba.query("COMMIT", true)) return false;
  transaction = false;
  return true;
}
void peer_dao::rollback() {
  if (transaction) {
    dba.query("ROLLBACK", true);
    transaction = false;
  }
}
bool peer_dao::identity(int device, identity_t *out) {
  return read_identity("SELECT suplan_root_epoch,suplan_accepted_channels FROM "
                       "supla_iodevice WHERE " + scope() + " AND id=" +
                       to_string(device), out);
}

bool peer_dao::endpoint(uint8_t type, uint32_t resource,
                        endpoint_info_t *out) {
  *out = {};
  const bool channel = type == SUPLA_SUPLAN_RESOURCE_TYPE_CHANNEL;
  if (!channel && type != SUPLA_SUPLAN_RESOURCE_TYPE_DEVICE) return false;
  const std::string sql =
      std::string("SELECT d.suplan_root_epoch,d.suplan_accepted_channels,"
                  "d.id,d.flags,d.protocol_version,d.is_virtual,") +
      (channel ? "c.type,c.func,c.channel_number,"
                 "CASE WHEN JSON_VALID(c.properties) THEN COALESCE(JSON_LENGTH("
                 "JSON_EXTRACT(c.properties,'$.actionTriggerCapabilities')),0) "
                 "ELSE 0 END,c.is_virtual "
               : "0,0,0,0,0 ") +
      "FROM supla_iodevice d " +
      (channel ? "JOIN supla_dev_channel c ON c.iodevice_id=d.id "
                 "AND c.user_id=d.user_id WHERE c.id="
               : "WHERE d.id=") +
      to_string(resource) + " AND d.user_id=" + to_string(user);
  return read_identity(sql, &out->identity, out);
}

bool peer_dao::read_identity(const std::string &sql, identity_t *out,
                             endpoint_info_t *endpoint) {
  *out = {};
  if (!dba.is_connected() && !dba.connect()) return false;
  MYSQL_STMT *stmt = nullptr;
  if (!dba.stmt_execute(reinterpret_cast<void **>(&stmt), sql.c_str(), nullptr,
                        0, true))
    return false;
  unsigned char data[SUPLA_CHANNELMAXCOUNT * 4] = {};
  unsigned long size = 0;
  my_bool root_null = false, channels_null = false;
  uint64_t attributes[9] = {};
  MYSQL_BIND binds[11] = {};
  binds[0].buffer_type = MYSQL_TYPE_LONG;
  binds[0].buffer = &out->root;
  binds[0].is_unsigned = true;
  binds[0].is_null = &root_null;
  binds[1].buffer_type = MYSQL_TYPE_BLOB;
  binds[1].buffer = data;
  binds[1].buffer_length = sizeof(data);
  binds[1].length = &size;
  binds[1].is_null = &channels_null;
  if (endpoint) {
    for (size_t i = 0; i < 9; ++i) {
      binds[i + 2].buffer_type = MYSQL_TYPE_LONGLONG;
      binds[i + 2].buffer = &attributes[i];
      binds[i + 2].is_unsigned = true;
    }
  }
  bool ok = !mysql_stmt_bind_result(stmt, binds);
  int result = ok ? mysql_stmt_fetch(stmt) : 1;
  if (result == 0 && endpoint) {
    endpoint->id = attributes[0];
    endpoint->device = {static_cast<uint32_t>(attributes[1]),
                        static_cast<unsigned char>(attributes[2]),
                        attributes[3] != 0};
    endpoint->channel = {
        endpoint->id, static_cast<int>(attributes[4]),
        static_cast<int>(attributes[5]), endpoint->device.flags,
        static_cast<unsigned char>(attributes[6]),
        static_cast<uint32_t>(attributes[7]),
        attributes[8] != 0 || endpoint->device.is_virtual};
  }
  if (result == MYSQL_NO_DATA || (result == 0 && root_null && channels_null)) {
    mysql_stmt_close(stmt);
    return true;
  }
  ok = result == 0 && !root_null && !channels_null && size <= sizeof(data) &&
       size % 4 == 0 && out->root && out->root != UINT32_MAX;
  if (ok) {
    out->channels.reserve(size / 4);
    for (size_t i = 0; i < size; i += 4) {
      uint32_t id = 0;
      for (size_t j = 0; j < 4; ++j) id = (id << 8) | data[i + j];
      if (!id || id > INT32_MAX ||
          (!out->channels.empty() && id <= out->channels.back())) {
        ok = false;
        break;
      }
      out->channels.push_back(id);
    }
  }
  mysql_stmt_close(stmt);
  return ok;
}
bool peer_dao::accept_identity(int device, const identity_t &identity) {
  identity_t previous;
  if (!identity.root || identity.root == UINT32_MAX ||
      identity.channels.size() > SUPLA_CHANNELMAXCOUNT ||
      !this->identity(device, &previous))
    return false;
  uint32_t last = 0;
  for (auto id : identity.channels) {
    if (!id || id > INT32_MAX || id <= last) return false;
    last = id;
  }
  if (previous.root == identity.root && previous.channels == identity.channels)
    return true;
  std::vector<unsigned char> blob;
  for (auto id : identity.channels)
    for (int shift = 24; shift >= 0; shift -= 8) blob.push_back(id >> shift);
  return call_transaction("CALL supla_suplan_accept_identity(" +
                          to_string(user) + "," + to_string(device) + "," +
                          to_string(identity.root) + "," + hex(blob) + ")");
}
bool peer_dao::owner(uint8_t type, uint32_t resource, int *device) {
  std::vector<std::vector<uint64_t>> rows;
  std::string sql;
  if (!resource || resource > INT32_MAX) return false;
  if (type == SUPLA_SUPLAN_RESOURCE_TYPE_CHANNEL)
    sql = "SELECT iodevice_id FROM supla_dev_channel WHERE user_id=" +
          to_string(user);
  else if (type == SUPLA_SUPLAN_RESOURCE_TYPE_DEVICE)
    sql = "SELECT id FROM supla_iodevice WHERE user_id=" + to_string(user);
  else
    return false;
  if (!select(sql + " AND id=" + to_string(resource), &rows, 1)) return false;
  *device = rows.empty() ? 0 : rows[0][0];
  return true;
}
bool peer_dao::channel(uint32_t id, channel_info_t *out) {
  *out = {};
  std::vector<std::vector<uint64_t>> rows;
  if (!select("SELECT c.iodevice_id,c.type,c.func,d.flags,c.channel_number,"
              "CASE WHEN JSON_VALID(c.properties) THEN COALESCE(JSON_LENGTH("
              "JSON_EXTRACT(c.properties,'$.actionTriggerCapabilities')),0) "
              "ELSE 0 END,c.is_virtual OR d.is_virtual "
              "FROM supla_dev_channel c JOIN supla_iodevice d "
              "ON d.id=c.iodevice_id AND d.user_id=c.user_id "
              "WHERE c.user_id=" +
                  to_string(user) + " AND c.id=" + to_string(id),
              &rows, 7))
    return false;
  if (!rows.empty()) {
    const auto &r = rows.front();
    out->device = r[0];
    out->type = r[1];
    out->function = r[2];
    out->device_flags = r[3];
    out->number = r[4];
    out->action_capabilities = r[5];
    out->is_virtual = r[6];
  }
  return true;
}
bool peer_dao::device_exists(int device) {
  int owner_id = 0;
  return owner(SUPLA_SUPLAN_RESOURCE_TYPE_DEVICE, device, &owner_id) &&
         owner_id == device;
}
bool peer_dao::device(int id, device_info_t *out) {
  *out = {};
  std::vector<std::vector<uint64_t>> rows;
  if (!select("SELECT flags,protocol_version,is_virtual FROM supla_iodevice "
              "WHERE " +
                  scope() + " AND id=" + to_string(id),
              &rows, 3))
    return false;
  if (!rows.empty()) {
    out->flags = rows.front()[0];
    out->protocol = rows.front()[1];
    out->is_virtual = rows.front()[2];
  }
  return true;
}
bool peer_dao::owns_acl(int source, int destination, const acl_t &acl) {
  return repository::owns_acl(source, destination, acl);
}
bool peer_dao::check_acl_ownership(int source, int destination,
                                   const acl_t &acl, bool *owned) {
  *owned = false;
  std::vector<std::vector<uint64_t>> rows;
  if (source == destination) return true;
  if (!select("SELECT COUNT(*) FROM supla_iodevice WHERE user_id=" +
                  to_string(user) + " AND id IN (" + to_string(source) + "," +
                  to_string(destination) + ")",
              &rows, 1) || rows.size() != 1)
    return false;
  if (rows[0][0] != 2) return true;
  std::string channels;
  size_t count = 0;
  for (const auto &entry : acl) {
    if (entry.ResourceType == SUPLA_SUPLAN_RESOURCE_TYPE_DEVICE) {
      if (entry.ResourceId != static_cast<uint32_t>(source)) return true;
    } else if (entry.ResourceType == SUPLA_SUPLAN_RESOURCE_TYPE_CHANNEL) {
      if (count++) channels += ",";
      channels += to_string(entry.ResourceId);
    } else {
      return true;
    }
  }
  if (!count) {
    *owned = true;
    return true;
  }
  if (!select("SELECT COUNT(*) FROM supla_dev_channel WHERE user_id=" +
                    to_string(user) + " AND iodevice_id=" + to_string(source) +
                    " AND id IN (" + channels + ")",
                &rows, 1) || rows.size() != 1)
    return false;
  *owned = rows[0][0] == count;
  return true;
}
static void ids(const std::vector<std::vector<uint64_t>> &rows,
                std::vector<uint64_t> *out) {
  out->clear();
  for (const auto &r : rows) out->push_back(r[0]);
}
bool peer_dao::for_device(int device, bool include_dormant,
                          std::vector<uint64_t> *out) {
  std::vector<std::vector<uint64_t>> rows;
  std::string filter = include_dormant ? "" : " AND lifecycle IN (1,2)";
  std::string base = "SELECT id FROM supla_suplan_peer_state WHERE " + scope();
  bool ok = select(
      base + " AND source_device_id=" + to_string(device) + filter + " UNION " +
          base + " AND destination_device_id=" + to_string(device) + filter,
      &rows, 1);
  ids(rows, out);
  return ok;
}
bool peer_dao::approval_request(int destination, uint32_t resource,
                                approval_request_t *out) {
  *out = {};
  std::vector<std::vector<uint64_t>> rows;
  if (!select("SELECT a.permissions,a.status,COALESCE(a.peer_requested,2) "
              "FROM supla_suplan_acl a JOIN supla_dev_channel c "
              "ON c.id=a.source_channel_id AND c.user_id=a.user_id "
              "AND c.iodevice_id=a.source_device_id AND c.type=a.source_type "
              "AND c.func=a.source_function WHERE a.user_id=" +
                  to_string(user) +
                  " AND a.destination_device_id=" + to_string(destination) +
                  " AND a.source_channel_id=" + to_string(resource) +
                  " AND a.origin=2 AND a.open_request=1",
              &rows, 3)) {
    return false;
  }
  if (rows.empty()) return true;
  const auto &row = rows.front();
  if (rows.size() != 1 || row[0] > 7 || !valid_permissions(row[0]) ||
      (row[1] != 1 && row[1] != 3) || row[2] > 1) {
    return false;
  }
  *out = {static_cast<uint8_t>(row[0]), static_cast<approval_status>(row[1]),
          row[2] != 0};
  return true;
}

bool peer_dao::binding_granted(int source, int destination, uint32_t resource,
                               uint32_t target, bool *out) {
  *out = false;
  std::vector<std::vector<uint64_t>> rows;
  if (!select(std::string("SELECT EXISTS(SELECT 1") + accepted_entries +
                  "AND a.origin=1 AND a.destination_device_id=" +
                  to_string(destination) +
                  " AND a.binding_target_channel_id=" + to_string(target) +
                  ") FROM supla_dev_channel c "
                  "WHERE c.user_id=" +
                  to_string(user) + " AND c.iodevice_id=" + to_string(source) +
                  " AND c.id=" + to_string(resource),
              &rows, 1)) {
    return false;
  }
  *out = !rows.empty() && rows.front()[0] != 0;
  return true;
}
bool peer_dao::project_share(int destination, uint32_t resource,
                             uint32_t target) {
  return call_transaction("CALL supla_suplan_share_demand(" + to_string(user) +
                          "," + to_string(destination) + "," +
                          to_string(resource) + "," + to_string(target) + ")");
}
bool peer_dao::stream_access(int destination, uint32_t resource,
                             channel_info_t *channel, uint8_t *permissions,
                             bool *ready, TDS_SuplaDeviceChannel_E *metadata) {
  *channel = {};
  *permissions = 0;
  *ready = false;
  std::vector<std::vector<uint64_t>> rows;
  if (!select(
          std::string("SELECT c.iodevice_id,c.type,c.func,(SELECT "
                      "BIT_OR(a.permissions)") +
              accepted_entries +
              "AND a.destination_device_id=d.id),"
              "d.protocol_version,d.flags,d.is_virtual,"
              "COALESCE(d.suplan_root_epoch,0),COALESCE(c.flist,0),"
              "COALESCE(c.alt_icon,0),c.sub_device_id,"
              "COALESCE(MOD(OCTET_LENGTH(d.suplan_accepted_channels),4)=0,0) "
              "FROM supla_dev_channel c "
              "JOIN supla_iodevice s ON s.id=c.iodevice_id "
              "AND s.user_id=c.user_id "
              "JOIN supla_iodevice d ON d.id=" +
              to_string(destination) +
              " AND d.user_id=c.user_id WHERE c.user_id=" + to_string(user) +
              " AND c.id=" + to_string(resource),
          &rows, 12)) {
    return false;
  }
  if (!rows.empty()) {
    const auto &row = rows.front();
    if (row[3] > 7) return false;
    if (metadata) {
      metadata->FuncList = row[8];
      metadata->DefaultIcon = row[9];
      metadata->SubDeviceId = row[10];
    }
    channel->device = row[0];
    channel->type = row[1];
    channel->function = row[2];
    *permissions = row[3];
    *ready = row[4] >= SUPLA_SUPLAN_MIN_PROTO_VERSION &&
             (row[5] & SUPLA_DEVICE_FLAG_SUPLAN_SUPPORTED) && !row[6] &&
             row[7] && row[7] < UINT32_MAX && row[11];
  }
  return true;
}
bool peer_dao::permissions(int destination, uint8_t type, uint32_t resource,
                           bool peer, uint8_t *out) {
  *out = 0;
  // Cloud entries authorize exact Channels. The wire DEVICE selector remains
  // reserved for authority outside this Cloud contract.
  if (type != SUPLA_SUPLAN_RESOURCE_TYPE_CHANNEL) return true;
  std::vector<std::vector<uint64_t>> rows;
  if (!select(
          std::string("SELECT (SELECT BIT_OR(a.permissions)") +
              accepted_entries +
              "AND a.destination_device_id=d.id) FROM supla_dev_channel c "
              "JOIN supla_iodevice s ON s.id=c.iodevice_id "
              "AND s.user_id=c.user_id "
              "JOIN supla_iodevice d ON d.id=" +
              to_string(destination) +
              " AND d.user_id=c.user_id WHERE c.user_id=" + to_string(user) +
              " AND c.id=" + to_string(resource) + " AND s.id<>d.id" +
              (peer ? " AND s.is_virtual=0 AND c.is_virtual=0" : ""),
          &rows, 1)) {
    return false;
  }
  if (!rows.empty()) *out = rows.front()[0];
  return true;
}
bool peer_dao::request_pending(int destination, uint32_t resource,
                               uint8_t permissions, uint8_t mode) {
  return call_transaction("CALL supla_resource_access_pending(" +
                          to_string(user) + "," + to_string(destination) + "," +
                          to_string(resource) + "," + to_string(permissions) +
                          "," + to_string(mode) + ",1)");
}
bool peer_dao::cleanup_device(int device) {
  return call_transaction("CALL supla_suplan_cleanup(" + to_string(user) + "," +
                          to_string(device) + ")");
}
bool peer_dao::cleanup_resource(uint32_t resource) {
  return call_transaction("CALL supla_suplan_resource_cleanup(" +
                          to_string(user) + "," + to_string(resource) + ")");
}
bool peer_dao::observe_root(uint64_t id) {
  return call_transaction("CALL supla_suplan_observe_root(" + to_string(user) +
                          "," + to_string(id) + ")");
}
bool peer_dao::project_peer(int destination, uint32_t resource) {
  return call_transaction("CALL supla_suplan_peer_demand(" + to_string(user) +
                          "," + to_string(destination) + "," +
                          to_string(resource) + ")");
}
bool peer_dao::last_changed_pair(uint64_t *out) {
  std::vector<std::vector<uint64_t>> rows;
  if (!select("SELECT COALESCE(MAX(id),0) FROM supla_suplan_peer_state WHERE " +
                  scope() + " AND dirty=1",
              &rows, 1) ||
      rows.size() != 1)
    return false;
  *out = rows[0][0];
  return true;
}
bool peer_dao::changed_pairs(uint64_t after, size_t limit,
                             std::vector<std::pair<uint64_t, uint64_t>> *out,
                             uint64_t through) {
  out->clear();
  std::vector<std::vector<uint64_t>> rows;
  if (!limit || limit > 128 ||
      !select("SELECT id,change_revision FROM supla_suplan_peer_state WHERE " +
                  scope() + " AND dirty=1 AND id>" + to_string(after) +
                  " AND id<=" + to_string(through) + " ORDER BY id LIMIT " +
                  to_string(limit),
              &rows, 2))
    return false;
  for (const auto &row : rows) out->push_back({row[0], row[1]});
  return true;
}
bool peer_dao::ack_changed(uint64_t id, uint64_t revision) {
  return call_transaction("CALL supla_suplan_changed_ack(" + to_string(user) +
                          "," + to_string(id) + "," + to_string(revision) +
                          ")");
}
bool peer_dao::stream_metadata(uint32_t channel,
                               TDS_SuplaDeviceChannel_E *out) {
  *out = {};
  std::vector<std::vector<uint64_t>> rows;
  if (!select("SELECT type,func,COALESCE(flist,0),COALESCE(flags,0),"
              "COALESCE(alt_icon,0),sub_device_id FROM supla_dev_channel "
              "WHERE user_id=" + to_string(user) + " AND id=" +
              to_string(channel), &rows, 6)) return false;
  if (rows.empty()) return false;
  out->Number = 0xFF;
  out->Type = rows[0][0];
  out->Default = rows[0][1];
  out->FuncList = rows[0][2];
  out->Flags = rows[0][3];
  out->DefaultIcon = rows[0][4];
  out->SubDeviceId = rows[0][5];
  return true;
}

// Read-only local config validation; these lookups never authorize a Grant.
bool peer_dao::reference(uint32_t channel, uint8_t field, uint32_t *out) {
  std::string path;
  static const char *hvac_keys[] = {
      "mainThermometerChannelId", "auxThermometerChannelId",
      "binarySensorChannelId",    "masterThermostatChannelId",
      "pumpSwitchChannelId",      "heatOrColdSourceSwitchChannelId"};
  if (field >= 1 && field <= 6) {
    path = "$." + std::string(hvac_keys[field - 1]);
  } else if (field >= 32 && field < 42) {
    path = "$.sensors[" + to_string(field - 32) + "].channelId";
  } else if (field >= 64 && field < 84) {
    path = "$.floodSensorChannelIds[" + to_string(field - 64) + "]";
  } else {
    return false;
  }
  std::vector<std::vector<uint64_t>> rows;
  // Local config validation must not coerce strings/fractions into IDs.
  std::string value = "JSON_VALUE(user_config,'" + path + "')";
  std::string type = "JSON_TYPE(JSON_EXTRACT(user_config,'" + path + "'))";
  if (!select("SELECT CASE WHEN " + type + " IN ('INTEGER','DOUBLE') AND " +
                  value + ">0 AND " + value + "<=2147483647 AND " + value +
                  "=FLOOR(" + value + ") THEN " + value +
                  " ELSE 0 END FROM supla_dev_channel WHERE user_id=" +
                  to_string(user) + " AND id=" + to_string(channel),
              &rows, 1)) {
    return false;
  }
  *out = rows.empty() || rows[0][0] > INT32_MAX ? 0 : rows[0][0];
  return true;
}

bool peer_dao::has_master_dependents(uint32_t channel, bool *out) {
  std::vector<std::vector<uint64_t>> rows;
  if (!select(
          "SELECT COUNT(*) FROM supla_dev_channel WHERE user_id=" +
              to_string(user) +
              " AND type=" + to_string(SUPLA_CHANNELTYPE_HVAC) + " AND id<>" +
              to_string(channel) +
              " AND JSON_VALUE(user_config,'$.masterThermostatChannelId')=" +
              to_string(channel),
          &rows, 1) ||
      rows.size() != 1) {
    return false;
  }
  *out = rows[0][0] != 0;
  return true;
}

}  // namespace supla_suplan
