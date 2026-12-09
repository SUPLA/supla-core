// SPDX-FileCopyrightText: AC SOFTWARE SP. Z O.O.
// SPDX-License-Identifier: GPL-2.0-or-later

#ifndef SUPLA_SUPLAN_PEER_SERVICE_H_
#define SUPLA_SUPLAN_PEER_SERVICE_H_

#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <vector>

#include "proto.h"

namespace supla_suplan {

struct channel_info_t {
  int device = 0;
  int type = 0;
  int function = 0;
  uint32_t device_flags = 0;
  unsigned char number = 0;
  uint32_t action_capabilities = 0;
  bool is_virtual = false;
};
enum class lifecycle_t : uint8_t { active = 1, draining = 2, dormant = 3 };
using acl_t = std::vector<TSuplaSuplanAclEntry>;
struct association_t {
  uint64_t id = 0;
  int source = 0;
  int destination = 0;
  lifecycle_t lifecycle = lifecycle_t::dormant;
  uint32_t generation = 1;
  uint32_t revision = 1;
  uint32_t root = 0;  // Provisioned context, never the current Device root.
  uint32_t provisioned_generation = 0;
  uint64_t dirty_revision = 0;  // 0 when there is no pending runtime work.
  bool source_acked = false;
  bool destination_acked = false;
  bool source_removed = false;
  bool destination_removed = false;
  acl_t acl;
};
struct identity_t {
  uint32_t root = 0;
  std::vector<uint32_t> channels;
};
struct device_info_t {
  uint32_t flags = 0;
  unsigned char protocol = 0;
  bool is_virtual = false;
};
struct endpoint_info_t {
  int id = 0;
  device_info_t device;
  identity_t identity;
  channel_info_t channel;
};
enum class peer_ack_t { provisioned_source, empty_source, empty_destination };
enum class approval_status : uint8_t { none = 0, pending = 1, rejected = 3 };
struct approval_request_t {
  uint8_t permissions = 0;
  approval_status status = approval_status::none;
  bool peer_requested = false;
};

// Each instance owns one existing MariaDB access provider/transaction. Errors
// must fail closed; an absent row is distinguished from a failed SELECT.
class repository {
 public:
  virtual ~repository() = default;
  virtual bool begin(uint64_t id, association_t *a) = 0;
  virtual bool load(uint64_t id, association_t *a) = 0;
  virtual bool acknowledge(const association_t &a, uint32_t root,
                           peer_ack_t ack) = 0;
  virtual bool commit() = 0;
  virtual void rollback() = 0;
  virtual bool identity(int device, identity_t *out) = 0;
  virtual bool accept_identity(int device, const identity_t &identity) = 0;
  virtual bool owner(uint8_t type, uint32_t resource, int *device) = 0;
  virtual bool channel(uint32_t id, channel_info_t *out) { return false; }
  virtual bool device(int id, device_info_t *out) { return false; }
  virtual bool endpoint(uint8_t type, uint32_t resource,
                        endpoint_info_t *out) = 0;
  virtual bool approval_request(int destination, uint32_t resource,
                                approval_request_t *out) {
    *out = {};
    return true;
  }
  virtual bool stream_access(int destination, uint32_t resource,
                             channel_info_t *channel, uint8_t *permissions,
                             bool *ready,
                             TDS_SuplaDeviceChannel_E *metadata = nullptr) {
    return false;
  }
  virtual bool permissions(int destination, uint8_t type, uint32_t resource,
                           bool peer, uint8_t *out) { return false; }
  virtual bool request_pending(int destination, uint32_t resource,
                               uint8_t permissions, uint8_t mode) {
    return false;
  }
  virtual bool binding_granted(int source, int destination, uint32_t resource,
                               uint32_t target, bool *out) { return false; }
  virtual bool project_share(int destination, uint32_t resource,
                             uint32_t target) { return false; }
  virtual bool project_peer(int destination, uint32_t resource) {
    return false;
  }
  virtual bool cleanup_device(int device) { return false; }
  virtual bool cleanup_resource(uint32_t resource) { return false; }
  virtual bool observe_root(uint64_t id);
  virtual bool ack_changed(uint64_t id, uint64_t revision) { return false; }
  // Local-only protected merge validation, never a permission source.
  virtual bool reference(uint32_t channel, uint8_t field, uint32_t *out) {
    *out = 0;
    return true;
  }
  virtual bool has_master_dependents(uint32_t channel, bool *out) {
    *out = false;
    return true;
  }
  virtual bool device_exists(int device) = 0;
  virtual bool owns_acl(int source, int destination, const acl_t &acl);
  // Return query success separately from the authoritative ownership verdict.
  virtual bool check_acl_ownership(int source, int destination,
                                   const acl_t &acl, bool *owned);
  virtual bool for_device(int device, bool include_dormant,
                          std::vector<uint64_t> *out) = 0;
  virtual bool find(int source, int destination, association_t *a) = 0;
};

bool stream_read_supported(const channel_info_t &channel);
bool valid_permissions(uint8_t p);
uint8_t normalize(uint8_t p);
// Effective CONTROL covers READ; only still-missing canonical rights can
// enter a later approval workflow. This helper never creates authorization.
uint8_t missing_permissions(uint8_t requested, uint8_t effective);
bool canonicalize(const acl_t &entries, acl_t *acl);
bool equal_acl(const acl_t &a, const acl_t &b);
bool same_state(const association_t &a, const association_t &b);
TSuplaSuplanPeerContext context(const association_t &a, uint32_t root);
bool matches(const TSuplaSuplanPeerContext &p, const association_t &a);
std::vector<unsigned char> encode_acl(const acl_t &acl);
bool decode_acl(const unsigned char *data, size_t size, acl_t *acl);

// One short-lived lock per association (not a global work lock). Runtime sends
// and mutations use the same gate; transactions end before transport enqueue.
std::shared_ptr<std::mutex> association_gate(uint64_t id);

class peer_service {
 public:
  using factory_t = std::function<std::unique_ptr<repository>()>;
  using changed_callback_t = std::function<void(uint64_t)>;

 private:
  factory_t factory;
  changed_callback_t changed;

 public:
  peer_service(factory_t factory, changed_callback_t changed);
  bool cleanup_ack(const association_t &sent, bool source);
  TSD_SuplaEnsureResourceAccessResult ensure_access(
      int destination, const TDS_SuplaEnsureResourceAccess &request,
      const std::function<bool()> &reconcile = nullptr);
  TSD_SuplaEnsureResourceAccessResult ensure_stream(
      int destination, uint32_t resource, bool allow_approval,
      const std::function<bool()> &reconcile = nullptr,
      bool record_request = false,
      TDS_SuplaDeviceChannel_E *metadata = nullptr);
  TSD_SuplaEnsureResourceShareResult ensure_share(
      int source, const TDS_SuplaEnsureResourceShare &request);
};

}  // namespace supla_suplan
#endif  // SUPLA_SUPLAN_PEER_SERVICE_H_
