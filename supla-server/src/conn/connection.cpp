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

#include "conn/connection.h"

#include <arpa/inet.h>
#include <ifaddrs.h>
#include <linux/if_link.h>
#include <serverstatus.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <atomic>
#include <memory>

#include "client/client.h"
#include "db/database.h"
#include "device/device.h"
#include "log.h"
#include "safearray.h"
#include "srpc/abstract_srpc_call_hanlder_collection.h"
#include "srpc/srpc.h"
#include "srpc/srpc_adapter.h"
#include "sthread.h"
#include "suplan/peer_provisioner.h"
#include "supla-socket.h"
#include "svrcfg.h"
#include "tools.h"

using std::dynamic_pointer_cast;
using std::make_shared;
using std::shared_ptr;
using std::weak_ptr;

#define REGISTER_WAIT_TIMEOUT 10
#define REG_NONE 0
#define REG_DEVICE 1
#define REG_CLIENT 2

#define ACTIVITY_TIMEOUT 120
#define UNHANDLED_CALL_MAXCOUNT 5
#define WAIT_USEC_MIN 100000

void *supla_connection::reg_pending_arr = nullptr;
unsigned int supla_connection::local_ipv4[LOCAL_IPV4_ARRAY_SIZE];
struct timeval supla_connection::reg_limit_exceeded_alert_time = {0, 0};
struct timeval supla_connection::reg_limit_exceeded_time = {0, 0};
bool supla_connection::reject_all_new_connections = false;

// static
int supla_connection::socket_read(void *buf, int count, void *sc) {
  return static_cast<supla_connection *>(sc)->socket_read(buf, count);
}

// static
int supla_connection::socket_write(void *buf, int count, void *sc) {
  return static_cast<supla_connection *>(sc)->socket_write(buf, count);
}

// static
void supla_connection::on_remote_call_received(void *_srpc, unsigned int rr_id,
                                               unsigned int call_id, void *sc,
                                               unsigned char proto_version) {
  static_cast<supla_connection *>(sc)->on_remote_call_received(
      _srpc, rr_id, call_id, proto_version);
}

// static
void supla_connection::on_version_error(void *_srpc,
                                        unsigned char remote_version,
                                        void *sc) {
  int a;

  srpc_sdc_async_versionerror(_srpc, remote_version);

  for (a = 0; a < 20; a++) srpc_iterate(_srpc);
}

// static
void supla_connection::log_limits(void) {
  serverstatus::globalInstance()->currentLine(__FILE__, __LINE__);

  int concurrent_registrations_limit =
      scfg_int(CFG_LIMIT_CONCURRENT_REGISTRATIONS);

  struct timeval now;
  gettimeofday(&now, nullptr);

  if (concurrent_registrations_limit > 0 &&
      supla_connection::registration_pending_count() >=
          concurrent_registrations_limit) {
    if (supla_connection::reg_limit_exceeded_alert_time.tv_sec == 0) {
      supla_log(LOG_ALERT, "Concurrent registration limit exceeded (%i)",
                concurrent_registrations_limit);
      supla_connection::reg_limit_exceeded_alert_time = now;
    } else if (now.tv_sec -
                   supla_connection::reg_limit_exceeded_alert_time.tv_sec >=
               600) {
      supla_log(
          LOG_ALERT,
          "Exceeded number of concurrent registrations takes too long! (%i)",
          concurrent_registrations_limit);
      supla_connection::reg_limit_exceeded_alert_time = now;
      supla_connection::reject_all_new_connections = true;
    }

    supla_connection::reg_limit_exceeded_time = now;

  } else if (supla_connection::reg_limit_exceeded_time.tv_sec &&
             now.tv_sec - supla_connection::reg_limit_exceeded_time.tv_sec >=
                 10) {
    supla_connection::reg_limit_exceeded_time = {0, 0};
    supla_connection::reg_limit_exceeded_alert_time = {0, 0};
    supla_connection::reject_all_new_connections = false;
    supla_log(LOG_INFO,
              "The number of concurrent registrations returned below the "
              "limit");
  }
  serverstatus::globalInstance()->currentLine(__FILE__, __LINE__);
}

// static
bool supla_connection::is_connection_allowed(unsigned int ipv4) {
  if (supla_connection::reject_all_new_connections) {
    //  It also rejects local connections
    //  Monitoring will be able to detect the problem and restart the process
    return false;
  }

  int concurrent_registrations_limit =
      scfg_int(CFG_LIMIT_CONCURRENT_REGISTRATIONS);

  if (concurrent_registrations_limit > 0 &&
      supla_connection::registration_pending_count() >=
          concurrent_registrations_limit) {
    for (int a = 0; a < LOCAL_IPV4_ARRAY_SIZE; a++) {
      if (supla_connection::local_ipv4[a] == 0) {  // end of list
        break;
      } else if (supla_connection::local_ipv4[a] == ipv4) {
        return true;
      }
    }

    return false;
  }

  return true;
}

// static
bool supla_connection::conn_limit_exceeded_hard(void) {
  return supla_connection::reject_all_new_connections;
}

// static
bool supla_connection::conn_limit_exceeded_soft(void) {
  return supla_connection::reg_limit_exceeded_alert_time.tv_sec != 0;
}

// static
void supla_connection::read_local_ipv4_addresses(void) {
  memset(&supla_connection::local_ipv4, 0, sizeof(local_ipv4));

  struct ifaddrs *ifaddr, *ifa;
  struct sockaddr_in *addr;
  int n = 0;

  if (getifaddrs(&ifaddr) == -1) {
    return;
  }

  for (ifa = ifaddr; ifa != nullptr; ifa = ifa->ifa_next) {
    if (ifa && ifa->ifa_addr && ifa->ifa_addr->sa_family == AF_INET) {
      addr = (struct sockaddr_in *)ifa->ifa_addr;
      supla_connection::local_ipv4[n] = htonl(addr->sin_addr.s_addr);

      if (supla_connection::local_ipv4[n] != 0) {
        n++;
      }
    }
  }

  freeifaddrs(ifaddr);
}

// static
void supla_connection::init(void) {
  supla_connection::read_local_ipv4_addresses();
  supla_connection::reg_pending_arr = safe_array_init();
}

// static
void supla_connection::cleanup(void) {
  safe_array_free(supla_connection::reg_pending_arr);
}

// static
int supla_connection::registration_pending_count() {
  return safe_array_count(supla_connection::reg_pending_arr);
}

supla_connection::supla_connection(void *ssd, void *supla_socket,
                                   unsigned int client_ipv4) {
  safe_array_add(supla_connection::reg_pending_arr, this);

  gettimeofday(&this->init_time, nullptr);
  this->client_ipv4 = client_ipv4;
  this->sthread = nullptr;
  this->object = nullptr;
  this->ssd = ssd;
  this->supla_socket = supla_socket;
  this->activity_timeout = ACTIVITY_TIMEOUT;
  this->unhandled_call_counter = 0;
  this->bytes_received = 0;
  this->remote_call_received = false;
  this->security_event_logged = false;

  eh = std::shared_ptr<TEventHandler>(eh_init(), eh_free);
  eh_add_fd(eh.get(), ssocket_supla_socket_getsfd(supla_socket));

  TsrpcParams srpc_params;
  srpc_params_init(&srpc_params);
  srpc_params.user_params = this;
  srpc_params.data_read = &socket_read;
  srpc_params.data_write = &socket_write;
  srpc_params.on_remote_call_received = &on_remote_call_received;
  srpc_params.on_version_error = &on_version_error;
  srpc_params.eh = eh.get();
  _srpc = srpc_init(&srpc_params);
  srpc_adapter = new supla_srpc_adapter(_srpc);

  ssocket_ssl_new(ssd, supla_socket);
}

supla_connection::~supla_connection() {
  srpc_free(_srpc);
  delete srpc_adapter;
  eh.reset();
  ssocket_supla_socket_free(supla_socket);

  safe_array_remove(supla_connection::reg_pending_arr, this);
  supla_log(LOG_DEBUG, "Connection Finished");
}

void supla_connection::on_object_registration_done(void) {
  safe_array_remove(supla_connection::reg_pending_arr, this);
}

std::shared_ptr<supla_abstract_connection_object> supla_connection::get_object(
    void) {
  return object;
}

int supla_connection::socket_read(void *buf, size_t count) {
  int result = ssocket_read(ssd, supla_socket, buf, count);

  if (result > 0) {
    bytes_received += result;
  }

  return result;
}

int supla_connection::socket_write(const void *buf, size_t count) {
  return ssocket_write(ssd, supla_socket, buf, count);
}

void supla_connection::catch_unhandled_call(unsigned int call_id) {
  unhandled_call_counter++;
  if (object == nullptr || !object->is_registered()) {
    log_security_event_with_uint(LOG_WARNING, "unexpected_call_before_register",
                                 "call_id", call_id);
  }

  supla_log(LOG_ERR,
            "Unhandled call %i/%i. NonNullObj: %s Registered: %s. Id: %i. "
            "Device: %s Terminated: %s",
            call_id, unhandled_call_counter, object ? "Yes" : "No",
            object && object->is_registered() ? "yes" : "no",
            object ? object->get_id() : 0,
            object && dynamic_pointer_cast<supla_device>(object) ? "yes" : "no",
            sthread_isterminated(sthread) ? "yes" : "no");

  if (unhandled_call_counter >= UNHANDLED_CALL_MAXCOUNT) {
    supla_log(LOG_ERR, "The number of unhandled calls has been exceeded.");
    terminate();
  }
}

void supla_connection::on_remote_call_received(void *_srpc, unsigned int rr_id,
                                               unsigned int call_id,
                                               unsigned char proto_version) {
  TsrpcReceivedData rd;

  if (srpc_getdata(_srpc, &rd, rr_id) == SUPLA_RESULT_TRUE) {
    remote_call_received = true;

    if (object != nullptr) {
      if (object->get_srpc_call_handler_collection()->handle_call(
              object, srpc_adapter, &rd, call_id, proto_version)) {
        object->update_last_activity_time();
      } else {
        catch_unhandled_call(call_id);
      }
    }

    if (object == nullptr && proto_version < SUPLA_PROTO_VERSION &&
        srpc_get_proto_version(_srpc) != proto_version) {
      supla_log(LOG_DEBUG, "Adjusting protocol version to %i", proto_version);
      srpc_adapter->set_proto_version(proto_version);
    }

    if (object == nullptr) {
      object = std::make_shared<supla_device>(this);
      if (!object->get_srpc_call_handler_collection()->handle_call(
              object, srpc_adapter, &rd, call_id, proto_version)) {
        object = nullptr;
      }
    }

    if (object == nullptr) {
      object = std::make_shared<supla_client>(this);
      if (!object->get_srpc_call_handler_collection()->handle_call(
              object, srpc_adapter, &rd, call_id, proto_version)) {
        object = nullptr;
      }
    }

    if (object == nullptr) {
      catch_unhandled_call(call_id);
    }

    if (call_id == SUPLA_DS_CALL_SET_SUPLAN_SOURCE_ASSOCIATION_RESULT &&
        rd.data.ds_set_suplan_source_association_result) {
      supla_suplan::wipe_key(
          rd.data.ds_set_suplan_source_association_result->PeerKey,
          sizeof(rd.data.ds_set_suplan_source_association_result->PeerKey));
    }
    srpc_rd_free(&rd);
  } else if (call_id == SUPLA_DS_CALL_SUPLAN_DEVICE_IDENTITIES_RESULT &&
             proto_version >= SUPLA_SUPLAN_MIN_PROTO_VERSION &&
             get_protocol_version() >= SUPLA_SUPLAN_MIN_PROTO_VERSION &&
             object && object->is_registered()) {
    auto device = std::dynamic_pointer_cast<supla_device>(object);
    // The decoder rejected this result before normal dispatch. Complete the
    // pending barrier as a failure, using the existing ordinary-sync policy.
    log_security_event_with_uint(LOG_WARNING, "invalid_call_payload",
                                 "call_id", call_id);
    if (device) device->on_suplan_device_identities_result(nullptr);
  } else if (object == nullptr || !object->is_registered()) {
    log_security_event_with_uint(LOG_WARNING, "invalid_call_payload",
                                 "call_id", call_id);
  }
}

void supla_connection::client_ip_as_string(char *buffer, size_t buffer_size) {
  if (buffer_size == 0) {
    return;
  }

  buffer[0] = 0;

  struct in_addr addr;
  addr.s_addr = htonl(client_ipv4);

  if (inet_ntop(AF_INET, &addr, buffer, buffer_size) == nullptr) {
    snprintf(buffer, buffer_size, "0.0.0.0");
  }
}

int supla_connection::get_server_port(void) {
  return ssocket_is_secure(ssd) ? scfg_int(CFG_SSL_PORT)
                                : scfg_int(CFG_TCP_PORT);
}

void supla_connection::log_security_event(int level, const char *reason) {
  if (security_event_logged || client_ipv4 == INADDR_LOOPBACK) {
    return;
  }

  security_event_logged = true;

  char client_ip[INET_ADDRSTRLEN];
  client_ip_as_string(client_ip, sizeof(client_ip));

  supla_log(level,
            "SECURITY: supla-port-abuse reason=%s ip=%s port=%i "
            "secure=%i bytes_received=%llu client_sd=%i thread=%p",
            reason, client_ip, get_server_port(), ssocket_is_secure(ssd),
            bytes_received, get_client_sd(), sthread);
}

void supla_connection::log_security_event_with_uint(int level,
                                                    const char *reason,
                                                    const char *value_name,
                                                    unsigned int value) {
  if (security_event_logged || client_ipv4 == INADDR_LOOPBACK) {
    return;
  }

  security_event_logged = true;

  char client_ip[INET_ADDRSTRLEN];
  client_ip_as_string(client_ip, sizeof(client_ip));

  supla_log(level,
            "SECURITY: supla-port-abuse reason=%s ip=%s port=%i "
            "secure=%i bytes_received=%llu client_sd=%i thread=%p %s=%u",
            reason, client_ip, get_server_port(), ssocket_is_secure(ssd),
            bytes_received, get_client_sd(), sthread, value_name, value);
}

void supla_connection::execute(void *sthread) {
  this->sthread = sthread;

  if (ssocket_accept_ssl(ssd, supla_socket) != 1) {
    terminate();
    return;
  }

  supla_log(LOG_DEBUG, "Connection Started %i, secure=%i", sthread,
            ssocket_is_secure(ssd));

  int wait_usec = WAIT_USEC_MIN;

  while (sthread_isterminated(sthread) == 0) {
    eh_wait(eh.get(), wait_usec);

    if (srpc_iterate(_srpc) == SUPLA_RESULT_FALSE) {
      if (object == nullptr || !object->is_registered()) {
        TsrpcIterateReason srpc_reason = srpc_get_last_iterate_reason(_srpc);

        switch (srpc_reason) {
          case SRPC_ITERATE_REASON_PROTOCOL_ERROR:
            log_security_event(LOG_WARNING, "invalid_protocol_data");
            break;
          case SRPC_ITERATE_REASON_INPUT_BUFFER_OVERFLOW:
            log_security_event(LOG_WARNING, "input_buffer_overflow");
            break;
          case SRPC_ITERATE_REASON_VERSION_ERROR:
            break;
          case SRPC_ITERATE_REASON_SOCKET_CLOSED:
            if (bytes_received == 0) {
              log_security_event(LOG_NOTICE,
                                 "connection_closed_without_communication");
            } else if (!remote_call_received) {
              log_security_event(
                  LOG_NOTICE,
                  "connection_closed_after_incomplete_communication");
            } else if (object == nullptr) {
              log_security_event(LOG_NOTICE,
                                 "connection_closed_before_registration");
            }
            break;
          default:
            break;
        }
      }
      break;
    }

    if (object == nullptr || !object->is_registered()) {
      // TERMINATE IF REGISTRATION TIMEOUT
      struct timeval now;
      gettimeofday(&now, nullptr);

      if (now.tv_sec - init_time.tv_sec >= REGISTER_WAIT_TIMEOUT) {
        terminate();
        if (bytes_received == 0) {
          log_security_event(LOG_NOTICE,
                             "registration_timeout_no_communication");
        } else if (!remote_call_received) {
          log_security_event(
              LOG_NOTICE, "registration_timeout_incomplete_communication");
        } else if (object == nullptr) {
          log_security_event(LOG_NOTICE,
                             "registration_timeout_before_registration");
        } else {
          log_security_event(LOG_NOTICE, "registration_timeout");
        }
        break;
      }

    } else {
      object->iterate();

      int time_to_inactive =
          get_activity_timeout() - object->get_activity_delay();

      if (time_to_inactive <= 0) {
        if (object->is_sleeping_object()) {
          supla_log(LOG_DEBUG, "Sleeping device %i", sthread);
        } else {
          terminate();
          supla_log(LOG_DEBUG, "Activity timeout %i, %i", sthread,
                    object->get_activity_delay());
        }
        break;
      } else {
        wait_usec = object->wait_time_usec();
        time_to_inactive *= 1000000;
        if (wait_usec > time_to_inactive) {
          wait_usec = time_to_inactive;
        }
      }

      if (wait_usec < WAIT_USEC_MIN) {
        wait_usec = WAIT_USEC_MIN;
      }
    }
  }

  if (object != nullptr) {
    object->connection_will_close();
  }

  srpc_adapter->lock();
  ssocket_supla_socket_close(supla_socket);
  srpc_adapter->unlock();

  if (object != nullptr) {
    if (object->is_sleeping_object()) {
      unsigned int time_to_wakeup_msec = object->get_time_to_wakeup_msec();

      if (time_to_wakeup_msec > 0) {
        while (time_to_wakeup_msec > 0 && sthread_isterminated(sthread) == 0) {
          if (time_to_wakeup_msec >= 1000) {
            time_to_wakeup_msec -= 1000;
            usleep(1000000);
          } else {
            usleep(time_to_wakeup_msec * 1000);
            time_to_wakeup_msec = 0;
          }
        }
      }
    }

    weak_ptr<supla_abstract_connection_object> _object = object;
    object = nullptr;

    {
      long deadlock_counter = 0;

      while (!_object.expired()) {
        usleep(deadlock_counter < 100000 ? 100 : 100000);
        deadlock_counter++;
        if (deadlock_counter == 100000) {
          supla_log(LOG_WARNING,
                    "Too long waiting time to release the object! %p, %i, %i",
                    sthread, _object.use_count(), st_app_terminate);
        }
      }

      if (deadlock_counter > 100000) {
        supla_log(LOG_INFO, "The object has been released. %p, %lu, %i",
                  sthread, deadlock_counter, st_app_terminate);
      }
    }
  }
}

void supla_connection::terminate(void) {
  sthread_terminate(sthread, false);
  eh_raise_event(eh.get());
}

unsigned int supla_connection::get_client_ipv4(void) { return client_ipv4; }

int supla_connection::get_client_sd(void) {
  return ssocket_supla_socket_getsfd(supla_socket);
}

supla_abstract_srpc_adapter *supla_connection::get_srpc_adapter(void) {
  return srpc_adapter;
}

void supla_connection::set_activity_timeout(unsigned char timeout) {
  activity_timeout = timeout;
}

unsigned char supla_connection::get_activity_timeout(void) {
  return activity_timeout;
}

unsigned char supla_connection::get_protocol_version(void) {
  return srpc_get_proto_version(_srpc);
}

void supla_connection::raise_event(void) { eh_raise_event(eh.get()); }

std::function<void()> supla_connection::event_notifier() const {
  return [event = std::weak_ptr<TEventHandler>(eh)] {
    if (auto current = event.lock()) eh_raise_event(current.get());
  };
}

uint64_t supla_connection::next_session() {
  static std::atomic<uint64_t> next{0};
  return ++next;
}

bool supla_connection::is_secure() const {
  return ssd && ssocket_is_secure(ssd);
}
