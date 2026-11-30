// SPDX-FileCopyrightText: AC SOFTWARE SP. Z O.O.
// SPDX-License-Identifier: GPL-2.0-or-later

#include "SrpcTest.h"

#include <stddef.h>

#include <cstdio>
#include <vector>

#include "gtest/gtest.h"  // NOLINT
#include "log.h"

namespace {

using std::vector;

#define SRPC_QUEUE_SIZE 10
#define MAX_CALL_ID 10000
#define BUFFER_MAX_SIZE 131072
#define DECLARE_WITH_RANDOM(TYPE, VAR) \
  TYPE VAR;                            \
  set_random(&VAR, sizeof(TYPE));

#define SRPC_CALL_WITH_NO_DATA(spc_function, call_id) \
  TEST_F(SrpcTest, spc_function) {                    \
    data_read_result = -1;                            \
    srpc = srpcInit();                                \
    ASSERT_FALSE(srpc == NULL);                       \
    ASSERT_GT(spc_function(srpc), 0);                 \
    SendAndReceive(call_id, 23);                      \
    ASSERT_TRUE(cr_rd.data.dcs_ping == NULL);         \
    srpc_free(srpc);                                  \
    srpc = NULL;                                      \
  }

#define SRPC_CALL_BASIC_TEST(spc_function, structure_name, call_id, \
                             expected_data_size, rd_data_variable)  \
  TEST_F(SrpcTest, spc_function) {                                  \
    data_read_result = -1;                                          \
    srpc = srpcInit();                                              \
    ASSERT_FALSE(srpc == NULL);                                     \
    DECLARE_WITH_RANDOM(structure_name, param);                     \
    ASSERT_GT(spc_function(srpc, &param), 0);                       \
    SendAndReceive(call_id, expected_data_size);                    \
    ASSERT_FALSE(cr_rd.data.rd_data_variable == NULL);              \
    ASSERT_EQ(0, memcmp(cr_rd.data.rd_data_variable, &param,        \
                        sizeof(structure_name)));                   \
    free(cr_rd.data.rd_data_variable);                              \
    srpc_free(srpc);                                                \
    srpc = NULL;                                                    \
  }

#define SRPC_CALL_BASIC_TEST_WITH_SIZE_PARAM(                                \
    spc_function, structure_name, call_id, expected_data_size1,              \
    expected_data_size2, rd_data_variable, max_size, subparam_name,          \
    size_subparam_name)                                                      \
  TEST_F(SrpcTest, spc_function##_with_over_size) {                          \
    data_read_result = -1;                                                   \
    srpc = srpcInit();                                                       \
    ASSERT_FALSE(expected_data_size1 == expected_data_size2);                \
    ASSERT_FALSE(srpc == NULL);                                              \
    DECLARE_WITH_RANDOM(structure_name, param);                              \
    param.size_subparam_name = max_size + 1;                                 \
    ASSERT_EQ(spc_function(srpc, &param), 0);                                \
    srpc_free(srpc);                                                         \
    srpc = NULL;                                                             \
  }                                                                          \
                                                                             \
  TEST_F(SrpcTest, spc_function##_with_minimum_size) {                       \
    data_read_result = -1;                                                   \
    srpc = srpcInit();                                                       \
    ASSERT_FALSE(srpc == NULL);                                              \
    DECLARE_WITH_RANDOM(structure_name, param);                              \
    param.size_subparam_name = 0;                                            \
    ASSERT_GT(spc_function(srpc, &param), 0);                                \
    SendAndReceive(call_id, expected_data_size1);                            \
    ASSERT_FALSE(cr_rd.data.rd_data_variable == NULL);                       \
    ASSERT_EQ(0,                                                             \
              memcmp(cr_rd.data.rd_data_variable, &param,                    \
                     sizeof(structure_name) - sizeof(param.subparam_name))); \
    free(cr_rd.data.rd_data_variable);                                       \
    srpc_free(srpc);                                                         \
    srpc = NULL;                                                             \
  }                                                                          \
                                                                             \
  TEST_F(SrpcTest, spc_function##_with_full_size) {                          \
    data_read_result = -1;                                                   \
    srpc = srpcInit();                                                       \
    ASSERT_FALSE(srpc == NULL);                                              \
    DECLARE_WITH_RANDOM(structure_name, param);                              \
    param.size_subparam_name = max_size;                                     \
    ASSERT_GT(spc_function(srpc, &param), 0);                                \
    SendAndReceive(call_id, expected_data_size2);                            \
    ASSERT_FALSE(cr_rd.data.rd_data_variable == NULL);                       \
    ASSERT_EQ(0, memcmp(cr_rd.data.rd_data_variable, &param,                 \
                        sizeof(structure_name)));                            \
    free(cr_rd.data.rd_data_variable);                                       \
    srpc_free(srpc);                                                         \
    srpc = NULL;                                                             \
  }

#define SRPC_CALL_CHANNEL_PACK_UPDATE_TEST_WITH_SIZE_PARAM(                \
    spc_function, structure_name1, structure_name2, call_id,               \
    expected_data_size1, expected_data_size2, rd_data_variable)            \
  TEST_F(SrpcTest, spc_function##_with_over_size) {                        \
    data_read_result = -1;                                                 \
    srpc = srpcInit();                                                     \
    ASSERT_FALSE(srpc == NULL);                                            \
    DECLARE_WITH_RANDOM(structure_name1, channel_pack);                    \
    channel_pack.count = SUPLA_CHANNELPACK_MAXCOUNT + 1;                   \
    ASSERT_EQ(spc_function(srpc, &channel_pack), 0);                       \
    srpc_free(srpc);                                                       \
    srpc = NULL;                                                           \
  }                                                                        \
                                                                           \
  TEST_F(SrpcTest, spc_function##_with_zero_size) {                        \
    data_read_result = -1;                                                 \
    srpc = srpcInit();                                                     \
    ASSERT_FALSE(srpc == NULL);                                            \
    DECLARE_WITH_RANDOM(structure_name1, channel_pack);                    \
    channel_pack.count = 0;                                                \
    ASSERT_EQ(spc_function(srpc, &channel_pack), 0);                       \
    srpc_free(srpc);                                                       \
    srpc = NULL;                                                           \
  }                                                                        \
                                                                           \
  TEST_F(SrpcTest, spc_function##_with_caption_over_size) {                \
    data_read_result = -1;                                                 \
    srpc = srpcInit();                                                     \
    ASSERT_FALSE(srpc == NULL);                                            \
    DECLARE_WITH_RANDOM(structure_name1, channel_pack);                    \
    channel_pack.count = SUPLA_CHANNELPACK_MAXCOUNT;                       \
    channel_pack.items[0].CaptionSize = SUPLA_CHANNEL_CAPTION_MAXSIZE + 1; \
    for (int a = 1; a < SUPLA_CHANNELPACK_MAXCOUNT; a++) {                 \
      channel_pack.items[a].CaptionSize = SUPLA_CHANNEL_CAPTION_MAXSIZE;   \
    }                                                                      \
    ASSERT_GT(spc_function(srpc, &channel_pack), 0);                       \
    SendAndReceive(call_id, expected_data_size1);                          \
    ASSERT_FALSE(cr_rd.data.rd_data_variable == NULL);                     \
    ASSERT_EQ(cr_rd.data.rd_data_variable->count,                          \
              SUPLA_CHANNELPACK_MAXCOUNT - 1);                             \
    ASSERT_EQ(cr_rd.data.rd_data_variable->total_left,                     \
              channel_pack.total_left);                                    \
    for (int a = 0; a < SUPLA_CHANNELPACK_MAXCOUNT - 1; a++) {             \
      ASSERT_EQ(                                                           \
          memcmp(&cr_rd.data.rd_data_variable->items[a],                   \
                 &channel_pack.items[a + 1],                               \
                 sizeof(structure_name2) - SUPLA_CHANNEL_CAPTION_MAXSIZE + \
                     channel_pack.items[a + 1].CaptionSize),               \
          0);                                                              \
    }                                                                      \
    free(cr_rd.data.rd_data_variable);                                     \
    srpc_free(srpc);                                                       \
    srpc = NULL;                                                           \
  }                                                                        \
                                                                           \
  TEST_F(SrpcTest, spc_function##_with_full_size) {                        \
    data_read_result = -1;                                                 \
    srpc = srpcInit();                                                     \
    ASSERT_FALSE(srpc == NULL);                                            \
    DECLARE_WITH_RANDOM(structure_name1, channel_pack);                    \
    channel_pack.count = SUPLA_CHANNELPACK_MAXCOUNT;                       \
    for (int a = 0; a < SUPLA_CHANNELPACK_MAXCOUNT; a++) {                 \
      channel_pack.items[a].CaptionSize = SUPLA_CHANNEL_CAPTION_MAXSIZE;   \
    }                                                                      \
    ASSERT_GT(spc_function(srpc, &channel_pack), 0);                       \
    SendAndReceive(call_id, expected_data_size2);                          \
    ASSERT_FALSE(cr_rd.data.rd_data_variable == NULL);                     \
    ASSERT_EQ(0, memcmp(cr_rd.data.rd_data_variable, &channel_pack,        \
                        sizeof(structure_name1)));                         \
    free(cr_rd.data.rd_data_variable);                                     \
    srpc_free(srpc);                                                       \
    srpc = NULL;                                                           \
  }

#define SRPC_CALL_CHANNEL_VALUEPACK_UPDATE_TEST_WITH_SIZE_PARAM(      \
    spc_function, structure_name1, structure_name2, call_id,          \
    expected_data_size1, expected_data_size2, rd_data_variable)       \
  TEST_F(SrpcTest, spc_function##_with_over_size) {                   \
    data_read_result = -1;                                            \
    srpc = srpcInit();                                                \
    ASSERT_FALSE(srpc == NULL);                                       \
    DECLARE_WITH_RANDOM(structure_name1, pack);                       \
    pack.count = SUPLA_CHANNELVALUE_PACK_MAXCOUNT + 1;                \
    ASSERT_EQ(spc_function(srpc, &pack), 0);                          \
    srpc_free(srpc);                                                  \
    srpc = NULL;                                                      \
  }                                                                   \
                                                                      \
  TEST_F(SrpcTest, spc_function##_with_zero_size) {                   \
    data_read_result = -1;                                            \
    srpc = srpcInit();                                                \
    ASSERT_FALSE(srpc == NULL);                                       \
    DECLARE_WITH_RANDOM(structure_name1, pack);                       \
    pack.count = SUPLA_CHANNELVALUE_PACK_MAXCOUNT + 1;                \
    ASSERT_EQ(spc_function(srpc, &pack), 0);                          \
    srpc_free(srpc);                                                  \
    srpc = NULL;                                                      \
  }                                                                   \
                                                                      \
  TEST_F(SrpcTest, spc_function##_with_full_size) {                   \
    data_read_result = -1;                                            \
    srpc = srpcInit();                                                \
    ASSERT_FALSE(srpc == NULL);                                       \
    DECLARE_WITH_RANDOM(structure_name1, pack);                       \
    pack.count = SUPLA_CHANNELVALUE_PACK_MAXCOUNT;                    \
    ASSERT_GT(spc_function(srpc, &pack), 0);                          \
    SendAndReceive(call_id, expected_data_size1);                     \
    ASSERT_FALSE(cr_rd.data.rd_data_variable == NULL);                \
    ASSERT_EQ(0, memcmp(cr_rd.data.rd_data_variable, &pack,           \
                        sizeof(structure_name1)));                    \
    free(cr_rd.data.rd_data_variable);                                \
    srpc_free(srpc);                                                  \
    srpc = NULL;                                                      \
  }                                                                   \
                                                                      \
  TEST_F(SrpcTest, spc_function##_with_minimum_size) {                \
    data_read_result = -1;                                            \
    srpc = srpcInit();                                                \
    ASSERT_FALSE(srpc == NULL);                                       \
    DECLARE_WITH_RANDOM(structure_name1, pack);                       \
    pack.count = 1;                                                   \
    ASSERT_GT(spc_function(srpc, &pack), 0);                          \
    SendAndReceive(call_id, expected_data_size2);                     \
    ASSERT_FALSE(cr_rd.data.rd_data_variable == NULL);                \
    ASSERT_EQ(0, memcmp(cr_rd.data.rd_data_variable, &pack,           \
                        sizeof(structure_name1) -                     \
                            ((SUPLA_CHANNELVALUE_PACK_MAXCOUNT - 1) * \
                             sizeof(structure_name2))));              \
    free(cr_rd.data.rd_data_variable);                                \
    srpc_free(srpc);                                                  \
    srpc = NULL;                                                      \
  }

#define SRPC_CALL_BASIC_TEST_WITH_CAPTION(                        \
    spc_function, structure_name, call_id, expected_data_size1,   \
    expected_data_size2, rd_data_variable, max_size)              \
  SRPC_CALL_BASIC_TEST_WITH_SIZE_PARAM(                           \
      spc_function, structure_name, call_id, expected_data_size1, \
      expected_data_size2, rd_data_variable, max_size, Caption, CaptionSize)

static char sproto_tag[SUPLA_TAG_SIZE] = {'S', 'U', 'P', 'L', 'A'};

class SrpcTest : public ::testing::Test {
 protected:
  _supla_int_t data_read_result;
  _supla_int_t data_write_result;
  unsigned char remote_version;

  unsigned int seed;
  void *srpc;
  char *data_read;
  char *data_write;
  _supla_int_t data_write_size;
  void *srpcInit(void);
  void srpcCallAllowed(int min_version, vector<int> call_ids);

  unsigned _supla_int_t cr_rr_id;
  unsigned _supla_int_t cr_call_id;
  unsigned char cr_proto_version;
  TsrpcReceivedData cr_rd;
  int packet_log_calls = 0;

  void set_random(void *ptr, unsigned int size);
  vector<int> get_call_ids(int version);

 public:
  virtual void SetUp();
  virtual void TearDown();
  _supla_int_t DataRead(void *buf, _supla_int_t count);
  _supla_int_t DataWrite(void *buf, _supla_int_t count);
  void SendAndReceive(unsigned int ExpectedCallType, int ExpectedSize);
  void ReceiveSuplanMalformed(unsigned int call_id, void *data, int size);
  void OnVersionError(unsigned char remote_version);
  void OnRemoteCallReceived(unsigned _supla_int_t rr_id,
                            unsigned _supla_int_t call_id,
                            unsigned char proto_version);
};

_supla_int_t srpc_data_read(void *buf, _supla_int_t count, void *user_params) {
  return static_cast<SrpcTest *>(user_params)->DataRead(buf, count);
}

_supla_int_t srpc_data_write(void *buf, _supla_int_t count, void *user_params) {
  return static_cast<SrpcTest *>(user_params)->DataWrite(buf, count);
}

void srpc_event_OnVersionError(void *_srpc, unsigned char remote_version,
                               void *user_params) {
  return static_cast<SrpcTest *>(user_params)->OnVersionError(remote_version);
}

void srpc_on_remote_call_received(void *_srpc, unsigned _supla_int_t rr_id,
                                  unsigned _supla_int_t call_id,
                                  void *user_params,
                                  unsigned char proto_version) {
  return static_cast<SrpcTest *>(user_params)
      ->OnRemoteCallReceived(rr_id, call_id, proto_version);
}

void SrpcTest::SetUp() {
  data_read = NULL;
  data_write = NULL;
  data_write_size = 0;
  srpc = NULL;
  remote_version = 0;
  data_read_result = 0;
  data_write_result = 0;
  cr_rr_id = 0;
  cr_call_id = 0;
  cr_proto_version = 0;
  memset(&cr_rd, 0, sizeof(TsrpcReceivedData));

  struct timeval tv;
  gettimeofday(&tv, NULL);
  seed = tv.tv_sec + tv.tv_usec;
}

void SrpcTest::TearDown() {
  if (data_read != NULL) {
    free(data_read);
    data_read = NULL;
  }

  if (data_write != NULL) {
    free(data_write);
    data_write = NULL;
  }

  if (srpc != NULL) {
    srpc_free(srpc);
    srpc = NULL;
  }
}

void *SrpcTest::srpcInit(void) {
  TsrpcParams params;
  srpc_params_init(&params);
  params.user_params = this;
  params.data_read = &srpc_data_read;
  params.data_write = &srpc_data_write;
  params.on_version_error = &srpc_event_OnVersionError;
  params.on_remote_call_received = &srpc_on_remote_call_received;
#if defined(__SUPLA_SERVER) && defined(SRPC_WITH_PACKET_LOG_HOOKS)
  params.on_packet_sent = [](void *, unsigned int, void *, unsigned int,
                             void *user) {
    ++static_cast<SrpcTest *>(user)->packet_log_calls;
  };
  params.on_packet_received = params.on_packet_sent;
#endif

  return srpc_init(&params);
}

TEST_F(SrpcTest, init) {
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);
  ASSERT_EQ(SUPLA_PROTO_VERSION, srpc_get_proto_version(srpc));
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, set_proto) {
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);
  ASSERT_EQ(SUPLA_PROTO_VERSION, srpc_get_proto_version(srpc));
  srpc_set_proto_version(srpc, SUPLA_PROTO_VERSION_MIN);
  ASSERT_EQ(SUPLA_PROTO_VERSION_MIN, srpc_get_proto_version(srpc));
  srpc_free(srpc);
  srpc = NULL;
}

void SrpcTest::srpcCallAllowed(int min_version, vector<int> call_ids) {
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);
  ASSERT_NE(call_ids.size(), (const long unsigned int)0);
  srpc_set_proto_version(srpc, min_version);

  int n = 0;
  for (auto it = call_ids.begin(); it != call_ids.end(); it++) {
    ASSERT_TRUE(*it <= MAX_CALL_ID);
    ASSERT_EQ(srpc_call_allowed(srpc, *it), 1);

    n++;
    ASSERT_TRUE(n <= MAX_CALL_ID);
  }

  srpc_free(srpc);
  srpc = NULL;
}

void SrpcTest::set_random(void *ptr, unsigned int size) {
  for (unsigned int a = 0; a < size; a++) {
    ((char *)ptr)[a] = rand_r(&seed);
  }
}

vector<int> SrpcTest::get_call_ids(int version) {
  switch (version) {
    case 1:
      return {SUPLA_DCS_CALL_GETVERSION,
              SUPLA_SDC_CALL_GETVERSION_RESULT,
              SUPLA_SDC_CALL_VERSIONERROR,
              SUPLA_DCS_CALL_PING_SERVER,
              SUPLA_SDC_CALL_PING_SERVER_RESULT,
              SUPLA_DS_CALL_REGISTER_DEVICE,
              SUPLA_SD_CALL_REGISTER_DEVICE_RESULT,
              SUPLA_CS_CALL_REGISTER_CLIENT,
              SUPLA_SC_CALL_REGISTER_CLIENT_RESULT,
              SUPLA_DS_CALL_DEVICE_CHANNEL_VALUE_CHANGED,
              SUPLA_SD_CALL_CHANNEL_SET_VALUE,
              SUPLA_DS_CALL_CHANNEL_SET_VALUE_RESULT,
              SUPLA_SC_CALL_LOCATION_UPDATE,
              SUPLA_SC_CALL_LOCATIONPACK_UPDATE,
              SUPLA_SC_CALL_CHANNELPACK_UPDATE,
              SUPLA_SC_CALL_CHANNEL_VALUE_UPDATE,
              SUPLA_CS_CALL_GET_NEXT,
              SUPLA_SC_CALL_EVENT,
              SUPLA_CS_CALL_CHANNEL_SET_VALUE};
    case 2:
      return {SUPLA_DS_CALL_REGISTER_DEVICE_B,
              SUPLA_DCS_CALL_SET_ACTIVITY_TIMEOUT,
              SUPLA_SDC_CALL_SET_ACTIVITY_TIMEOUT_RESULT};
    case 3:
      return {SUPLA_CS_CALL_CHANNEL_SET_VALUE_B};
    case 5:
      return {SUPLA_DS_CALL_GET_FIRMWARE_UPDATE_URL,
              SUPLA_SD_CALL_GET_FIRMWARE_UPDATE_URL_RESULT};
    case 6:
      return {SUPLA_DS_CALL_REGISTER_DEVICE_C, SUPLA_CS_CALL_REGISTER_CLIENT_B};

    case 7:
      return {SUPLA_CS_CALL_REGISTER_CLIENT_C, SUPLA_DS_CALL_REGISTER_DEVICE_D,
              SUPLA_DCS_CALL_GET_REGISTRATION_ENABLED,
              SUPLA_SDC_CALL_GET_REGISTRATION_ENABLED_RESULT};
    case 8:
      return {SUPLA_SC_CALL_CHANNELPACK_UPDATE_B};
    case 9:
      return {SUPLA_SC_CALL_REGISTER_CLIENT_RESULT_B,
              SUPLA_SC_CALL_CHANNELGROUP_PACK_UPDATE,
              SUPLA_SC_CALL_CHANNELGROUP_RELATION_PACK_UPDATE,
              SUPLA_SC_CALL_CHANNELVALUE_PACK_UPDATE, SUPLA_CS_CALL_SET_VALUE};
    case 10:
      return {SUPLA_DS_CALL_DEVICE_CHANNEL_EXTENDEDVALUE_CHANGED,
              SUPLA_SC_CALL_CHANNELEXTENDEDVALUE_PACK_UPDATE,
              SUPLA_CS_CALL_OAUTH_TOKEN_REQUEST,
              SUPLA_SC_CALL_OAUTH_TOKEN_REQUEST_RESULT,
              SUPLA_DS_CALL_REGISTER_DEVICE_E,
              SUPLA_CS_CALL_SUPERUSER_AUTHORIZATION_REQUEST,
              SUPLA_SC_CALL_SUPERUSER_AUTHORIZATION_RESULT,
              SUPLA_CS_CALL_DEVICE_CALCFG_REQUEST,
              SUPLA_SC_CALL_DEVICE_CALCFG_RESULT,
              SUPLA_SD_CALL_DEVICE_CALCFG_REQUEST,
              SUPLA_DS_CALL_DEVICE_CALCFG_RESULT,
              SUPLA_SC_CALL_CHANNELPACK_UPDATE_C,
              SUPLA_SC_CALL_CHANNELGROUP_PACK_UPDATE_B};
    case 11:
      return {SUPLA_DCS_CALL_GET_USER_LOCALTIME,
              SUPLA_DCS_CALL_GET_USER_LOCALTIME_RESULT,
              SUPLA_CS_CALL_DEVICE_CALCFG_REQUEST_B};
    case 12:
      return {SUPLA_CS_CALL_REGISTER_CLIENT_D,
              SUPLA_CSD_CALL_GET_CHANNEL_STATE,
              SUPLA_DSC_CALL_CHANNEL_STATE_RESULT,
              SUPLA_CS_CALL_GET_CHANNEL_BASIC_CFG,
              SUPLA_SC_CALL_CHANNEL_BASIC_CFG_RESULT,
              SUPLA_CS_CALL_SET_CHANNEL_FUNCTION,
              SUPLA_SC_CALL_SET_CHANNEL_FUNCTION_RESULT,
              SUPLA_DCS_CALL_SET_CHANNEL_CAPTION,
              SUPLA_SCD_CALL_SET_CHANNEL_CAPTION_RESULT,
              SUPLA_CS_CALL_CLIENTS_RECONNECT_REQUEST,
              SUPLA_SC_CALL_CLIENTS_RECONNECT_REQUEST_RESULT,
              SUPLA_CS_CALL_SET_REGISTRATION_ENABLED,
              SUPLA_SC_CALL_SET_REGISTRATION_ENABLED_RESULT,
              SUPLA_CS_CALL_DEVICE_RECONNECT_REQUEST,
              SUPLA_SC_CALL_DEVICE_RECONNECT_REQUEST_RESULT,
              SUPLA_DS_CALL_DEVICE_CHANNEL_VALUE_CHANGED_B,
              SUPLA_DS_CALL_DEVICE_CHANNEL_VALUE_CHANGED_C,
              SUPLA_DS_CALL_GET_CHANNEL_FUNCTIONS,
              SUPLA_SD_CALL_GET_CHANNEL_FUNCTIONS_RESULT,
              SUPLA_CS_CALL_GET_SUPERUSER_AUTHORIZATION_RESULT};
    case 13:
      return {SUPLA_SD_CALL_CHANNELGROUP_SET_VALUE};
    case 14:
      return {SUPLA_CS_CALL_SET_LOCATION_CAPTION,
              SUPLA_SC_CALL_SET_LOCATION_CAPTION_RESULT};
    case 15:
      return {SUPLA_SC_CALL_CHANNELPACK_UPDATE_D,
              SUPLA_SC_CALL_CHANNEL_VALUE_UPDATE_B,
              SUPLA_SC_CALL_CHANNELVALUE_PACK_UPDATE_B};

    case 16:
      return {SUPLA_DS_CALL_GET_CHANNEL_CONFIG,
              SUPLA_SD_CALL_GET_CHANNEL_CONFIG_RESULT,
              SUPLA_DS_CALL_ACTIONTRIGGER};

    case 17:
      return {SUPLA_CS_CALL_TIMER_ARM, SUPLA_SC_CALL_REGISTER_CLIENT_RESULT_C};

    case 18:
      return {SUPLA_SC_CALL_SCENE_PACK_UPDATE,
              SUPLA_SC_CALL_SCENE_STATE_PACK_UPDATE};
    case 19:
      return {SUPLA_CS_CALL_EXECUTE_ACTION,
              SUPLA_CS_CALL_EXECUTE_ACTION_WITH_AUTH,
              SUPLA_SC_CALL_ACTION_EXECUTION_RESULT,
              SUPLA_SC_CALL_REGISTER_CLIENT_RESULT_D,
              SUPLA_CS_CALL_GET_CHANNEL_VALUE_WITH_AUTH,
              SUPLA_SC_CALL_GET_CHANNEL_VALUE_RESULT,
              SUPLA_CS_CALL_SET_SCENE_CAPTION,
              SUPLA_SC_CALL_SET_SCENE_CAPTION_RESULT};

    case 20:
      return {SUPLA_DS_CALL_REGISTER_PUSH_NOTIFICATION,
              SUPLA_DS_CALL_SEND_PUSH_NOTIFICATION,
              SUPLA_CS_CALL_REGISTER_PN_CLIENT_TOKEN,
              SUPLA_SC_CALL_REGISTER_PN_CLIENT_TOKEN_RESULT,
              SUPLA_CS_CALL_SET_CHANNEL_GROUP_CAPTION,
              SUPLA_SC_CALL_SET_CHANNEL_GROUP_CAPTION_RESULT};

    case 21:
      return {SUPLA_DS_CALL_SET_CHANNEL_CONFIG,
              SUPLA_SD_CALL_SET_CHANNEL_CONFIG_RESULT,
              SUPLA_SD_CALL_SET_CHANNEL_CONFIG,
              SUPLA_DS_CALL_SET_CHANNEL_CONFIG_RESULT,
              SUPLA_DS_CALL_SET_DEVICE_CONFIG,
              SUPLA_SD_CALL_SET_DEVICE_CONFIG_RESULT,
              SUPLA_SD_CALL_SET_DEVICE_CONFIG,
              SUPLA_DS_CALL_SET_DEVICE_CONFIG_RESULT,
              SUPLA_SC_CALL_CHANNEL_RELATION_PACK_UPDATE,
              SUPLA_CS_CALL_GET_CHANNEL_CONFIG,
              SUPLA_SC_CALL_CHANNEL_CONFIG_UPDATE_OR_RESULT,
              SUPLA_CS_CALL_SET_CHANNEL_CONFIG,
              SUPLA_CS_CALL_GET_DEVICE_CONFIG,
              SUPLA_SC_CALL_DEVICE_CONFIG_UPDATE_OR_RESULT,
              SUPLA_SD_CALL_CHANNEL_CONFIG_FINISHED};
    case 23:
      return {SUPLA_SC_CALL_CHANNELPACK_UPDATE_E,
              SUPLA_DS_CALL_REGISTER_DEVICE_F};

    case 25:
      return {SUPLA_DS_CALL_REGISTER_DEVICE_G,
              SUPLA_SD_CALL_REGISTER_DEVICE_RESULT_B,
              SUPLA_DS_CALL_SET_SUBDEVICE_DETAILS};

    case 26:
      return {SUPLA_SC_CALL_CHANNEL_STATE_PACK_UPDATE};
    case 29:
      return {SUPLA_SD_CALL_DEVICE_SYNC_DONE};
    case 30:
      return {SUPLA_SD_CALL_SUPLAN_DEVICE_IDENTITIES,
              SUPLA_DS_CALL_SUPLAN_DEVICE_IDENTITIES_RESULT,
              SUPLA_SD_CALL_SET_SUPLAN_SOURCE_ASSOCIATION,
              SUPLA_DS_CALL_SET_SUPLAN_SOURCE_ASSOCIATION_RESULT,
              SUPLA_SD_CALL_SET_SUPLAN_DESTINATION_ASSOCIATION,
              SUPLA_DS_CALL_SET_SUPLAN_DESTINATION_ASSOCIATION_RESULT,
              SUPLA_DS_CALL_ENSURE_SUPLAN_RESOURCE_ACCESS,
              SUPLA_SD_CALL_ENSURE_SUPLAN_RESOURCE_ACCESS_RESULT,
              SUPLA_DS_CALL_ENSURE_SUPLAN_RESOURCE_SHARE,
              SUPLA_SD_CALL_ENSURE_SUPLAN_RESOURCE_SHARE_RESULT,
              SUPLA_SD_CALL_REMOTE_CHANNEL_STATE};
  }

  return {};
}

/*
//---------------------------------------------------------
// CALL ALLOWED
//---------------------------------------------------------
*/

TEST_F(SrpcTest, call_allowed_v1) { srpcCallAllowed(1, get_call_ids(1)); }

TEST_F(SrpcTest, call_allowed_v2) { srpcCallAllowed(2, get_call_ids(2)); }

TEST_F(SrpcTest, call_allowed_v3) { srpcCallAllowed(3, get_call_ids(3)); }

TEST_F(SrpcTest, call_allowed_v5) { srpcCallAllowed(5, get_call_ids(5)); }

TEST_F(SrpcTest, call_allowed_v6) { srpcCallAllowed(6, get_call_ids(6)); }

TEST_F(SrpcTest, call_allowed_v7) { srpcCallAllowed(7, get_call_ids(7)); }

TEST_F(SrpcTest, call_allowed_v8) { srpcCallAllowed(8, get_call_ids(8)); }

TEST_F(SrpcTest, call_allowed_v9) { srpcCallAllowed(9, get_call_ids(9)); }

TEST_F(SrpcTest, call_allowed_v10) { srpcCallAllowed(10, get_call_ids(10)); }

TEST_F(SrpcTest, call_allowed_v11) { srpcCallAllowed(11, get_call_ids(11)); }

TEST_F(SrpcTest, call_allowed_v12) { srpcCallAllowed(12, get_call_ids(12)); }

TEST_F(SrpcTest, call_allowed_v13) { srpcCallAllowed(13, get_call_ids(13)); }

TEST_F(SrpcTest, call_allowed_v14) { srpcCallAllowed(14, get_call_ids(14)); }

TEST_F(SrpcTest, call_allowed_v15) { srpcCallAllowed(15, get_call_ids(15)); }

TEST_F(SrpcTest, call_allowed_v16) { srpcCallAllowed(16, get_call_ids(16)); }

TEST_F(SrpcTest, call_allowed_v17) { srpcCallAllowed(17, get_call_ids(17)); }

TEST_F(SrpcTest, call_allowed_v18) { srpcCallAllowed(18, get_call_ids(18)); }

TEST_F(SrpcTest, call_allowed_v19) { srpcCallAllowed(19, get_call_ids(19)); }

TEST_F(SrpcTest, call_allowed_v20) { srpcCallAllowed(20, get_call_ids(20)); }

TEST_F(SrpcTest, call_allowed_v21) { srpcCallAllowed(21, get_call_ids(21)); }

TEST_F(SrpcTest, call_allowed_v23) { srpcCallAllowed(23, get_call_ids(23)); }

TEST_F(SrpcTest, call_allowed_v25) { srpcCallAllowed(25, get_call_ids(25)); }

TEST_F(SrpcTest, call_allowed_v26) { srpcCallAllowed(26, get_call_ids(26)); }

TEST_F(SrpcTest, call_allowed_v29) { srpcCallAllowed(29, get_call_ids(29)); }

TEST_F(SrpcTest, call_allowed_v30) { srpcCallAllowed(30, get_call_ids(30)); }

TEST_F(SrpcTest, call_not_allowed) {
  vector<int> all_calls;

  for (int a = 1; a <= SUPLA_PROTO_VERSION; a++) {
    vector<int> calls = get_call_ids(a);
    all_calls.insert(all_calls.end(), make_move_iterator(calls.begin()),
                     make_move_iterator(calls.end()));
  }

  ASSERT_GT(all_calls.size(), (const long unsigned int)0);

  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  supla_log(LOG_DEBUG, "Size=%i", all_calls.size());

  for (int a = 0; a <= MAX_CALL_ID; a++) {
    bool exists = false;
    for (auto it = all_calls.begin(); it != all_calls.end(); it++) {
      if (*it == a) {
        exists = true;
        break;
      }
    }

    if (!exists) {
      ASSERT_EQ(srpc_call_allowed(srpc, a), 0);
    }
  }

  srpc_free(srpc);
  srpc = NULL;
}

_supla_int_t SrpcTest::DataRead(void *buf, _supla_int_t count) {
  if (data_read_result > 0 && data_read != NULL) {
    int size = data_read_result > count ? count : data_read_result;
    memcpy(buf, data_read, size);
    return size;
  }
  return data_read_result;
}

_supla_int_t SrpcTest::DataWrite(void *buf, _supla_int_t count) {
  if (count > 0) {
#ifdef SRPC_WITHOUT_OUT_QUEUE
    // Devices write the frame and its final tag in separate calls.
    data_write = (char *)realloc(data_write, data_write_size + count);
    if (data_write == NULL) {
      data_write_size = 0;
    } else {
      memcpy(data_write + data_write_size, buf, count);
      data_write_size += count;
    }
#else
    data_write = (char *)realloc(data_write, count);
    if (data_write == NULL) {
      data_write_size = 0;
    } else {
      memcpy(data_write, buf, count);
      data_write_size = count;
    }
#endif
  }
  return data_write_result == 0 ? count : data_write_result;
}

void SrpcTest::OnVersionError(unsigned char remote_version) {
  this->remote_version = remote_version;
}

void SrpcTest::OnRemoteCallReceived(unsigned _supla_int_t rr_id,
                                    unsigned _supla_int_t call_id,
                                    unsigned char proto_version) {
  cr_rr_id = rr_id;
  cr_call_id = call_id;
  cr_proto_version = proto_version;
}

TEST_F(SrpcTest, iterate_read_error_when_zero) {
  data_read_result = 0;
  data_write_result = 0;

  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  ASSERT_EQ(SRPC_ITERATE_REASON_NONE, srpc_get_last_iterate_reason(srpc));
  ASSERT_EQ(SUPLA_RESULT_FALSE, srpc_iterate(srpc));
  ASSERT_EQ(SRPC_ITERATE_REASON_SOCKET_CLOSED,
            srpc_get_last_iterate_reason(srpc));

  srpc_free(srpc);
  srpc = NULL;
}

//---------------------------------------------------------
// ITERATE
//---------------------------------------------------------

TEST_F(SrpcTest, iterate_incorrect_data) {
  data_read_result = sizeof(TSuplaDataPacket) + sizeof(sproto_tag);
  data_write_result = 0;

  data_read = (char *)malloc(data_read_result);
  memset(data_read, 0, data_read_result);

  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  ASSERT_EQ(0, remote_version);
  ASSERT_EQ(SUPLA_RESULT_FALSE, srpc_iterate(srpc));
  ASSERT_EQ(SRPC_ITERATE_REASON_PROTOCOL_ERROR,
            srpc_get_last_iterate_reason(srpc));
  ASSERT_EQ(0, remote_version);

  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, iterate_incorrect_version) {
  data_read_result = sizeof(TSuplaDataPacket) + sizeof(sproto_tag);
  data_write_result = 0;

  data_read = (char *)malloc(data_read_result);
  memset(data_read, 0, data_read_result);
  ((TSuplaDataPacket *)data_read)->version = SUPLA_PROTO_VERSION + 1;
  ((TSuplaDataPacket *)data_read)->data_size = SUPLA_MAX_DATA_SIZE;

  memcpy(((TSuplaDataPacket *)data_read)->tag, sproto_tag, SUPLA_TAG_SIZE);
  memcpy(&data_read[sizeof(TSuplaDataPacket)], sproto_tag, SUPLA_TAG_SIZE);

  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  ASSERT_EQ(0, remote_version);
  ASSERT_EQ(SUPLA_RESULT_FALSE, srpc_iterate(srpc));
  ASSERT_EQ(SRPC_ITERATE_REASON_VERSION_ERROR,
            srpc_get_last_iterate_reason(srpc));
  ASSERT_EQ(SUPLA_PROTO_VERSION + 1, remote_version);

  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, iterate_input_queue_size) {
  data_read_result = sizeof(TSuplaDataPacket) + sizeof(sproto_tag);
  data_write_result = 0;

  data_read = (char *)malloc(data_read_result);
  memset(data_read, 0, data_read_result);
  ((TSuplaDataPacket *)data_read)->version = SUPLA_PROTO_VERSION;
  ((TSuplaDataPacket *)data_read)->data_size = SUPLA_MAX_DATA_SIZE;

  memcpy(((TSuplaDataPacket *)data_read)->tag, sproto_tag, SUPLA_TAG_SIZE);
  memcpy(&data_read[sizeof(TSuplaDataPacket)], sproto_tag, SUPLA_TAG_SIZE);

  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  for (int a = 0; a < SRPC_QUEUE_SIZE; a++) {
    ASSERT_EQ(SUPLA_RESULT_TRUE, srpc_iterate(srpc));
  }

  ASSERT_EQ(SUPLA_RESULT_FALSE, srpc_iterate(srpc));

  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, iterate_buffer_overflow) {
  data_read_result = sizeof(TSuplaDataPacket) + sizeof(sproto_tag);
  data_write_result = 0;

  data_read = (char *)malloc(data_read_result);
  memset(data_read, 0, data_read_result);
  ((TSuplaDataPacket *)data_read)->version = SUPLA_PROTO_VERSION;
  ((TSuplaDataPacket *)data_read)->data_size = SUPLA_MAX_DATA_SIZE;

  memcpy(((TSuplaDataPacket *)data_read)->tag, sproto_tag, SUPLA_TAG_SIZE);
  memcpy(&data_read[sizeof(TSuplaDataPacket)], sproto_tag, SUPLA_TAG_SIZE);
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  ASSERT_EQ(SUPLA_RESULT_TRUE, srpc_iterate(srpc));

  data_read_result = BUFFER_MAX_SIZE;
  free(data_read);
  data_read = NULL;

  ASSERT_EQ(SUPLA_RESULT_FALSE, srpc_iterate(srpc));
  ASSERT_EQ(SRPC_ITERATE_REASON_INPUT_BUFFER_OVERFLOW,
            srpc_get_last_iterate_reason(srpc));

  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, iterate_no_data) {
  data_read_result = sizeof(TSuplaDataPacket) + sizeof(sproto_tag);
  data_write_result = 0;

  data_read = (char *)malloc(data_read_result);
  memset(data_read, 0, data_read_result);
  ((TSuplaDataPacket *)data_read)->version = SUPLA_PROTO_VERSION;
  ((TSuplaDataPacket *)data_read)->data_size = 0;
  memcpy(((TSuplaDataPacket *)data_read)->tag, sproto_tag, SUPLA_TAG_SIZE);
  memcpy(&data_read[sizeof(TSuplaDataPacket) - SUPLA_MAX_DATA_SIZE], sproto_tag,
         SUPLA_TAG_SIZE);

  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  ASSERT_EQ(SUPLA_RESULT_TRUE, srpc_iterate(srpc));
  ASSERT_EQ(SRPC_ITERATE_REASON_NONE, srpc_get_last_iterate_reason(srpc));

  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, iterate_out_queue_pop) {
  data_read_result = -1;
  data_write_result = 0;

  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  ASSERT_GT(srpc_dcs_async_getversion(srpc), 0);
  ASSERT_EQ(SUPLA_RESULT_TRUE, srpc_iterate(srpc));
  ASSERT_FALSE(data_write == NULL);
  ASSERT_EQ(23, data_write_size);

  srpc_free(srpc);
  srpc = NULL;
}

void SrpcTest::SendAndReceive(unsigned int ExpectedCallType, int ExpectedSize) {
  ASSERT_EQ(SUPLA_RESULT_TRUE, srpc_iterate(srpc));
  ASSERT_FALSE(data_write == NULL);
  ASSERT_EQ(ExpectedSize, data_write_size);
  ASSERT_TRUE(data_read == NULL);
  data_read = (char *)malloc(data_write_size);
  ASSERT_FALSE(data_read == NULL);
  data_read_result = data_write_size;

  if (ExpectedCallType == (unsigned int)-1) {
    ((TSuplaDataPacket *)data_write)->call_id = (unsigned int)-1;
  }

  memcpy(data_read, data_write, data_write_size);

  data_write_size = 0;
  free(data_write);
  data_write = NULL;

  ASSERT_EQ(SUPLA_RESULT_TRUE, srpc_iterate(srpc));

  ASSERT_EQ((unsigned int)1, (unsigned int)cr_rr_id);
  ASSERT_TRUE(ExpectedCallType == cr_call_id);
  ASSERT_EQ(SUPLA_PROTO_VERSION, cr_proto_version);

  if (ExpectedCallType == (unsigned int)-1) {
    ASSERT_EQ(SUPLA_RESULT_DATA_ERROR, srpc_getdata(srpc, &cr_rd, cr_rr_id));
  } else {
    ASSERT_EQ(SUPLA_RESULT_TRUE, srpc_getdata(srpc, &cr_rd, cr_rr_id));
  }

  ASSERT_EQ(ExpectedCallType, cr_rd.call_id);
  ASSERT_EQ(cr_rr_id, cr_rd.rr_id);
}

//---------------------------------------------------------
// NO DATA
//---------------------------------------------------------

TEST_F(SrpcTest, getdata_when_no_data) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  ASSERT_EQ(SUPLA_RESULT_FALSE, srpc_getdata(srpc, &cr_rd, cr_rr_id));

  // No Data
  ASSERT_TRUE(cr_rd.data.dcs_ping == NULL);

  srpc_free(srpc);
  srpc = NULL;
}

//---------------------------------------------------------
// DATA_ERROR
//---------------------------------------------------------

TEST_F(SrpcTest, call_with_dataerror) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  ASSERT_GT(srpc_dcs_async_getversion(srpc), 0);

  SendAndReceive(-1, 23);

  // No Data
  ASSERT_TRUE(cr_rd.data.dcs_ping == NULL);

  srpc_free(srpc);
  srpc = NULL;
}

//---------------------------------------------------------
// GET VERSION
//---------------------------------------------------------

SRPC_CALL_WITH_NO_DATA(srpc_dcs_async_getversion, SUPLA_DCS_CALL_GETVERSION);

TEST_F(SrpcTest, call_getversion_reasult) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  char SoftVer[SUPLA_SOFTVER_MAXSIZE];
  memset(SoftVer, 0, SUPLA_SOFTVER_MAXSIZE);
  snprintf(SoftVer, SUPLA_SOFTVER_MAXSIZE, "UTEST");

  ASSERT_GT(srpc_sdc_async_getversion_result(srpc, SoftVer), 0);

  SendAndReceive(SUPLA_SDC_CALL_GETVERSION_RESULT, 46);

  ASSERT_FALSE(cr_rd.data.sdc_getversion_result == NULL);

  ASSERT_EQ(SUPLA_PROTO_VERSION,
            cr_rd.data.sdc_getversion_result->proto_version);
  ASSERT_EQ(SUPLA_PROTO_VERSION_MIN,
            cr_rd.data.sdc_getversion_result->proto_version_min);
  ASSERT_EQ(0, memcmp(SoftVer, cr_rd.data.sdc_getversion_result->SoftVer,
                      SUPLA_SOFTVER_MAXSIZE));

  free(cr_rd.data.sdc_getversion_result);
  srpc_free(srpc);
  srpc = NULL;
}

//---------------------------------------------------------
// PING
//---------------------------------------------------------

TEST_F(SrpcTest, call_ping_server) {
  struct timeval now;
  gettimeofday(&now, NULL);

  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  ASSERT_GT(srpc_dcs_async_ping_server(srpc), 0);

  SendAndReceive(SUPLA_DCS_CALL_PING_SERVER, 39);

  ASSERT_FALSE(cr_rd.data.dcs_ping == NULL);

  ASSERT_TRUE(cr_rd.data.dcs_ping->now.tv_sec >= now.tv_sec);

  free(cr_rd.data.dcs_ping);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_ping_server_result) {
  struct timeval now;
  gettimeofday(&now, NULL);

  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  ASSERT_GT(srpc_sdc_async_ping_server_result(srpc), 0);

  SendAndReceive(SUPLA_SDC_CALL_PING_SERVER_RESULT, 39);

  ASSERT_FALSE(cr_rd.data.sdc_ping_result == NULL);

  ASSERT_GE(now.tv_sec, cr_rd.data.sdc_ping_result->now.tv_sec);
  ASSERT_TRUE(cr_rd.data.sdc_ping_result->now.tv_sec >= now.tv_sec);

  free(cr_rd.data.sdc_ping_result);
  srpc_free(srpc);
  srpc = NULL;
}

//---------------------------------------------------------
// ACTIVITY TIMEOUT
//---------------------------------------------------------

TEST_F(SrpcTest, call_set_activity_timeout) {
  struct timeval now;
  gettimeofday(&now, NULL);

  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  TDCS_SuplaSetActivityTimeout timeout;
  timeout.activity_timeout = 123;

  ASSERT_GT(srpc_dcs_async_set_activity_timeout(srpc, &timeout), 0);

  SendAndReceive(SUPLA_DCS_CALL_SET_ACTIVITY_TIMEOUT, 24);

  ASSERT_FALSE(cr_rd.data.dcs_set_activity_timeout == NULL);
  ASSERT_EQ(123, cr_rd.data.dcs_set_activity_timeout->activity_timeout);

  free(cr_rd.data.dcs_set_activity_timeout);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_set_activity_timeout_result) {
  struct timeval now;
  gettimeofday(&now, NULL);

  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  TSDC_SuplaSetActivityTimeoutResult result;
  result.min = 5;
  result.activity_timeout = 10;
  result.max = 20;

  ASSERT_GT(srpc_dcs_async_set_activity_timeout_result(srpc, &result), 0);

  SendAndReceive(SUPLA_SDC_CALL_SET_ACTIVITY_TIMEOUT_RESULT, 26);

  ASSERT_FALSE(cr_rd.data.sdc_set_activity_timeout_result == NULL);
  ASSERT_EQ(5, cr_rd.data.sdc_set_activity_timeout_result->min);
  ASSERT_EQ(10, cr_rd.data.sdc_set_activity_timeout_result->activity_timeout);
  ASSERT_EQ(20, cr_rd.data.sdc_set_activity_timeout_result->max);

  free(cr_rd.data.sdc_set_activity_timeout_result);
  srpc_free(srpc);
  srpc = NULL;
}

//---------------------------------------------------------
// IS REGISTRATION ENABLED
//---------------------------------------------------------

SRPC_CALL_WITH_NO_DATA(srpc_dcs_async_get_registration_enabled,
                       SUPLA_DCS_CALL_GET_REGISTRATION_ENABLED);

TEST_F(SrpcTest, call_get_registration_enabled_result) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  TSDC_RegistrationEnabled result;
  result.client_timestamp = 10;
  result.iodevice_timestamp = 20;

  ASSERT_GT(srpc_sdc_async_get_registration_enabled_result(srpc, &result), 0);
  SendAndReceive(SUPLA_SDC_CALL_GET_REGISTRATION_ENABLED_RESULT, 31);

  ASSERT_FALSE(cr_rd.data.sdc_reg_enabled == NULL);
  ASSERT_EQ(cr_rd.data.sdc_reg_enabled->client_timestamp,
            result.client_timestamp);
  ASSERT_EQ(cr_rd.data.sdc_reg_enabled->iodevice_timestamp,
            result.iodevice_timestamp);

  free(cr_rd.data.sdc_reg_enabled);
  srpc_free(srpc);
  srpc = NULL;
}

//---------------------------------------------------------
// DEVICE REGISTRATION
//---------------------------------------------------------

TEST_F(SrpcTest, call_registerdevice) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  int a;
  DECLARE_WITH_RANDOM(TDS_SuplaRegisterDevice, registerdevice);

  for (a = 0; a < SUPLA_CHANNELMAXCOUNT; a++) {
    registerdevice.channels[a].Number = a;
    registerdevice.channels[a].Type = a;
  }

  registerdevice.channel_count = SUPLA_CHANNELMAXCOUNT;

  ASSERT_GT(srpc_ds_async_registerdevice(srpc, &registerdevice), 0);
  SendAndReceive(SUPLA_DS_CALL_REGISTER_DEVICE, 1963);

  ASSERT_FALSE(cr_rd.data.ds_register_device == NULL);
  ASSERT_EQ(memcmp(cr_rd.data.ds_register_device, &registerdevice,
                   sizeof(TDS_SuplaRegisterDevice)),
            0);

  free(cr_rd.data.ds_register_device);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_registerdevice_one_channel) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TDS_SuplaRegisterDevice, registerdevice);

  registerdevice.LocationID = 1;

  registerdevice.channels[0].Number = 1;
  registerdevice.channels[0].Type = 1;

  registerdevice.channel_count = 1;

  ASSERT_GT(srpc_ds_async_registerdevice(srpc, &registerdevice), 0);
  SendAndReceive(SUPLA_DS_CALL_REGISTER_DEVICE, 312);

  ASSERT_FALSE(cr_rd.data.ds_register_device == NULL);
  ASSERT_EQ(
      memcmp(cr_rd.data.ds_register_device, &registerdevice,
             sizeof(TDS_SuplaRegisterDevice) - (sizeof(TDS_SuplaDeviceChannel) *
                                                (SUPLA_CHANNELMAXCOUNT - 1))),
      0);

  free(cr_rd.data.ds_register_device);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_registerdevice_without_channels) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TDS_SuplaRegisterDevice, registerdevice);

  registerdevice.LocationID = 1;
  registerdevice.channel_count = 0;

  ASSERT_GT(srpc_ds_async_registerdevice(srpc, &registerdevice), 0);
  SendAndReceive(SUPLA_DS_CALL_REGISTER_DEVICE, 299);

  ASSERT_FALSE(cr_rd.data.ds_register_device == NULL);
  ASSERT_EQ(
      memcmp(cr_rd.data.ds_register_device, &registerdevice,
             sizeof(TDS_SuplaRegisterDevice) -
                 (sizeof(TDS_SuplaDeviceChannel) * (SUPLA_CHANNELMAXCOUNT))),
      0);

  free(cr_rd.data.ds_register_device);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_registerdevice_wrong_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TDS_SuplaRegisterDevice, registerdevice);

  registerdevice.channel_count = SUPLA_CHANNELMAXCOUNT + 1;

  ASSERT_EQ(srpc_ds_async_registerdevice(srpc, &registerdevice), 0);

  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_registerdevice_b) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TDS_SuplaRegisterDevice_B, registerdevice);

  registerdevice.channel_count = SUPLA_CHANNELMAXCOUNT;

  ASSERT_GT(srpc_ds_async_registerdevice_b(srpc, &registerdevice), 0);
  SendAndReceive(SUPLA_DS_CALL_REGISTER_DEVICE_B, 2987);

  ASSERT_FALSE(cr_rd.data.ds_register_device_b == NULL);
  ASSERT_EQ(memcmp(cr_rd.data.ds_register_device_b, &registerdevice,
                   sizeof(TDS_SuplaRegisterDevice)),
            0);

  free(cr_rd.data.ds_register_device_b);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_registerdevice_b_one_channel) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TDS_SuplaRegisterDevice_B, registerdevice);

  registerdevice.LocationID = 1;
  registerdevice.channels[0].Number = 1;
  registerdevice.channels[0].Type = 1;
  registerdevice.channel_count = 1;

  ASSERT_GT(srpc_ds_async_registerdevice_b(srpc, &registerdevice), 0);
  SendAndReceive(SUPLA_DS_CALL_REGISTER_DEVICE_B, 320);

  ASSERT_FALSE(cr_rd.data.ds_register_device_b == NULL);
  ASSERT_EQ(memcmp(cr_rd.data.ds_register_device_b, &registerdevice,
                   sizeof(TDS_SuplaRegisterDevice_B) -
                       (sizeof(TDS_SuplaDeviceChannel_B) *
                        (SUPLA_CHANNELMAXCOUNT - 1))),
            0);

  free(cr_rd.data.ds_register_device_b);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_registerdevice_b_without_channels) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TDS_SuplaRegisterDevice_B, registerdevice);

  registerdevice.LocationID = 1;
  registerdevice.channel_count = 0;

  ASSERT_GT(srpc_ds_async_registerdevice_b(srpc, &registerdevice), 0);
  SendAndReceive(SUPLA_DS_CALL_REGISTER_DEVICE_B, 299);

  ASSERT_FALSE(cr_rd.data.ds_register_device_b == NULL);
  ASSERT_EQ(
      memcmp(cr_rd.data.ds_register_device_b, &registerdevice,
             sizeof(TDS_SuplaRegisterDevice_B) -
                 (sizeof(TDS_SuplaDeviceChannel_B) * (SUPLA_CHANNELMAXCOUNT))),
      0);

  free(cr_rd.data.ds_register_device_b);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_registerdevice_b_wrong_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TDS_SuplaRegisterDevice_B, registerdevice);

  registerdevice.channel_count = SUPLA_CHANNELMAXCOUNT + 1;

  ASSERT_EQ(srpc_ds_async_registerdevice_b(srpc, &registerdevice), 0);

  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_registerdevice_c) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TDS_SuplaRegisterDevice_C, registerdevice);
  registerdevice.LocationID = 1;

  registerdevice.channel_count = SUPLA_CHANNELMAXCOUNT;

  ASSERT_GT(srpc_ds_async_registerdevice_c(srpc, &registerdevice), 0);
  SendAndReceive(SUPLA_DS_CALL_REGISTER_DEVICE_C, 3052);

  ASSERT_FALSE(cr_rd.data.ds_register_device_c == NULL);
  ASSERT_EQ(memcmp(cr_rd.data.ds_register_device_c, &registerdevice,
                   sizeof(TDS_SuplaRegisterDevice_C)),
            0);

  free(cr_rd.data.ds_register_device_c);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_registerdevice_c_one_channel) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TDS_SuplaRegisterDevice_C, registerdevice);

  registerdevice.LocationID = 1;
  registerdevice.channels[0].Number = 1;
  registerdevice.channels[0].Type = 1;
  registerdevice.channel_count = 1;

  ASSERT_GT(srpc_ds_async_registerdevice_c(srpc, &registerdevice), 0);
  SendAndReceive(SUPLA_DS_CALL_REGISTER_DEVICE_C, 385);

  ASSERT_FALSE(cr_rd.data.ds_register_device_c == NULL);
  ASSERT_EQ(memcmp(cr_rd.data.ds_register_device_c, &registerdevice,
                   sizeof(TDS_SuplaRegisterDevice_C) -
                       (sizeof(TDS_SuplaDeviceChannel_B) *
                        (SUPLA_CHANNELMAXCOUNT - 1))),
            0);

  free(cr_rd.data.ds_register_device_c);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_registerdevice_c_without_channels) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TDS_SuplaRegisterDevice_C, registerdevice);

  registerdevice.LocationID = 1;
  registerdevice.channel_count = 0;

  ASSERT_GT(srpc_ds_async_registerdevice_c(srpc, &registerdevice), 0);
  SendAndReceive(SUPLA_DS_CALL_REGISTER_DEVICE_C, 364);

  ASSERT_FALSE(cr_rd.data.ds_register_device_c == NULL);
  ASSERT_EQ(
      memcmp(cr_rd.data.ds_register_device_c, &registerdevice,
             sizeof(TDS_SuplaRegisterDevice_C) -
                 (sizeof(TDS_SuplaDeviceChannel_B) * (SUPLA_CHANNELMAXCOUNT))),
      0);

  free(cr_rd.data.ds_register_device_c);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_registerdevice_c_wrong_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TDS_SuplaRegisterDevice_C, registerdevice);

  registerdevice.channel_count = SUPLA_CHANNELMAXCOUNT + 1;

  ASSERT_EQ(srpc_ds_async_registerdevice_c(srpc, &registerdevice), 0);

  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_registerdevice_d) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TDS_SuplaRegisterDevice_D, registerdevice);

  registerdevice.channel_count = SUPLA_CHANNELMAXCOUNT;

  ASSERT_GT(srpc_ds_async_registerdevice_d(srpc, &registerdevice), 0);
  SendAndReceive(SUPLA_DS_CALL_REGISTER_DEVICE_D, 3287);

  ASSERT_FALSE(cr_rd.data.ds_register_device_d == NULL);
  ASSERT_EQ(memcmp(cr_rd.data.ds_register_device_d, &registerdevice,
                   sizeof(TDS_SuplaRegisterDevice_D)),
            0);

  free(cr_rd.data.ds_register_device_d);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_registerdevice_d_one_channel) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TDS_SuplaRegisterDevice_D, registerdevice);

  registerdevice.channels[0].Number = 1;
  registerdevice.channels[0].Type = 1;
  registerdevice.channel_count = 1;

  ASSERT_GT(srpc_ds_async_registerdevice_d(srpc, &registerdevice), 0);
  SendAndReceive(SUPLA_DS_CALL_REGISTER_DEVICE_D, 620);

  ASSERT_FALSE(cr_rd.data.ds_register_device_d == NULL);
  ASSERT_EQ(memcmp(cr_rd.data.ds_register_device_d, &registerdevice,
                   sizeof(TDS_SuplaRegisterDevice_D) -
                       (sizeof(TDS_SuplaDeviceChannel_B) *
                        (SUPLA_CHANNELMAXCOUNT - 1))),
            0);

  free(cr_rd.data.ds_register_device_d);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_registerdevice_d_without_channels) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TDS_SuplaRegisterDevice_D, registerdevice);
  registerdevice.channel_count = 0;

  ASSERT_GT(srpc_ds_async_registerdevice_d(srpc, &registerdevice), 0);
  SendAndReceive(SUPLA_DS_CALL_REGISTER_DEVICE_D, 599);

  ASSERT_FALSE(cr_rd.data.ds_register_device_d == NULL);
  ASSERT_EQ(
      memcmp(cr_rd.data.ds_register_device_d, &registerdevice,
             sizeof(TDS_SuplaRegisterDevice_D) -
                 (sizeof(TDS_SuplaDeviceChannel_B) * (SUPLA_CHANNELMAXCOUNT))),
      0);

  free(cr_rd.data.ds_register_device_d);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_registerdevice_d_wrong_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TDS_SuplaRegisterDevice_D, registerdevice);

  registerdevice.channel_count = SUPLA_CHANNELMAXCOUNT + 1;

  ASSERT_EQ(srpc_ds_async_registerdevice_d(srpc, &registerdevice), 0);

  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_registerdevice_e) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TDS_SuplaRegisterDevice_E, registerdevice);

  registerdevice.channel_count = SUPLA_CHANNELMAXCOUNT;

  ASSERT_GT(srpc_ds_async_registerdevice_e(srpc, &registerdevice), 0);
  SendAndReceive(SUPLA_DS_CALL_REGISTER_DEVICE_E, 3807);

  ASSERT_FALSE(cr_rd.data.ds_register_device_e == NULL);
  ASSERT_EQ(memcmp(cr_rd.data.ds_register_device_e, &registerdevice,
                   sizeof(TDS_SuplaRegisterDevice_E)),
            0);

  free(cr_rd.data.ds_register_device_e);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_registerdevice_e_one_channel) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TDS_SuplaRegisterDevice_E, registerdevice);

  registerdevice.channels[0].Number = 1;
  registerdevice.channels[0].Type = 1;
  registerdevice.channel_count = 1;

  ASSERT_GT(srpc_ds_async_registerdevice_e(srpc, &registerdevice), 0);
  SendAndReceive(SUPLA_DS_CALL_REGISTER_DEVICE_E, 632);

  ASSERT_FALSE(cr_rd.data.ds_register_device_e == NULL);
  ASSERT_EQ(memcmp(cr_rd.data.ds_register_device_e, &registerdevice,
                   sizeof(TDS_SuplaRegisterDevice_E) -
                       (sizeof(TDS_SuplaDeviceChannel_C) *
                        (SUPLA_CHANNELMAXCOUNT - 1))),
            0);

  free(cr_rd.data.ds_register_device_e);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_registerdevice_e_without_channels) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TDS_SuplaRegisterDevice_E, registerdevice);

  registerdevice.channel_count = 0;

  ASSERT_GT(srpc_ds_async_registerdevice_e(srpc, &registerdevice), 0);
  SendAndReceive(SUPLA_DS_CALL_REGISTER_DEVICE_E, 607);

  ASSERT_FALSE(cr_rd.data.ds_register_device_e == NULL);
  ASSERT_EQ(
      memcmp(cr_rd.data.ds_register_device_e, &registerdevice,
             sizeof(TDS_SuplaRegisterDevice_E) -
                 (sizeof(TDS_SuplaDeviceChannel_C) * (SUPLA_CHANNELMAXCOUNT))),
      0);

  free(cr_rd.data.ds_register_device_e);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_registerdevice_e_wrong_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TDS_SuplaRegisterDevice_E, registerdevice);

  registerdevice.channel_count = SUPLA_CHANNELMAXCOUNT + 1;

  ASSERT_EQ(srpc_ds_async_registerdevice_e(srpc, &registerdevice), 0);

  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_registerdevice_f) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TDS_SuplaRegisterDevice_F, registerdevice);

  registerdevice.channel_count = SUPLA_CHANNELMAXCOUNT;

  ASSERT_GT(srpc_ds_async_registerdevice_f(srpc, &registerdevice), 0);
  SendAndReceive(SUPLA_DS_CALL_REGISTER_DEVICE_F, 5087);

  ASSERT_FALSE(cr_rd.data.ds_register_device_f == NULL);
  ASSERT_EQ(memcmp(cr_rd.data.ds_register_device_f, &registerdevice,
                   sizeof(TDS_SuplaRegisterDevice_F)),
            0);

  free(cr_rd.data.ds_register_device_e);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_registerdevice_f_one_channel) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TDS_SuplaRegisterDevice_F, registerdevice);

  registerdevice.channels[0].Number = 1;
  registerdevice.channels[0].Type = 1;
  registerdevice.channel_count = 1;

  ASSERT_GT(srpc_ds_async_registerdevice_f(srpc, &registerdevice), 0);
  SendAndReceive(SUPLA_DS_CALL_REGISTER_DEVICE_F, 642);

  ASSERT_FALSE(cr_rd.data.ds_register_device_f == NULL);
  ASSERT_EQ(memcmp(cr_rd.data.ds_register_device_f, &registerdevice,
                   sizeof(TDS_SuplaRegisterDevice_F) -
                       (sizeof(TDS_SuplaDeviceChannel_D) *
                        (SUPLA_CHANNELMAXCOUNT - 1))),
            0);

  free(cr_rd.data.ds_register_device_f);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_registerdevice_f_without_channels) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TDS_SuplaRegisterDevice_F, registerdevice);

  registerdevice.channel_count = 0;

  ASSERT_GT(srpc_ds_async_registerdevice_f(srpc, &registerdevice), 0);
  SendAndReceive(SUPLA_DS_CALL_REGISTER_DEVICE_F, 607);

  ASSERT_FALSE(cr_rd.data.ds_register_device_f == NULL);
  ASSERT_EQ(
      memcmp(cr_rd.data.ds_register_device_f, &registerdevice,
             sizeof(TDS_SuplaRegisterDevice_F) -
                 (sizeof(TDS_SuplaDeviceChannel_D) * (SUPLA_CHANNELMAXCOUNT))),
      0);

  free(cr_rd.data.ds_register_device_f);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_registerdevice_f_wrong_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TDS_SuplaRegisterDevice_F, registerdevice);

  registerdevice.channel_count = SUPLA_CHANNELMAXCOUNT + 1;

  ASSERT_EQ(srpc_ds_async_registerdevice_f(srpc, &registerdevice), 0);

  srpc_free(srpc);
  srpc = NULL;
}

#if SUPLA_PROTO_VERSION >= 25
TEST_F(SrpcTest, call_registerdevice_g) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TDS_SuplaRegisterDevice_G, registerdevice);

  registerdevice.channel_count = SUPLA_CHANNELMAXCOUNT;

  ASSERT_GT(srpc_ds_async_registerdevice_g(srpc, &registerdevice), 0);
  SendAndReceive(SUPLA_DS_CALL_REGISTER_DEVICE_G, 5215);

  ASSERT_FALSE(cr_rd.data.ds_register_device_g == NULL);
  ASSERT_EQ(memcmp(cr_rd.data.ds_register_device_g, &registerdevice,
                   sizeof(TDS_SuplaRegisterDevice_G)),
            0);

  free(cr_rd.data.ds_register_device_e);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_registerdevice_g_one_channel) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TDS_SuplaRegisterDevice_G, registerdevice);

  registerdevice.channels[0].Number = 1;
  registerdevice.channels[0].Type = 1;
  registerdevice.channel_count = 1;

  ASSERT_GT(srpc_ds_async_registerdevice_g(srpc, &registerdevice), 0);
  SendAndReceive(SUPLA_DS_CALL_REGISTER_DEVICE_G, 643);

  ASSERT_FALSE(cr_rd.data.ds_register_device_g == NULL);
  ASSERT_EQ(memcmp(cr_rd.data.ds_register_device_g, &registerdevice,
                   sizeof(TDS_SuplaRegisterDevice_G) -
                       (sizeof(TDS_SuplaDeviceChannel_E) *
                        (SUPLA_CHANNELMAXCOUNT - 1))),
            0);

  free(cr_rd.data.ds_register_device_g);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_registerdevice_g_without_channels) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TDS_SuplaRegisterDevice_G, registerdevice);

  registerdevice.channel_count = 0;

  ASSERT_GT(srpc_ds_async_registerdevice_g(srpc, &registerdevice), 0);
  SendAndReceive(SUPLA_DS_CALL_REGISTER_DEVICE_G, 607);

  ASSERT_FALSE(cr_rd.data.ds_register_device_g == NULL);
  ASSERT_EQ(
      memcmp(cr_rd.data.ds_register_device_g, &registerdevice,
             sizeof(TDS_SuplaRegisterDevice_G) -
                 (sizeof(TDS_SuplaDeviceChannel_E) * (SUPLA_CHANNELMAXCOUNT))),
      0);

  free(cr_rd.data.ds_register_device_g);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_registerdevice_g_wrong_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TDS_SuplaRegisterDevice_G, registerdevice);

  registerdevice.channel_count = SUPLA_CHANNELMAXCOUNT + 1;

  ASSERT_EQ(srpc_ds_async_registerdevice_g(srpc, &registerdevice), 0);

  srpc_free(srpc);
  srpc = NULL;
}
#endif /*SUPLA_PROTO_VERSION >= 25*/

TEST_F(SrpcTest, call_registerdevice_result) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSD_SuplaRegisterDeviceResult, result);

  result.result_code = 1;
  result.activity_timeout = 60;
  result.version = SUPLA_PROTO_VERSION;
  result.version_min = SUPLA_PROTO_VERSION_MIN;

  ASSERT_GT(srpc_sd_async_registerdevice_result(srpc, &result), 0);
  SendAndReceive(SUPLA_SD_CALL_REGISTER_DEVICE_RESULT, 30);

  ASSERT_FALSE(cr_rd.data.sd_register_device_result == NULL);

  ASSERT_EQ(1, cr_rd.data.sd_register_device_result->result_code);
  ASSERT_EQ(60, cr_rd.data.sd_register_device_result->activity_timeout);
  ASSERT_EQ(SUPLA_PROTO_VERSION, cr_rd.data.sd_register_device_result->version);
  ASSERT_EQ(SUPLA_PROTO_VERSION_MIN,
            cr_rd.data.sd_register_device_result->version_min);

  free(cr_rd.data.sd_register_device_result);
  srpc_free(srpc);
  srpc = NULL;
}

#if SUPLA_PROTO_VERSION >= 25
SRPC_CALL_BASIC_TEST_WITH_SIZE_PARAM(srpc_sd_async_registerdevice_result_b,
                                     TSD_SuplaRegisterDeviceResult_B,
                                     SUPLA_SD_CALL_REGISTER_DEVICE_RESULT_B, 32,
                                     288, sd_register_device_result_b,
                                     CHANNEL_REPORT_MAXSIZE, channel_report,
                                     channel_report_size);
#endif /*SUPLA_PROTO_VERSION >= 25*/
//---------------------------------------------------------
// DS CHANNEL VALUE CHANGED
//---------------------------------------------------------

TEST_F(SrpcTest, call_channel_value_changed) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  char value[SUPLA_CHANNELVALUE_SIZE];
  set_random(value, SUPLA_CHANNELVALUE_SIZE);

  ASSERT_GT(srpc_ds_async_channel_value_changed(srpc, 1, value), 0);
  SendAndReceive(SUPLA_DS_CALL_DEVICE_CHANNEL_VALUE_CHANGED, 32);

  ASSERT_FALSE(cr_rd.data.ds_device_channel_value == NULL);

  ASSERT_EQ(cr_rd.data.ds_device_channel_value->ChannelNumber, 1);
  ASSERT_EQ(memcmp(cr_rd.data.ds_device_channel_value->value, value,
                   SUPLA_CHANNELVALUE_SIZE),
            0);

  free(cr_rd.data.ds_device_channel_value);
  srpc_free(srpc);
  srpc = NULL;
}

//---------------------------------------------------------
// DS CHANNEL VALUE CHANGED (B)
//---------------------------------------------------------

TEST_F(SrpcTest, call_channel_value_changed_b) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  char value[SUPLA_CHANNELVALUE_SIZE];
  set_random(value, SUPLA_CHANNELVALUE_SIZE);

  ASSERT_GT(srpc_ds_async_channel_value_changed_b(srpc, 1, value, 1), 0);
  SendAndReceive(SUPLA_DS_CALL_DEVICE_CHANNEL_VALUE_CHANGED_B, 33);

  ASSERT_FALSE(cr_rd.data.ds_device_channel_value_b == NULL);

  ASSERT_EQ(cr_rd.data.ds_device_channel_value_b->ChannelNumber, 1);
  ASSERT_EQ(cr_rd.data.ds_device_channel_value_b->Offline, 1);
  ASSERT_EQ(memcmp(cr_rd.data.ds_device_channel_value_b->value, value,
                   SUPLA_CHANNELVALUE_SIZE),
            0);

  free(cr_rd.data.ds_device_channel_value_b);
  srpc_free(srpc);
  srpc = NULL;
}

//---------------------------------------------------------
// DS CHANNEL VALUE CHANGED (C)
//---------------------------------------------------------

TEST_F(SrpcTest, call_channel_value_changed_c) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  char value[SUPLA_CHANNELVALUE_SIZE];
  set_random(value, SUPLA_CHANNELVALUE_SIZE);

  ASSERT_GT(srpc_ds_async_channel_value_changed_c(srpc, 2, value, 1, 777), 0);
  SendAndReceive(SUPLA_DS_CALL_DEVICE_CHANNEL_VALUE_CHANGED_C, 37);

  ASSERT_FALSE(cr_rd.data.ds_device_channel_value_c == NULL);

  ASSERT_EQ(cr_rd.data.ds_device_channel_value_c->ChannelNumber, 2);
  ASSERT_EQ(cr_rd.data.ds_device_channel_value_c->Offline, 1);
  ASSERT_EQ(cr_rd.data.ds_device_channel_value_c->ValidityTimeSec,
            (unsigned _supla_int_t)777);
  ASSERT_EQ(memcmp(cr_rd.data.ds_device_channel_value_c->value, value,
                   SUPLA_CHANNELVALUE_SIZE),
            0);

  free(cr_rd.data.ds_device_channel_value_c);
  srpc_free(srpc);
  srpc = NULL;
}

//---------------------------------------------------------
// DS CHANNEL EXTENDED-VALUE CHANGED
//---------------------------------------------------------

TEST_F(SrpcTest, call_channel_extendedvalue_changed_with_zero_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSuplaChannelExtendedValue, ev);

  ASSERT_EQ(srpc_ds_async_channel_extendedvalue_changed(srpc, 1, &ev), 0);

  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_channel_extendedvalue_changed_with_over_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSuplaChannelExtendedValue, ev);

  ev.size = SUPLA_CHANNELEXTENDEDVALUE_SIZE + 1;

  ASSERT_EQ(srpc_ds_async_channel_extendedvalue_changed(srpc, 1, &ev), 0);

  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_channel_extendedvalue_changed_with_small_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSuplaChannelExtendedValue, ev);

  ev.size = 1;

  ASSERT_GT(srpc_ds_async_channel_extendedvalue_changed(srpc, 1, &ev), 0);
  SendAndReceive(SUPLA_DS_CALL_DEVICE_CHANNEL_EXTENDEDVALUE_CHANGED, 30);

  ASSERT_FALSE(cr_rd.data.ds_device_channel_extendedvalue == NULL);

  ASSERT_EQ(1, cr_rd.data.ds_device_channel_extendedvalue->ChannelNumber);
  ASSERT_EQ(0, memcmp(&cr_rd.data.ds_device_channel_extendedvalue->value, &ev,
                      sizeof(TSuplaChannelExtendedValue) -
                          SUPLA_CHANNELEXTENDEDVALUE_SIZE + 1));

  free(cr_rd.data.ds_device_channel_extendedvalue);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_channel_extendedvalue_changed_with_full_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSuplaChannelExtendedValue, ev);

  ev.size = SUPLA_CHANNELEXTENDEDVALUE_SIZE;

  ASSERT_GT(srpc_ds_async_channel_extendedvalue_changed(srpc, 1, &ev), 0);
  SendAndReceive(SUPLA_DS_CALL_DEVICE_CHANNEL_EXTENDEDVALUE_CHANGED, 1053);

  ASSERT_FALSE(cr_rd.data.ds_device_channel_extendedvalue == NULL);

  ASSERT_EQ(1, cr_rd.data.ds_device_channel_extendedvalue->ChannelNumber);
  ASSERT_EQ(0, memcmp(&cr_rd.data.ds_device_channel_extendedvalue->value, &ev,
                      sizeof(TSuplaChannelExtendedValue)));

  free(cr_rd.data.ds_device_channel_extendedvalue);
  srpc_free(srpc);
  srpc = NULL;
}

//---------------------------------------------------------
// SET CHANNEL NEW VALUE
//---------------------------------------------------------

SRPC_CALL_BASIC_TEST(srpc_sd_async_set_channel_value, TSD_SuplaChannelNewValue,
                     SUPLA_SD_CALL_CHANNEL_SET_VALUE, 40, sd_channel_new_value);

TEST_F(SrpcTest, call_ds_set_channel_value_result) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSD_SuplaChannelNewValue, value);

  ASSERT_GT(srpc_ds_async_set_channel_result(srpc, 3, 2, 1), 0);
  SendAndReceive(SUPLA_DS_CALL_CHANNEL_SET_VALUE_RESULT, 29);

  ASSERT_FALSE(cr_rd.data.ds_channel_new_value_result == NULL);

  ASSERT_EQ(3, cr_rd.data.ds_channel_new_value_result->ChannelNumber);
  ASSERT_EQ(2, cr_rd.data.ds_channel_new_value_result->SenderID);
  ASSERT_EQ(1, cr_rd.data.ds_channel_new_value_result->Success);

  free(cr_rd.data.ds_channel_new_value_result);
  srpc_free(srpc);
  srpc = NULL;
}

//---------------------------------------------------------
// SET CHANNEL NEW VALUE B
//---------------------------------------------------------

SRPC_CALL_BASIC_TEST(srpc_sd_async_set_channelgroup_value,
                     TSD_SuplaChannelGroupNewValue,
                     SUPLA_SD_CALL_CHANNELGROUP_SET_VALUE, 45,
                     sd_channelgroup_new_value);

//---------------------------------------------------------
// GET FIRMWARE UPDATE URL
//---------------------------------------------------------

TEST_F(SrpcTest, call_get_firmware_update_url) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TDS_FirmwareUpdateParams, params);

  ASSERT_GT(srpc_sd_async_get_firmware_update_url(srpc, &params), 0);
  SendAndReceive(SUPLA_DS_CALL_GET_FIRMWARE_UPDATE_URL, 40);

  ASSERT_FALSE(cr_rd.data.ds_firmware_update_params == NULL);

  ASSERT_EQ(0, memcmp(cr_rd.data.ds_firmware_update_params, &params,
                      sizeof(TDS_FirmwareUpdateParams)));

  free(cr_rd.data.ds_firmware_update_params);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_get_firmware_update_url_result_exists) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSD_FirmwareUpdate_UrlResult, result);

  result.exists = 1;

  ASSERT_GT(srpc_sd_async_get_firmware_update_url_result(srpc, &result), 0);
  SendAndReceive(SUPLA_SD_CALL_GET_FIRMWARE_UPDATE_URL_RESULT, 231);

  ASSERT_FALSE(cr_rd.data.sc_firmware_update_url_result == NULL);

  ASSERT_EQ(0, memcmp(cr_rd.data.sc_firmware_update_url_result, &result,
                      sizeof(TSD_FirmwareUpdate_UrlResult)));

  free(cr_rd.data.sc_firmware_update_url_result);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_get_firmware_update_url_result_not_exists) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSD_FirmwareUpdate_UrlResult, result);

  result.exists = 0;

  ASSERT_GT(srpc_sd_async_get_firmware_update_url_result(srpc, &result), 0);
  SendAndReceive(SUPLA_SD_CALL_GET_FIRMWARE_UPDATE_URL_RESULT, 24);

  ASSERT_FALSE(cr_rd.data.sc_firmware_update_url_result == NULL);

  ASSERT_EQ(0, cr_rd.data.sc_firmware_update_url_result->exists);

  free(cr_rd.data.sc_firmware_update_url_result);
  srpc_free(srpc);
  srpc = NULL;
}

//---------------------------------------------------------
// DEVICE CALIBRATION / CONFIG
//---------------------------------------------------------

TEST_F(SrpcTest, call_sd_device_calcfg_request_over_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSD_DeviceCalCfgRequest, request);

  request.DataSize = SUPLA_CALCFG_DATA_MAXSIZE + 1;

  ASSERT_EQ(srpc_sd_async_device_calcfg_request(srpc, &request), 0);

  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_sd_device_calcfg_request_zero_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSD_DeviceCalCfgRequest, request);

  request.DataSize = 0;

  ASSERT_GT(srpc_sd_async_device_calcfg_request(srpc, &request), 0);

  SendAndReceive(SUPLA_SD_CALL_DEVICE_CALCFG_REQUEST, 44);

  ASSERT_FALSE(cr_rd.data.sd_device_calcfg_request == NULL);

  ASSERT_EQ(
      0, memcmp(cr_rd.data.sd_device_calcfg_request, &request,
                sizeof(TSD_DeviceCalCfgRequest) - SUPLA_CALCFG_DATA_MAXSIZE));

  free(cr_rd.data.sd_device_calcfg_request);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_sd_device_calcfg_request_full_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSD_DeviceCalCfgRequest, request);

  request.DataSize = SUPLA_CALCFG_DATA_MAXSIZE;

  ASSERT_GT(srpc_sd_async_device_calcfg_request(srpc, &request), 0);

  SendAndReceive(SUPLA_SD_CALL_DEVICE_CALCFG_REQUEST, 172);

  ASSERT_FALSE(cr_rd.data.sd_device_calcfg_request == NULL);

  ASSERT_EQ(0, memcmp(cr_rd.data.sd_device_calcfg_request, &request,
                      sizeof(TSD_DeviceCalCfgRequest)));

  free(cr_rd.data.sd_device_calcfg_request);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_ds_device_calcfg_result_over_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TDS_DeviceCalCfgResult, result);

  result.DataSize = SUPLA_CALCFG_DATA_MAXSIZE + 1;

  ASSERT_EQ(srpc_ds_async_device_calcfg_result(srpc, &result), 0);

  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_ds_device_calcfg_result_zero_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TDS_DeviceCalCfgResult, result);

  result.DataSize = 0;

  ASSERT_GT(srpc_ds_async_device_calcfg_result(srpc, &result), 0);

  SendAndReceive(SUPLA_DS_CALL_DEVICE_CALCFG_RESULT, 43);

  ASSERT_FALSE(cr_rd.data.ds_device_calcfg_result == NULL);

  ASSERT_EQ(0,
            memcmp(cr_rd.data.ds_device_calcfg_result, &result,
                   sizeof(TDS_DeviceCalCfgResult) - SUPLA_CALCFG_DATA_MAXSIZE));

  free(cr_rd.data.ds_device_calcfg_result);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_ds_device_calcfg_result_full_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TDS_DeviceCalCfgResult, result);

  result.DataSize = SUPLA_CALCFG_DATA_MAXSIZE;

  ASSERT_GT(srpc_ds_async_device_calcfg_result(srpc, &result), 0);

  SendAndReceive(SUPLA_DS_CALL_DEVICE_CALCFG_RESULT, 171);

  ASSERT_FALSE(cr_rd.data.ds_device_calcfg_result == NULL);

  ASSERT_EQ(0, memcmp(cr_rd.data.ds_device_calcfg_result, &result,
                      sizeof(TDS_DeviceCalCfgResult)));

  free(cr_rd.data.ds_device_calcfg_result);
  srpc_free(srpc);
  srpc = NULL;
}

//---------------------------------------------------------
// REGISTER CLIENT
//---------------------------------------------------------

TEST_F(SrpcTest, call_registerclient) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TCS_SuplaRegisterClient, registerclient);

  ASSERT_GT(srpc_cs_async_registerclient(srpc, &registerclient), 0);
  SendAndReceive(SUPLA_CS_CALL_REGISTER_CLIENT, 298);

  ASSERT_FALSE(cr_rd.data.cs_register_client == NULL);

  ASSERT_EQ(0, memcmp(cr_rd.data.cs_register_client, &registerclient,
                      sizeof(TCS_SuplaRegisterClient)));

  free(cr_rd.data.cs_register_client);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_registerclient_b) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TCS_SuplaRegisterClient_B, registerclient_b);

  ASSERT_GT(srpc_cs_async_registerclient_b(srpc, &registerclient_b), 0);
  SendAndReceive(SUPLA_CS_CALL_REGISTER_CLIENT_B, 363);

  ASSERT_FALSE(cr_rd.data.cs_register_client_b == NULL);

  ASSERT_EQ(0, memcmp(cr_rd.data.cs_register_client_b, &registerclient_b,
                      sizeof(TCS_SuplaRegisterClient_B)));

  free(cr_rd.data.cs_register_client_b);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_registerclient_c) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TCS_SuplaRegisterClient_C, registerclient_c);

  ASSERT_GT(srpc_cs_async_registerclient_c(srpc, &registerclient_c), 0);
  SendAndReceive(SUPLA_CS_CALL_REGISTER_CLIENT_C, 598);

  ASSERT_FALSE(cr_rd.data.cs_register_client_c == NULL);

  ASSERT_EQ(0, memcmp(cr_rd.data.cs_register_client_c, &registerclient_c,
                      sizeof(TCS_SuplaRegisterClient_C)));

  free(cr_rd.data.cs_register_client_c);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_registerclient_d) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TCS_SuplaRegisterClient_D, registerclient_d);

  ASSERT_GT(srpc_cs_async_registerclient_d(srpc, &registerclient_d), 0);
  SendAndReceive(SUPLA_CS_CALL_REGISTER_CLIENT_D, 662);

  ASSERT_FALSE(cr_rd.data.cs_register_client_d == NULL);

  ASSERT_EQ(0, memcmp(cr_rd.data.cs_register_client_d, &registerclient_d,
                      sizeof(TCS_SuplaRegisterClient_D)));

  free(cr_rd.data.cs_register_client_d);
  srpc_free(srpc);
  srpc = NULL;
}

SRPC_CALL_BASIC_TEST(srpc_sc_async_registerclient_result,
                     TSC_SuplaRegisterClientResult,
                     SUPLA_SC_CALL_REGISTER_CLIENT_RESULT, 42,
                     sc_register_client_result);

SRPC_CALL_BASIC_TEST(srpc_sc_async_registerclient_result_b,
                     TSC_SuplaRegisterClientResult_B,
                     SUPLA_SC_CALL_REGISTER_CLIENT_RESULT_B, 50,
                     sc_register_client_result_b);

SRPC_CALL_BASIC_TEST(srpc_sc_async_registerclient_result_c,
                     TSC_SuplaRegisterClientResult_C,
                     SUPLA_SC_CALL_REGISTER_CLIENT_RESULT_C, 54,
                     sc_register_client_result_c);

#if SUPLA_PROTO_VERSION >= 19
SRPC_CALL_BASIC_TEST(srpc_sc_async_registerclient_result_d,
                     TSC_SuplaRegisterClientResult_D,
                     SUPLA_SC_CALL_REGISTER_CLIENT_RESULT_D, 50,
                     sc_register_client_result_d);
#endif /*SUPLA_PROTO_VERSION >= 19*/
//---------------------------------------------------------
// LOCATION UPDATE
//---------------------------------------------------------

TEST_F(SrpcTest, call_location_update_with_over_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaLocation, location);

  location.CaptionSize = SUPLA_LOCATION_CAPTION_MAXSIZE + 1;

  ASSERT_EQ(srpc_sc_async_location_update(srpc, &location), 0);

  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_location_update_with_full_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaLocation, location);

  location.CaptionSize = SUPLA_LOCATION_CAPTION_MAXSIZE;

  ASSERT_GT(srpc_sc_async_location_update(srpc, &location), 0);
  SendAndReceive(SUPLA_SC_CALL_LOCATION_UPDATE, 433);

  ASSERT_FALSE(cr_rd.data.sc_location == NULL);

  ASSERT_EQ(
      0, memcmp(cr_rd.data.sc_location, &location, sizeof(TSC_SuplaLocation)));

  free(cr_rd.data.sc_location);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_location_update_without_caption) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaLocation, location);

  location.CaptionSize = 0;

  ASSERT_GT(srpc_sc_async_location_update(srpc, &location), 0);
  SendAndReceive(SUPLA_SC_CALL_LOCATION_UPDATE, 32);

  ASSERT_FALSE(cr_rd.data.sc_location == NULL);

  ASSERT_EQ(0,
            memcmp(cr_rd.data.sc_location, &location,
                   sizeof(TSC_SuplaLocation) - SUPLA_LOCATION_CAPTION_MAXSIZE));

  free(cr_rd.data.sc_location);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_locationpack_update_with_over_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaLocationPack, location_pack);

  location_pack.count = SUPLA_LOCATIONPACK_MAXCOUNT + 1;

  ASSERT_EQ(srpc_sc_async_locationpack_update(srpc, &location_pack), 0);

  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_locationpack_update_with_zero_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaLocationPack, location_pack);

  location_pack.count = 0;

  ASSERT_EQ(srpc_sc_async_locationpack_update(srpc, &location_pack), 0);

  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_locationpack_update_with_caption_over_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaLocationPack, location_pack);

  location_pack.count = SUPLA_LOCATIONPACK_MAXCOUNT;

  location_pack.items[0].CaptionSize = SUPLA_LOCATION_CAPTION_MAXSIZE + 1;

  for (int a = 1; a < SUPLA_LOCATIONPACK_MAXCOUNT; a++) {
    location_pack.items[a].CaptionSize = SUPLA_LOCATION_CAPTION_MAXSIZE;
  }

  ASSERT_GT(srpc_sc_async_locationpack_update(srpc, &location_pack), 0);
  SendAndReceive(SUPLA_SC_CALL_LOCATIONPACK_UPDATE, 7821);

  ASSERT_FALSE(cr_rd.data.sc_location_pack == NULL);
  ASSERT_EQ(cr_rd.data.sc_location_pack->count,
            SUPLA_LOCATIONPACK_MAXCOUNT - 1);
  ASSERT_EQ(cr_rd.data.sc_location_pack->total_left, location_pack.total_left);

  for (int a = 0; a < SUPLA_LOCATIONPACK_MAXCOUNT - 1; a++) {
    ASSERT_EQ(
        memcmp(&cr_rd.data.sc_location_pack->items[a],
               &location_pack.items[a + 1],
               sizeof(TSC_SuplaLocation) - SUPLA_LOCATION_CAPTION_MAXSIZE +
                   location_pack.items[a + 1].CaptionSize),
        0);
  }

  free(cr_rd.data.sc_location_pack);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_locationpack_update_with_full_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaLocationPack, location_pack);

  location_pack.count = SUPLA_LOCATIONPACK_MAXCOUNT;

  for (int a = 0; a < SUPLA_LOCATIONPACK_MAXCOUNT; a++) {
    location_pack.items[a].CaptionSize = SUPLA_LOCATION_CAPTION_MAXSIZE;
  }

  ASSERT_GT(srpc_sc_async_locationpack_update(srpc, &location_pack), 0);
  SendAndReceive(SUPLA_SC_CALL_LOCATIONPACK_UPDATE, 8231);

  ASSERT_FALSE(cr_rd.data.sc_location_pack == NULL);

  ASSERT_EQ(0, memcmp(cr_rd.data.sc_location_pack, &location_pack,
                      sizeof(TSC_SuplaLocationPack)));

  free(cr_rd.data.sc_location_pack);
  srpc_free(srpc);
  srpc = NULL;
}

//---------------------------------------------------------
// CHANNEL PACK UPDATE
//---------------------------------------------------------

SRPC_CALL_CHANNEL_PACK_UPDATE_TEST_WITH_SIZE_PARAM(
    srpc_sc_async_channelpack_update, TSC_SuplaChannelPack, TSC_SuplaChannel,
    SUPLA_SC_CALL_CHANNELPACK_UPDATE, 8296, 8731, sc_channel_pack);

SRPC_CALL_CHANNEL_PACK_UPDATE_TEST_WITH_SIZE_PARAM(
    srpc_sc_async_channelpack_update_b, TSC_SuplaChannelPack_B,
    TSC_SuplaChannel_B, SUPLA_SC_CALL_CHANNELPACK_UPDATE_B, 8467, 8911,
    sc_channel_pack_b);

SRPC_CALL_CHANNEL_PACK_UPDATE_TEST_WITH_SIZE_PARAM(
    srpc_sc_async_channelpack_update_c, TSC_SuplaChannelPack_C,
    TSC_SuplaChannel_C, SUPLA_SC_CALL_CHANNELPACK_UPDATE_C, 8771, 9231,
    sc_channel_pack_c);

SRPC_CALL_CHANNEL_PACK_UPDATE_TEST_WITH_SIZE_PARAM(
    srpc_sc_async_channelpack_update_d, TSC_SuplaChannelPack_D,
    TSC_SuplaChannel_D, SUPLA_SC_CALL_CHANNELPACK_UPDATE_D, 8790, 9251,
    sc_channel_pack_d);

SRPC_CALL_CHANNEL_PACK_UPDATE_TEST_WITH_SIZE_PARAM(
    srpc_sc_async_channelpack_update_e, TSC_SuplaChannelPack_E,
    TSC_SuplaChannel_E, SUPLA_SC_CALL_CHANNELPACK_UPDATE_E, 8942, 9411,
    sc_channel_pack_e);

//---------------------------------------------------------
// CHANNEL VALUE UPDATE
//---------------------------------------------------------

TEST_F(SrpcTest, call_channel_value_update) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaChannelValue, value);

  ASSERT_GT(srpc_sc_async_channel_value_update(srpc, &value), 0);
  SendAndReceive(SUPLA_SC_CALL_CHANNEL_VALUE_UPDATE, 45);

  ASSERT_FALSE(cr_rd.data.sc_channel_value == NULL);

  ASSERT_EQ(0, memcmp(cr_rd.data.sc_channel_value, &value,
                      sizeof(TSC_SuplaChannelValue)));

  free(cr_rd.data.sc_channel_value);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_channel_value_update_b) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaChannelValue_B, value);

  ASSERT_GT(srpc_sc_async_channel_value_update_b(srpc, &value), 0);
  SendAndReceive(SUPLA_SC_CALL_CHANNEL_VALUE_UPDATE_B, 46);

  ASSERT_FALSE(cr_rd.data.sc_channel_value_b == NULL);

  ASSERT_EQ(0, memcmp(cr_rd.data.sc_channel_value_b, &value,
                      sizeof(TSC_SuplaChannelValue_B)));

  free(cr_rd.data.sc_channel_value_b);
  srpc_free(srpc);
  srpc = NULL;
}

//---------------------------------------------------------
// CHANNEL GROUP PACK UPDATE
//---------------------------------------------------------

TEST_F(SrpcTest, call_channelgroup_pack_update_with_over_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaChannelGroupPack, pack);

  pack.count = SUPLA_CHANNELGROUP_PACK_MAXCOUNT + 1;

  ASSERT_EQ(srpc_sc_async_channelgroup_pack_update(srpc, &pack), 0);

  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_channelgroup_pack_update_with_zero_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaChannelGroupPack, pack);

  pack.count = 0;

  ASSERT_EQ(srpc_sc_async_channelgroup_pack_update(srpc, &pack), 0);

  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_channelgroup_pack_update_with_caption_over_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaChannelGroupPack, pack);

  pack.count = SUPLA_CHANNELGROUP_PACK_MAXCOUNT;

  pack.items[0].CaptionSize = SUPLA_CHANNELGROUP_CAPTION_MAXSIZE + 1;

  for (int a = 1; a < SUPLA_CHANNELPACK_MAXCOUNT; a++) {
    pack.items[a].CaptionSize = SUPLA_CHANNELGROUP_CAPTION_MAXSIZE;
  }

  ASSERT_GT(srpc_sc_async_channelgroup_pack_update(srpc, &pack), 0);
  SendAndReceive(SUPLA_SC_CALL_CHANNELGROUP_PACK_UPDATE, 8125);

  ASSERT_FALSE(cr_rd.data.sc_channelgroup_pack == NULL);
  ASSERT_EQ(cr_rd.data.sc_channelgroup_pack->count,
            SUPLA_CHANNELGROUP_PACK_MAXCOUNT - 1);
  ASSERT_EQ(cr_rd.data.sc_channelgroup_pack->total_left, pack.total_left);

  for (int a = 0; a < SUPLA_CHANNELGROUP_PACK_MAXCOUNT - 1; a++) {
    ASSERT_EQ(
        memcmp(&cr_rd.data.sc_channelgroup_pack->items[a], &pack.items[a + 1],
               sizeof(TSC_SuplaChannelGroup) -
                   SUPLA_CHANNELGROUP_CAPTION_MAXSIZE +
                   pack.items[a + 1].CaptionSize),
        0);
  }

  free(cr_rd.data.sc_channelgroup_pack);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_channelgroup_pack_update_with_full_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaChannelGroupPack, pack);

  pack.count = SUPLA_CHANNELGROUP_PACK_MAXCOUNT;

  for (int a = 0; a < SUPLA_CHANNELGROUP_PACK_MAXCOUNT; a++) {
    pack.items[a].CaptionSize = SUPLA_CHANNELGROUP_CAPTION_MAXSIZE;
  }

  ASSERT_GT(srpc_sc_async_channelgroup_pack_update(srpc, &pack), 0);
  SendAndReceive(SUPLA_SC_CALL_CHANNELGROUP_PACK_UPDATE, 8551);

  ASSERT_FALSE(cr_rd.data.sc_channelgroup_pack == NULL);

  ASSERT_EQ(0, memcmp(cr_rd.data.sc_channelgroup_pack, &pack,
                      sizeof(TSC_SuplaChannelGroupPack)));

  free(cr_rd.data.sc_channelgroup_pack);
  srpc_free(srpc);
  srpc = NULL;
}

//---------------------------------------------------------
// CHANNEL GROUP PACK B UPDATE
//---------------------------------------------------------

TEST_F(SrpcTest, call_channelgroup_pack_update_b_with_over_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaChannelGroupPack_B, pack);

  pack.count = SUPLA_CHANNELGROUP_PACK_MAXCOUNT + 1;

  ASSERT_EQ(srpc_sc_async_channelgroup_pack_update_b(srpc, &pack), 0);

  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_channelgroup_pack_update_b_with_zero_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaChannelGroupPack_B, pack);

  pack.count = 0;

  ASSERT_EQ(srpc_sc_async_channelgroup_pack_update_b(srpc, &pack), 0);

  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_channelgroup_pack_update_b_with_caption_over_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaChannelGroupPack_B, pack);

  pack.count = SUPLA_CHANNELGROUP_PACK_MAXCOUNT;

  pack.items[0].CaptionSize = SUPLA_CHANNELGROUP_CAPTION_MAXSIZE + 1;

  for (int a = 1; a < SUPLA_CHANNELPACK_MAXCOUNT; a++) {
    pack.items[a].CaptionSize = SUPLA_CHANNELGROUP_CAPTION_MAXSIZE;
  }

  ASSERT_GT(srpc_sc_async_channelgroup_pack_update_b(srpc, &pack), 0);
  SendAndReceive(SUPLA_SC_CALL_CHANNELGROUP_PACK_UPDATE_B, 8201);

  ASSERT_FALSE(cr_rd.data.sc_channelgroup_pack_b == NULL);
  ASSERT_EQ(cr_rd.data.sc_channelgroup_pack_b->count,
            SUPLA_CHANNELGROUP_PACK_MAXCOUNT - 1);
  ASSERT_EQ(cr_rd.data.sc_channelgroup_pack_b->total_left, pack.total_left);

  for (int a = 0; a < SUPLA_CHANNELGROUP_PACK_MAXCOUNT - 1; a++) {
    ASSERT_EQ(
        memcmp(&cr_rd.data.sc_channelgroup_pack_b->items[a], &pack.items[a + 1],
               sizeof(TSC_SuplaChannelGroup_B) -
                   SUPLA_CHANNELGROUP_CAPTION_MAXSIZE +
                   pack.items[a + 1].CaptionSize),
        0);
  }

  free(cr_rd.data.sc_channelgroup_pack_b);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_channelgroup_pack_update_b_with_full_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaChannelGroupPack_B, pack);

  pack.count = SUPLA_CHANNELGROUP_PACK_MAXCOUNT;

  for (int a = 0; a < SUPLA_CHANNELGROUP_PACK_MAXCOUNT; a++) {
    pack.items[a].CaptionSize = SUPLA_CHANNELGROUP_CAPTION_MAXSIZE;
  }

  ASSERT_GT(srpc_sc_async_channelgroup_pack_update_b(srpc, &pack), 0);
  SendAndReceive(SUPLA_SC_CALL_CHANNELGROUP_PACK_UPDATE_B, 8631);

  ASSERT_FALSE(cr_rd.data.sc_channelgroup_pack_b == NULL);

  ASSERT_EQ(0, memcmp(cr_rd.data.sc_channelgroup_pack_b, &pack,
                      sizeof(TSC_SuplaChannelGroupPack_B)));

  free(cr_rd.data.sc_channelgroup_pack_b);
  srpc_free(srpc);
  srpc = NULL;
}

//---------------------------------------------------------
// CHANNEL GROUP RELATION PACK UPDATE
//---------------------------------------------------------

TEST_F(SrpcTest, call_channelgroup_relation_pack_update_with_over_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaChannelGroupRelationPack, pack);

  pack.count = SUPLA_CHANNELGROUP_RELATION_PACK_MAXCOUNT + 1;

  ASSERT_EQ(srpc_sc_async_channelgroup_relation_pack_update(srpc, &pack), 0);

  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_channelgroup_relation_pack_update_with_zero_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaChannelGroupRelationPack, pack);

  pack.count = SUPLA_CHANNELGROUP_RELATION_PACK_MAXCOUNT + 1;

  ASSERT_EQ(srpc_sc_async_channelgroup_relation_pack_update(srpc, &pack), 0);

  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_channelgroup_relation_pack_update_with_full_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaChannelGroupRelationPack, pack);

  pack.count = SUPLA_CHANNELGROUP_RELATION_PACK_MAXCOUNT;

  ASSERT_GT(srpc_sc_async_channelgroup_relation_pack_update(srpc, &pack), 0);
  SendAndReceive(SUPLA_SC_CALL_CHANNELGROUP_RELATION_PACK_UPDATE, 931);

  ASSERT_FALSE(cr_rd.data.sc_channelgroup_relation_pack == NULL);

  ASSERT_EQ(0, memcmp(cr_rd.data.sc_channelgroup_relation_pack, &pack,
                      sizeof(TSC_SuplaChannelGroupRelationPack)));

  free(cr_rd.data.sc_channelgroup_relation_pack);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_channelgroup_relation_pack_update_with_minimum_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaChannelGroupRelationPack, pack);

  pack.count = 1;

  ASSERT_GT(srpc_sc_async_channelgroup_relation_pack_update(srpc, &pack), 0);
  SendAndReceive(SUPLA_SC_CALL_CHANNELGROUP_RELATION_PACK_UPDATE, 40);

  ASSERT_FALSE(cr_rd.data.sc_channelgroup_relation_pack == NULL);

  ASSERT_EQ(0, memcmp(cr_rd.data.sc_channelgroup_relation_pack, &pack,
                      sizeof(TSC_SuplaChannelGroupRelationPack) -
                          ((SUPLA_CHANNELGROUP_RELATION_PACK_MAXCOUNT - 1) *
                           sizeof(TSC_SuplaChannelGroupRelation))));

  free(cr_rd.data.sc_channelgroup_relation_pack);
  srpc_free(srpc);
  srpc = NULL;
}

//---------------------------------------------------------
// CHANNEL RELATION PACK
//---------------------------------------------------------

TEST_F(SrpcTest, srpc_sc_async_channel_relation_pack_update_with_over_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaChannelRelationPack, pack);

  pack.count = SUPLA_CHANNEL_RELATION_PACK_MAXCOUNT + 1;

  ASSERT_EQ(srpc_sc_async_channel_relation_pack_update(srpc, &pack), 0);

  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, srpc_sc_async_channel_relation_pack_update_with_zero_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaChannelRelationPack, pack);

  pack.count = SUPLA_CHANNEL_RELATION_PACK_MAXCOUNT + 1;

  ASSERT_EQ(srpc_sc_async_channel_relation_pack_update(srpc, &pack), 0);

  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, srpc_sc_async_channel_relation_pack_update_with_full_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaChannelRelationPack, pack);

  pack.count = SUPLA_CHANNEL_RELATION_PACK_MAXCOUNT;

  ASSERT_GT(srpc_sc_async_channel_relation_pack_update(srpc, &pack), 0);
  SendAndReceive(SUPLA_SC_CALL_CHANNEL_RELATION_PACK_UPDATE, 1131);

  ASSERT_FALSE(cr_rd.data.sc_channel_relation_pack == NULL);

  ASSERT_EQ(0, memcmp(cr_rd.data.sc_channel_relation_pack, &pack,
                      sizeof(TSC_SuplaChannelRelationPack)));

  free(cr_rd.data.sc_channel_relation_pack);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, srpc_sc_async_channel_relation_pack_update_with_minimum_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaChannelRelationPack, pack);

  pack.count = 1;

  ASSERT_GT(srpc_sc_async_channel_relation_pack_update(srpc, &pack), 0);
  SendAndReceive(SUPLA_SC_CALL_CHANNEL_RELATION_PACK_UPDATE, 42);

  ASSERT_FALSE(cr_rd.data.sc_channel_relation_pack == NULL);

  ASSERT_EQ(0, memcmp(cr_rd.data.sc_channel_relation_pack, &pack,
                      sizeof(TSC_SuplaChannelRelationPack) -
                          ((SUPLA_CHANNEL_RELATION_PACK_MAXCOUNT - 1) *
                           sizeof(TSC_SuplaChannelRelation))));

  free(cr_rd.data.sc_channelgroup_relation_pack);
  srpc_free(srpc);
  srpc = NULL;
}

//---------------------------------------------------------
// CHANNEL VALUE PACK
//---------------------------------------------------------

SRPC_CALL_CHANNEL_VALUEPACK_UPDATE_TEST_WITH_SIZE_PARAM(
    srpc_sc_async_channelvalue_pack_update, TSC_SuplaChannelValuePack,
    TSC_SuplaChannelValue, SUPLA_SC_CALL_CHANNELVALUE_PACK_UPDATE, 471, 53,
    sc_channelvalue_pack);

SRPC_CALL_CHANNEL_VALUEPACK_UPDATE_TEST_WITH_SIZE_PARAM(
    srpc_sc_async_channelvalue_pack_update_b, TSC_SuplaChannelValuePack_B,
    TSC_SuplaChannelValue_B, SUPLA_SC_CALL_CHANNELVALUE_PACK_UPDATE_B, 491, 54,
    sc_channelvalue_pack_b);

//---------------------------------------------------------
// CHANNEL EXTENDED VALUE PACK
//---------------------------------------------------------

TEST_F(SrpcTest, call_channelextendedvalue_pack_update_with_over_count) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaChannelExtendedValuePack, pack);

  pack.count = SUPLA_CHANNELEXTENDEDVALUE_PACK_MAXCOUNT + 1;
  pack.pack_size = 1;

  ASSERT_EQ(srpc_sc_async_channelextendedvalue_pack_update(srpc, &pack), 0);

  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_channelextendedvalue_pack_update_with_zero_count) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaChannelExtendedValuePack, pack);

  pack.count = 0;
  pack.pack_size = 1;

  ASSERT_EQ(srpc_sc_async_channelextendedvalue_pack_update(srpc, &pack), 0);

  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_channelextendedvalue_pack_update_with_over_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaChannelExtendedValuePack, pack);

  pack.count = 1;
  pack.pack_size = SUPLA_CHANNELEXTENDEDVALUE_PACK_MAXDATASIZE + 1;

  ASSERT_EQ(srpc_sc_async_channelextendedvalue_pack_update(srpc, &pack), 0);

  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_channelextendedvalue_pack_update_with_zero_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaChannelExtendedValuePack, pack);

  pack.count = 1;
  pack.pack_size = 0;

  ASSERT_EQ(srpc_sc_async_channelextendedvalue_pack_update(srpc, &pack), 0);

  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_channelextendedvalue_pack_update_with_full_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaChannelExtendedValuePack, pack);

  pack.count = SUPLA_CHANNELEXTENDEDVALUE_PACK_MAXCOUNT;
  pack.pack_size = SUPLA_CHANNELEXTENDEDVALUE_PACK_MAXDATASIZE;

  ASSERT_GT(srpc_sc_async_channelextendedvalue_pack_update(srpc, &pack), 0);

  SendAndReceive(SUPLA_SC_CALL_CHANNELEXTENDEDVALUE_PACK_UPDATE, 10225);

  ASSERT_FALSE(cr_rd.data.sc_channelextendedvalue_pack == NULL);

  ASSERT_EQ(0, memcmp(cr_rd.data.sc_channelextendedvalue_pack, &pack,
                      sizeof(TSC_SuplaChannelExtendedValuePack)));

  free(cr_rd.data.sc_channelextendedvalue_pack);
  srpc_free(srpc);
  srpc = NULL;
}

//---------------------------------------------------------
// CHANNEL STATE PACK
//---------------------------------------------------------

TEST_F(SrpcTest, srpc_sc_async_channel_state_pack_update_with_over_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaChannelStatePack, pack);

  pack.count = SUPLA_CHANNEL_STATE_PACK_MAXCOUNT + 1;

  ASSERT_EQ(srpc_sc_async_channel_state_pack_update(srpc, &pack), 0);

  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, srpc_sc_async_channel_state_pack_update_with_zero_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaChannelStatePack, pack);

  pack.count = SUPLA_CHANNEL_STATE_PACK_MAXCOUNT + 1;

  ASSERT_EQ(srpc_sc_async_channel_state_pack_update(srpc, &pack), 0);

  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, srpc_sc_async_channel_state_pack_update_with_full_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaChannelStatePack, pack);

  pack.count = SUPLA_CHANNEL_STATE_PACK_MAXCOUNT;

  ASSERT_GT(srpc_sc_async_channel_state_pack_update(srpc, &pack), 0);
  SendAndReceive(SUPLA_SC_CALL_CHANNEL_STATE_PACK_UPDATE, 1031);

  ASSERT_FALSE(cr_rd.data.sc_channel_state_pack == NULL);

  ASSERT_EQ(0, memcmp(cr_rd.data.sc_channel_state_pack, &pack,
                      sizeof(TSC_SuplaChannelStatePack)));

  free(cr_rd.data.sc_channel_state_pack);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, srpc_sc_async_channel_state_pack_update_with_minimum_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaChannelStatePack, pack);

  pack.count = 1;

  ASSERT_GT(srpc_sc_async_channel_state_pack_update(srpc, &pack), 0);
  SendAndReceive(SUPLA_SC_CALL_CHANNEL_STATE_PACK_UPDATE, 81);

  ASSERT_FALSE(cr_rd.data.sc_channel_state_pack == NULL);

  ASSERT_EQ(0, memcmp(cr_rd.data.sc_channel_state_pack, &pack,
                      sizeof(TSC_SuplaChannelStatePack) -
                          ((SUPLA_CHANNEL_STATE_PACK_MAXCOUNT - 1) *
                           sizeof(TDSC_ChannelState))));

  free(cr_rd.data.sc_channel_state_pack);
  srpc_free(srpc);
  srpc = NULL;
}

//---------------------------------------------------------
// GET NEXT
//---------------------------------------------------------

SRPC_CALL_WITH_NO_DATA(srpc_cs_async_get_next, SUPLA_CS_CALL_GET_NEXT);

//---------------------------------------------------------
// EVENT
//---------------------------------------------------------

TEST_F(SrpcTest, call_event_with_zero_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaEvent, event);

  event.SenderNameSize = 0;

  ASSERT_GT(srpc_sc_async_event(srpc, &event), 0);
  SendAndReceive(SUPLA_SC_CALL_EVENT, 43);

  ASSERT_FALSE(cr_rd.data.sc_event == NULL);

  ASSERT_EQ(0, memcmp(cr_rd.data.sc_event, &event,
                      sizeof(TSC_SuplaEvent) - SUPLA_SENDER_NAME_MAXSIZE));

  free(cr_rd.data.sc_event);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_event_with_full_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaEvent, event);

  event.SenderNameSize = SUPLA_SENDER_NAME_MAXSIZE;

  ASSERT_GT(srpc_sc_async_event(srpc, &event), 0);
  SendAndReceive(SUPLA_SC_CALL_EVENT, 244);

  ASSERT_FALSE(cr_rd.data.sc_event == NULL);

  ASSERT_EQ(0, memcmp(cr_rd.data.sc_event, &event, sizeof(TSC_SuplaEvent)));

  free(cr_rd.data.sc_event);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_event_with_over_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaEvent, event);

  event.SenderNameSize = SUPLA_SENDER_NAME_MAXSIZE + 1;

  ASSERT_EQ(srpc_sc_async_event(srpc, &event), 0);

  srpc_free(srpc);
  srpc = NULL;
}

//---------------------------------------------------------
// CS - SET CHANNEL NEW VALUE
//---------------------------------------------------------

TEST_F(SrpcTest, call_cs_set_channel_value) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TCS_SuplaChannelNewValue, value);

  ASSERT_GT(srpc_cs_async_set_channel_value(srpc, &value), 0);
  SendAndReceive(SUPLA_CS_CALL_CHANNEL_SET_VALUE, 32);

  ASSERT_FALSE(cr_rd.data.cs_channel_new_value == NULL);

  ASSERT_EQ(0, memcmp(cr_rd.data.cs_channel_new_value, &value,
                      sizeof(TCS_SuplaChannelNewValue)));

  free(cr_rd.data.cs_channel_new_value);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_cs_set_channel_value_b) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TCS_SuplaChannelNewValue_B, value);

  ASSERT_GT(srpc_cs_async_set_channel_value_b(srpc, &value), 0);
  SendAndReceive(SUPLA_CS_CALL_CHANNEL_SET_VALUE_B, 35);

  ASSERT_FALSE(cr_rd.data.cs_channel_new_value_b == NULL);

  ASSERT_EQ(0, memcmp(cr_rd.data.cs_channel_new_value_b, &value,
                      sizeof(TCS_SuplaChannelNewValue_B)));

  free(cr_rd.data.cs_channel_new_value_b);
  srpc_free(srpc);
  srpc = NULL;
}

//---------------------------------------------------------
// OAUTH TOKEN
//---------------------------------------------------------

SRPC_CALL_WITH_NO_DATA(srpc_cs_async_oauth_token_request,
                       SUPLA_CS_CALL_OAUTH_TOKEN_REQUEST);

TEST_F(SrpcTest, call_oauth_token_request_result_with_over_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_OAuthTokenRequestResult, result);

  result.Token.TokenSize = SUPLA_OAUTH_TOKEN_MAXSIZE + 1;

  ASSERT_EQ(srpc_cs_async_oauth_token_request_result(srpc, &result), 0);

  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_oauth_token_request_result_with_full_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_OAuthTokenRequestResult, result);

  result.Token.TokenSize = SUPLA_OAUTH_TOKEN_MAXSIZE;

  ASSERT_GT(srpc_cs_async_oauth_token_request_result(srpc, &result), 0);

  SendAndReceive(SUPLA_SC_CALL_OAUTH_TOKEN_REQUEST_RESULT, 288);

  ASSERT_FALSE(cr_rd.data.sc_oauth_tokenrequest_result == NULL);

  ASSERT_EQ(0, memcmp(cr_rd.data.sc_oauth_tokenrequest_result, &result,
                      sizeof(TSC_OAuthTokenRequestResult)));

  free(cr_rd.data.sc_oauth_tokenrequest_result);
  srpc_free(srpc);
  srpc = NULL;
}

//---------------------------------------------------------
// SUPER USER AUTHORIZATION
//---------------------------------------------------------

TEST_F(SrpcTest, call_superuser_authorization_request) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TCS_SuperUserAuthorizationRequest, request);

  ASSERT_GT(srpc_cs_async_superuser_authorization_request(srpc, &request), 0);
  SendAndReceive(SUPLA_CS_CALL_SUPERUSER_AUTHORIZATION_REQUEST, 343);

  ASSERT_FALSE(cr_rd.data.cs_superuser_authorization_request == NULL);

  ASSERT_EQ(0, memcmp(cr_rd.data.cs_superuser_authorization_request, &request,
                      sizeof(TCS_SuperUserAuthorizationRequest)));

  free(cr_rd.data.cs_superuser_authorization_request);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_superuser_authorization_result) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuperUserAuthorizationResult, result);

  ASSERT_GT(srpc_sc_async_superuser_authorization_result(srpc, &result), 0);
  SendAndReceive(SUPLA_SC_CALL_SUPERUSER_AUTHORIZATION_RESULT, 27);

  ASSERT_FALSE(cr_rd.data.sc_superuser_authorization_result == NULL);

  ASSERT_EQ(0, memcmp(cr_rd.data.sc_superuser_authorization_result, &result,
                      sizeof(TSC_SuperUserAuthorizationResult)));

  free(cr_rd.data.sc_superuser_authorization_result);
  srpc_free(srpc);
  srpc = NULL;
}

SRPC_CALL_WITH_NO_DATA(srpc_cs_async_get_superuser_authorization_result,
                       SUPLA_CS_CALL_GET_SUPERUSER_AUTHORIZATION_RESULT);

//---------------------------------------------------------
// DEVICE CALIBRATION / CONFIG
//---------------------------------------------------------

TEST_F(SrpcTest, call_cs_device_calcfg_request_over_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TCS_DeviceCalCfgRequest, request);

  request.DataSize = SUPLA_CALCFG_DATA_MAXSIZE + 1;

  ASSERT_EQ(srpc_cs_async_device_calcfg_request(srpc, &request), 0);

  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_cs_device_calcfg_request_zero_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TCS_DeviceCalCfgRequest, request);

  request.DataSize = 0;

  ASSERT_GT(srpc_cs_async_device_calcfg_request(srpc, &request), 0);

  SendAndReceive(SUPLA_CS_CALL_DEVICE_CALCFG_REQUEST, 39);

  ASSERT_FALSE(cr_rd.data.cs_device_calcfg_request == NULL);

  ASSERT_EQ(
      0, memcmp(cr_rd.data.cs_device_calcfg_request, &request,
                sizeof(TCS_DeviceCalCfgRequest) - SUPLA_CALCFG_DATA_MAXSIZE));

  free(cr_rd.data.cs_device_calcfg_request);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_cs_device_calcfg_request_full_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TCS_DeviceCalCfgRequest, request);

  request.DataSize = SUPLA_CALCFG_DATA_MAXSIZE;

  ASSERT_GT(srpc_cs_async_device_calcfg_request(srpc, &request), 0);

  SendAndReceive(SUPLA_CS_CALL_DEVICE_CALCFG_REQUEST, 167);

  ASSERT_FALSE(cr_rd.data.cs_device_calcfg_request == NULL);

  ASSERT_EQ(0, memcmp(cr_rd.data.sd_device_calcfg_request, &request,
                      sizeof(TCS_DeviceCalCfgRequest)));

  free(cr_rd.data.cs_device_calcfg_request);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_sc_device_calcfg_result_over_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_DeviceCalCfgResult, result);

  result.DataSize = SUPLA_CALCFG_DATA_MAXSIZE + 1;

  ASSERT_EQ(srpc_sc_async_device_calcfg_result(srpc, &result), 0);

  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_sc_device_calcfg_result_zero_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_DeviceCalCfgResult, result);

  result.DataSize = 0;

  ASSERT_GT(srpc_sc_async_device_calcfg_result(srpc, &result), 0);

  SendAndReceive(SUPLA_SC_CALL_DEVICE_CALCFG_RESULT, 39);

  ASSERT_FALSE(cr_rd.data.sc_device_calcfg_result == NULL);

  ASSERT_EQ(0,
            memcmp(cr_rd.data.sc_device_calcfg_result, &result,
                   sizeof(TSC_DeviceCalCfgResult) - SUPLA_CALCFG_DATA_MAXSIZE));

  free(cr_rd.data.sc_device_calcfg_result);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_sc_device_calcfg_result_full_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_DeviceCalCfgResult, result);

  result.DataSize = SUPLA_CALCFG_DATA_MAXSIZE;

  ASSERT_GT(srpc_sc_async_device_calcfg_result(srpc, &result), 0);

  SendAndReceive(SUPLA_SC_CALL_DEVICE_CALCFG_RESULT, 167);

  ASSERT_FALSE(cr_rd.data.sc_device_calcfg_result == NULL);

  ASSERT_EQ(0, memcmp(cr_rd.data.sc_device_calcfg_result, &result,
                      sizeof(TSC_DeviceCalCfgResult)));

  free(cr_rd.data.sc_device_calcfg_result);
  srpc_free(srpc);
  srpc = NULL;
}

//---------------------------------------------------------
// EXTENDED VALUE TOOLS
//---------------------------------------------------------

TEST_F(SrpcTest, evtool_electricity_meter_value_to_extended) {
  TSuplaChannelExtendedValue ev;
  DECLARE_WITH_RANDOM(TElectricityMeter_ExtendedValue, em_ev_src);
  TElectricityMeter_ExtendedValue em_ev_dst;

  memset(&em_ev_dst, 0, sizeof(TElectricityMeter_ExtendedValue));
  em_ev_src.m_count = EM_MEASUREMENT_COUNT;

  ASSERT_EQ(1, srpc_evtool_v1_emextended2extended(&em_ev_src, &ev));
  ASSERT_EQ(1, srpc_evtool_v1_extended2emextended(&ev, &em_ev_dst));

  ASSERT_EQ(0, memcmp(&em_ev_src, &em_ev_dst,
                      sizeof(TElectricityMeter_ExtendedValue)));

  ASSERT_EQ(1, srpc_evtool_v1_emextended2extended(&em_ev_src, &ev));
  ASSERT_EQ(0, srpc_evtool_v1_emextended2extended(NULL, &ev));
  ASSERT_EQ(0, srpc_evtool_v1_emextended2extended(&em_ev_src, NULL));

  em_ev_src.m_count = -1;
  ASSERT_EQ(0, srpc_evtool_v1_emextended2extended(&em_ev_src, &ev));

  em_ev_src.m_count = EM_MEASUREMENT_COUNT + 1;
  ASSERT_EQ(0, srpc_evtool_v1_emextended2extended(&em_ev_src, &ev));

  em_ev_src.m_count = EM_MEASUREMENT_COUNT;
  ASSERT_EQ(1, srpc_evtool_v1_emextended2extended(&em_ev_src, &ev));
  ASSERT_EQ(0, srpc_evtool_v1_extended2emextended(NULL, &em_ev_dst));
  ASSERT_EQ(0, srpc_evtool_v1_extended2emextended(&ev, NULL));

  ev.type = 0;
  ASSERT_EQ(0, srpc_evtool_v1_extended2emextended(&ev, &em_ev_dst));

  ev.type = EV_TYPE_ELECTRICITY_METER_MEASUREMENT_V1;
  ev.size = 0;
  ASSERT_EQ(0, srpc_evtool_v1_extended2emextended(&ev, &em_ev_dst));

  ev.size = sizeof(TElectricityMeter_ExtendedValue) + 1;
  ASSERT_EQ(0, srpc_evtool_v1_extended2emextended(&ev, &em_ev_dst));

  ev.size = sizeof(TElectricityMeter_ExtendedValue) - 1;
  ASSERT_EQ(0, srpc_evtool_v1_extended2emextended(&ev, &em_ev_dst));
}

TEST_F(SrpcTest, evtool_electricity_meter_value_v2_to_extended) {
  TSuplaChannelExtendedValue ev;
  DECLARE_WITH_RANDOM(TElectricityMeter_ExtendedValue_V2, em_ev_src);
  TElectricityMeter_ExtendedValue_V2 em_ev_dst;

  memset(&em_ev_dst, 0, sizeof(TElectricityMeter_ExtendedValue_V2));
  em_ev_src.m_count = EM_MEASUREMENT_COUNT;

  ASSERT_EQ(1, srpc_evtool_v2_emextended2extended(&em_ev_src, &ev));
  ASSERT_EQ(1, srpc_evtool_v2_extended2emextended(&ev, &em_ev_dst));

  ASSERT_EQ(0, memcmp(&em_ev_src, &em_ev_dst,
                      sizeof(TElectricityMeter_ExtendedValue_V2)));

  ASSERT_EQ(1, srpc_evtool_v2_emextended2extended(&em_ev_src, &ev));
  ASSERT_EQ(0, srpc_evtool_v2_emextended2extended(NULL, &ev));
  ASSERT_EQ(0, srpc_evtool_v2_emextended2extended(&em_ev_src, NULL));

  em_ev_src.m_count = -1;
  ASSERT_EQ(0, srpc_evtool_v2_emextended2extended(&em_ev_src, &ev));

  em_ev_src.m_count = EM_MEASUREMENT_COUNT + 1;
  ASSERT_EQ(0, srpc_evtool_v2_emextended2extended(&em_ev_src, &ev));

  em_ev_src.m_count = EM_MEASUREMENT_COUNT;
  ASSERT_EQ(1, srpc_evtool_v2_emextended2extended(&em_ev_src, &ev));
  ASSERT_EQ(0, srpc_evtool_v2_extended2emextended(NULL, &em_ev_dst));
  ASSERT_EQ(0, srpc_evtool_v2_extended2emextended(&ev, NULL));

  ev.type = 0;
  ASSERT_EQ(0, srpc_evtool_v2_extended2emextended(&ev, &em_ev_dst));

  ev.type = EV_TYPE_ELECTRICITY_METER_MEASUREMENT_V2;
  ev.size = 0;
  ASSERT_EQ(0, srpc_evtool_v2_extended2emextended(&ev, &em_ev_dst));

  ev.size = sizeof(TElectricityMeter_ExtendedValue_V2) + 1;
  ASSERT_EQ(0, srpc_evtool_v2_extended2emextended(&ev, &em_ev_dst));

  ev.size = sizeof(TElectricityMeter_ExtendedValue_V2) - 1;
  ASSERT_EQ(0, srpc_evtool_v2_extended2emextended(&ev, &em_ev_dst));
}

TEST_F(SrpcTest, srpc_evtool_emev_v1to2) {
  DECLARE_WITH_RANDOM(TElectricityMeter_ExtendedValue, emev_v1);
  TElectricityMeter_ExtendedValue_V2 emev_v2;
  memset(&emev_v2, 0, sizeof(TElectricityMeter_ExtendedValue_V2));

  ASSERT_EQ(srpc_evtool_emev_v1to2(NULL, &emev_v2), 0);
  ASSERT_EQ(srpc_evtool_emev_v1to2(&emev_v1, NULL), 0);
  ASSERT_EQ(srpc_evtool_emev_v1to2(&emev_v1, &emev_v2), 1);

  for (int a = 0; a < 3; a++) {
    ASSERT_EQ(emev_v1.total_forward_active_energy[a],
              emev_v2.total_forward_active_energy[a]);
    ASSERT_EQ(emev_v1.total_reverse_active_energy[a],
              emev_v2.total_reverse_active_energy[a]);
    ASSERT_EQ(emev_v1.total_forward_reactive_energy[a],
              emev_v2.total_forward_reactive_energy[a]);
    ASSERT_EQ(emev_v1.total_reverse_reactive_energy[a],
              emev_v2.total_reverse_reactive_energy[a]);
  }

  emev_v1.measured_values ^=
      emev_v1.measured_values & EM_VAR_FORWARD_ACTIVE_ENERGY_BALANCED;
  emev_v1.measured_values ^=
      emev_v1.measured_values & EM_VAR_REVERSE_ACTIVE_ENERGY_BALANCED;

  ASSERT_EQ(emev_v2.total_forward_active_energy_balanced, (unsigned long)0);
  ASSERT_EQ(emev_v2.total_reverse_active_energy_balanced, (unsigned long)0);

  ASSERT_EQ(emev_v1.total_cost, emev_v2.total_cost);
  ASSERT_EQ(emev_v2.total_cost_balanced, 0);
  ASSERT_EQ(emev_v1.price_per_unit, emev_v2.price_per_unit);
  ASSERT_EQ(
      memcmp(emev_v1.currency, emev_v2.currency, sizeof(emev_v1.currency)), 0);
  ASSERT_EQ(emev_v1.measured_values, emev_v2.measured_values);
  ASSERT_EQ(emev_v1.period, emev_v2.period);
  ASSERT_EQ(emev_v1.m_count, emev_v2.m_count);
  ASSERT_EQ(memcmp(emev_v1.m, emev_v2.m, sizeof(emev_v1.m)), 0);
}

TEST_F(SrpcTest, srpc_evtool_emev_v2to1) {
  DECLARE_WITH_RANDOM(TElectricityMeter_ExtendedValue_V2, emev_v2);
  TElectricityMeter_ExtendedValue emev_v1;
  memset(&emev_v1, 0, sizeof(TElectricityMeter_ExtendedValue));

  emev_v2.measured_values |= EM_VAR_FORWARD_ACTIVE_ENERGY_BALANCED;
  emev_v2.measured_values |= EM_VAR_REVERSE_ACTIVE_ENERGY_BALANCED;

  ASSERT_EQ(srpc_evtool_emev_v2to1(NULL, &emev_v1), 0);
  ASSERT_EQ(srpc_evtool_emev_v2to1(&emev_v2, NULL), 0);
  ASSERT_EQ(srpc_evtool_emev_v2to1(&emev_v2, &emev_v1), 1);

  for (int a = 0; a < 3; a++) {
    ASSERT_EQ(emev_v1.total_forward_active_energy[a],
              emev_v2.total_forward_active_energy[a]);
    ASSERT_EQ(emev_v1.total_reverse_active_energy[a],
              emev_v2.total_reverse_active_energy[a]);
    ASSERT_EQ(emev_v1.total_forward_reactive_energy[a],
              emev_v2.total_forward_reactive_energy[a]);
    ASSERT_EQ(emev_v1.total_reverse_reactive_energy[a],
              emev_v2.total_reverse_reactive_energy[a]);
  }

  emev_v2.measured_values ^= EM_VAR_FORWARD_ACTIVE_ENERGY_BALANCED;
  emev_v2.measured_values ^= EM_VAR_REVERSE_ACTIVE_ENERGY_BALANCED;

  ASSERT_EQ(emev_v1.total_cost, emev_v2.total_cost);
  ASSERT_EQ(emev_v1.price_per_unit, emev_v2.price_per_unit);
  ASSERT_EQ(
      memcmp(emev_v1.currency, emev_v2.currency, sizeof(emev_v1.currency)), 0);
  ASSERT_EQ(emev_v1.measured_values, emev_v2.measured_values);
  ASSERT_EQ(emev_v1.period, emev_v2.period);
  ASSERT_EQ(emev_v1.m_count, emev_v2.m_count);
  ASSERT_EQ(memcmp(emev_v1.m, emev_v2.m, sizeof(emev_v1.m)), 0);
}

TEST_F(SrpcTest, evtool_electricity_meter_value_v3_to_extended) {
  TSuplaChannelExtendedValue ev;
  DECLARE_WITH_RANDOM(TElectricityMeter_ExtendedValue_V3, em_ev_src);
  TElectricityMeter_ExtendedValue_V3 em_ev_dst;

  memset(&em_ev_dst, 0, sizeof(TElectricityMeter_ExtendedValue_V3));
  em_ev_src.m_count = EM_MEASUREMENT_COUNT;

  ASSERT_EQ(1, srpc_evtool_v3_emextended2extended(&em_ev_src, &ev));
  ASSERT_EQ(1, srpc_evtool_v3_extended2emextended(&ev, &em_ev_dst));

  ASSERT_EQ(0, memcmp(&em_ev_src, &em_ev_dst,
                      sizeof(TElectricityMeter_ExtendedValue_V3)));

  ASSERT_EQ(1, srpc_evtool_v3_emextended2extended(&em_ev_src, &ev));
  ASSERT_EQ(0, srpc_evtool_v3_emextended2extended(NULL, &ev));
  ASSERT_EQ(0, srpc_evtool_v3_emextended2extended(&em_ev_src, NULL));

  em_ev_src.m_count = -1;
  ASSERT_EQ(0, srpc_evtool_v3_emextended2extended(&em_ev_src, &ev));

  em_ev_src.m_count = EM_MEASUREMENT_COUNT + 1;
  ASSERT_EQ(0, srpc_evtool_v3_emextended2extended(&em_ev_src, &ev));

  em_ev_src.m_count = EM_MEASUREMENT_COUNT;
  ASSERT_EQ(1, srpc_evtool_v3_emextended2extended(&em_ev_src, &ev));
  ASSERT_EQ(0, srpc_evtool_v3_extended2emextended(NULL, &em_ev_dst));
  ASSERT_EQ(0, srpc_evtool_v3_extended2emextended(&ev, NULL));

  ev.type = 0;
  ASSERT_EQ(0, srpc_evtool_v3_extended2emextended(&ev, &em_ev_dst));

  ev.type = EV_TYPE_ELECTRICITY_METER_MEASUREMENT_V3;
  ev.size = 0;
  ASSERT_EQ(0, srpc_evtool_v3_extended2emextended(&ev, &em_ev_dst));

  ev.size = sizeof(TElectricityMeter_ExtendedValue_V3) + 1;
  ASSERT_EQ(0, srpc_evtool_v3_extended2emextended(&ev, &em_ev_dst));

  ev.size = sizeof(TElectricityMeter_ExtendedValue_V3) - 1;
  ASSERT_EQ(0, srpc_evtool_v3_extended2emextended(&ev, &em_ev_dst));
}

TEST_F(SrpcTest, srpc_evtool_emev_v2to3) {
  DECLARE_WITH_RANDOM(TElectricityMeter_ExtendedValue_V2, emev_v2);
  TElectricityMeter_ExtendedValue_V3 emev_v3;
  memset(&emev_v3, 0, sizeof(TElectricityMeter_ExtendedValue_V3));

  ASSERT_EQ(srpc_evtool_emev_v2to3(NULL, &emev_v3), 0);
  ASSERT_EQ(srpc_evtool_emev_v2to3(&emev_v2, NULL), 0);
  ASSERT_EQ(srpc_evtool_emev_v2to3(&emev_v2, &emev_v3), 1);

  for (int a = 0; a < 3; a++) {
    ASSERT_EQ(emev_v2.total_forward_active_energy[a],
              emev_v3.total_forward_active_energy[a]);
    ASSERT_EQ(emev_v2.total_reverse_active_energy[a],
              emev_v3.total_reverse_active_energy[a]);
    ASSERT_EQ(emev_v2.total_forward_reactive_energy[a],
              emev_v3.total_forward_reactive_energy[a]);
    ASSERT_EQ(emev_v2.total_reverse_reactive_energy[a],
              emev_v3.total_reverse_reactive_energy[a]);
  }

  ASSERT_EQ(emev_v2.total_forward_active_energy_balanced,
            emev_v3.total_forward_active_energy_balanced);
  ASSERT_EQ(emev_v2.total_reverse_active_energy_balanced,
            emev_v3.total_reverse_active_energy_balanced);

  emev_v2.measured_values ^=
      emev_v2.measured_values & EM_VAR_VOLTAGE_PHASE_ANGLE_12;

  emev_v2.measured_values ^=
      emev_v2.measured_values & EM_VAR_VOLTAGE_PHASE_ANGLE_13;

  emev_v2.measured_values ^=
      emev_v2.measured_values & EM_VAR_VOLTAGE_PHASE_SEQUENCE;

  emev_v2.measured_values ^=
      emev_v2.measured_values & EM_VAR_CURRENT_PHASE_SEQUENCE;

  ASSERT_EQ(emev_v2.total_cost, emev_v3.total_cost);
  ASSERT_EQ(emev_v2.total_cost_balanced, emev_v3.total_cost_balanced);
  ASSERT_EQ(emev_v2.price_per_unit, emev_v3.price_per_unit);
  ASSERT_EQ(
      memcmp(emev_v2.currency, emev_v3.currency, sizeof(emev_v3.currency)), 0);
  ASSERT_EQ(emev_v2.measured_values, emev_v3.measured_values);
  ASSERT_EQ(emev_v2.period, emev_v3.period);
  ASSERT_EQ(emev_v2.m_count, emev_v3.m_count);
  ASSERT_EQ(memcmp(emev_v2.m, emev_v3.m, sizeof(emev_v3.m)), 0);
}

TEST_F(SrpcTest, evtool_electricity_meter_value_to_latest) {
  DECLARE_WITH_RANDOM(TElectricityMeter_ExtendedValue, em_ev1);
  DECLARE_WITH_RANDOM(TElectricityMeter_ExtendedValue_V2, em_ev2);

  em_ev1.m_count = EM_MEASUREMENT_COUNT;
  em_ev2.m_count = EM_MEASUREMENT_COUNT;

  TSuplaChannelExtendedValue ev1 = {};
  TSuplaChannelExtendedValue ev2 = {};

  EXPECT_TRUE(srpc_evtool_v1_emextended2extended(&em_ev1, &ev1));
  EXPECT_TRUE(srpc_evtool_v2_emextended2extended(&em_ev2, &ev2));

  TElectricityMeter_ExtendedValue_V3 em_ev3;
  EXPECT_TRUE(srpc_evtool_extended2emextended_latest(&ev1, &em_ev3));

  for (int a = 0; a < 3; a++) {
    ASSERT_EQ(em_ev1.total_forward_active_energy[a],
              em_ev3.total_forward_active_energy[a]);
  }

  ASSERT_EQ(memcmp(em_ev1.m, em_ev3.m, sizeof(em_ev3.m)), 0);

  em_ev3 = {};

  EXPECT_TRUE(srpc_evtool_extended2emextended_latest(&ev2, &em_ev3));

  for (int a = 0; a < 3; a++) {
    ASSERT_EQ(em_ev2.total_forward_active_energy[a],
              em_ev3.total_forward_active_energy[a]);
  }

  ASSERT_EQ(memcmp(em_ev2.m, em_ev3.m, sizeof(em_ev3.m)), 0);
}

TEST_F(SrpcTest, evtool_input_counter_value_to_extended) {
  ASSERT_GE((unsigned int)SUPLA_CHANNELEXTENDEDVALUE_SIZE,
            sizeof(TSC_ImpulseCounter_ExtendedValue));

  TSuplaChannelExtendedValue ev;
  DECLARE_WITH_RANDOM(TSC_ImpulseCounter_ExtendedValue, ic_ev_src);
  TSC_ImpulseCounter_ExtendedValue ic_ev_dst;

  memset(&ic_ev_dst, 0, sizeof(TSC_ImpulseCounter_ExtendedValue));

  ASSERT_EQ(1, srpc_evtool_v1_icextended2extended(&ic_ev_src, &ev));
  ASSERT_EQ(1, srpc_evtool_v1_extended2icextended(&ev, &ic_ev_dst));

  ASSERT_EQ(0, memcmp(&ic_ev_src, &ic_ev_dst,
                      sizeof(TSC_ImpulseCounter_ExtendedValue)));

  ASSERT_EQ(1, srpc_evtool_v1_icextended2extended(&ic_ev_src, &ev));
  ASSERT_EQ(0, srpc_evtool_v1_icextended2extended(NULL, &ev));
  ASSERT_EQ(0, srpc_evtool_v1_icextended2extended(&ic_ev_src, NULL));

  ev.type = 0;
  ASSERT_EQ(0, srpc_evtool_v1_extended2icextended(&ev, &ic_ev_dst));

  ev.type = EV_TYPE_IMPULSE_COUNTER_DETAILS_V1;
  ev.size = 0;
  ASSERT_EQ(0, srpc_evtool_v1_extended2icextended(&ev, &ic_ev_dst));

  ev.size = sizeof(TSC_ImpulseCounter_ExtendedValue) + 1;
  ASSERT_EQ(0, srpc_evtool_v1_extended2icextended(&ev, &ic_ev_dst));

  ev.size = sizeof(TSC_ImpulseCounter_ExtendedValue) - 1;
  ASSERT_EQ(0, srpc_evtool_v1_extended2icextended(&ev, &ic_ev_dst));
}

TEST_F(SrpcTest, evtool_v1_extended2thermostatextended) {
  TThermostat_ExtendedValue th_ev;
  DECLARE_WITH_RANDOM(TSuplaChannelExtendedValue, ev);
  ev.type = EV_TYPE_THERMOSTAT_DETAILS_V1;

  ASSERT_EQ(0, srpc_evtool_v1_extended2thermostatextended(NULL, NULL));
  ASSERT_EQ(0, srpc_evtool_v1_extended2thermostatextended(&ev, NULL));
  ASSERT_EQ(0, srpc_evtool_v1_extended2thermostatextended(NULL, &th_ev));

  ev.size = 0;
  ASSERT_EQ(0, srpc_evtool_v1_extended2thermostatextended(&ev, &th_ev));
  ev.size = sizeof(TThermostat_ExtendedValue) + 1;
  ASSERT_EQ(0, srpc_evtool_v1_extended2thermostatextended(&ev, &th_ev));

  ev.size = sizeof(TThermostat_ExtendedValue);
  ASSERT_EQ(1, srpc_evtool_v1_extended2thermostatextended(&ev, &th_ev));
  ASSERT_EQ(0, memcmp(&th_ev, ev.value, sizeof(TThermostat_ExtendedValue)));
}

TEST_F(SrpcTest, evtool_v1_thermostatextended2extended) {
  TSuplaChannelExtendedValue ev;
  DECLARE_WITH_RANDOM(TThermostat_ExtendedValue, th_ev);
  th_ev.Fields = 0;
  ASSERT_EQ(0, srpc_evtool_v1_thermostatextended2extended(NULL, NULL));
  ASSERT_EQ(0, srpc_evtool_v1_thermostatextended2extended(&th_ev, NULL));
  ASSERT_EQ(0, srpc_evtool_v1_thermostatextended2extended(NULL, &ev));

  ASSERT_EQ(1, srpc_evtool_v1_thermostatextended2extended(&th_ev, &ev));
  ASSERT_EQ((unsigned int)1, ev.size);

  th_ev.Fields = THERMOSTAT_FIELD_MeasuredTemperatures;
  ASSERT_EQ(1, srpc_evtool_v1_thermostatextended2extended(&th_ev, &ev));
  ASSERT_EQ((unsigned int)21, ev.size);

  th_ev.Fields = THERMOSTAT_FIELD_PresetTemperatures;
  ASSERT_EQ(1, srpc_evtool_v1_thermostatextended2extended(&th_ev, &ev));
  ASSERT_EQ((unsigned int)41, ev.size);

  th_ev.Fields = THERMOSTAT_FIELD_Flags;
  ASSERT_EQ(1, srpc_evtool_v1_thermostatextended2extended(&th_ev, &ev));
  ASSERT_EQ((unsigned int)57, ev.size);

  th_ev.Fields = THERMOSTAT_FIELD_Values;
  ASSERT_EQ(1, srpc_evtool_v1_thermostatextended2extended(&th_ev, &ev));
  ASSERT_EQ((unsigned int)73, ev.size);

  th_ev.Fields = THERMOSTAT_FIELD_Time;
  ASSERT_EQ(1, srpc_evtool_v1_thermostatextended2extended(&th_ev, &ev));
  ASSERT_EQ((unsigned int)77, ev.size);

  th_ev.Fields = THERMOSTAT_FIELD_Schedule;
  ASSERT_EQ(1, srpc_evtool_v1_thermostatextended2extended(&th_ev, &ev));
  ASSERT_EQ((unsigned int)246, ev.size);

  ASSERT_EQ(0, memcmp(ev.value, &th_ev, sizeof(TThermostat_ExtendedValue)));
}

TEST_F(SrpcTest, srpc_evtool_value_add) {
  TSuplaChannelExtendedValue a = {};
  TSuplaChannelExtendedValue b = {};

  ASSERT_EQ(srpc_evtool_value_add(NULL, NULL), 0);
  ASSERT_EQ(srpc_evtool_value_add(&a, NULL), 0);
  ASSERT_EQ(srpc_evtool_value_add(NULL, &b), 0);
  ASSERT_EQ(srpc_evtool_value_add(&a, &b), 0);

  a.type = EV_TYPE_IMPULSE_COUNTER_DETAILS_V1;
  ASSERT_EQ(srpc_evtool_value_add(&a, &b), 0);

  a.type = EV_TYPE_NONE;
  b.size = SUPLA_CHANNELEXTENDEDVALUE_SIZE;
  set_random(b.value, sizeof(b.value));

  ASSERT_EQ(srpc_evtool_value_add(&a, &b), 0);

  b.type = EV_TYPE_ELECTRICITY_METER_MEASUREMENT_V1;
  b.size = SUPLA_CHANNELEXTENDEDVALUE_SIZE;

  ASSERT_EQ(srpc_evtool_value_add(&a, &b), 1);
  ASSERT_EQ(memcmp(&a, &b, sizeof(a)), 0);

  ASSERT_EQ(srpc_evtool_value_add(&a, &b), 0);

  a.size = 5;
  b.size = 10;

  ASSERT_EQ(srpc_evtool_value_add(&a, &b), 1);
  ASSERT_EQ(a.type, (char)EV_TYPE_MULTI_VALUE);
  ASSERT_EQ(a.size, (unsigned int)25);
}

TEST_F(SrpcTest, srpc_evtool_value_get) {
  TSuplaChannelExtendedValue a = {};
  TSuplaChannelExtendedValue b = {};
  TSuplaChannelExtendedValue c = {};
  TSuplaChannelExtendedValue d = {};
  TSuplaChannelExtendedValue e = {};

  b.type = EV_TYPE_ELECTRICITY_METER_MEASUREMENT_V1;
  b.size = 10;
  c.type = EV_TYPE_IMPULSE_COUNTER_DETAILS_V1;
  c.size = 20;
  d.type = EV_TYPE_THERMOSTAT_DETAILS_V1;
  d.size = 30;
  e.type = EV_TYPE_CHANNEL_STATE_V1;
  e.size = 40;

  set_random(b.value, b.size);
  set_random(c.value, c.size);
  set_random(d.value, d.size);
  set_random(e.value, e.size);

  ASSERT_EQ(a.type, EV_TYPE_NONE);
  ASSERT_EQ(srpc_evtool_value_add(&a, &b), 1);

  ASSERT_EQ(a.type, b.type);

  {
    TSuplaChannelExtendedValue x = {};
    ASSERT_EQ(srpc_evtool_value_get(&a, 0, &x), 1);
    ASSERT_EQ(memcmp(&x, &a, sizeof(a)), 0);
    ASSERT_EQ(srpc_evtool_value_get(&a, 1, &x), 0);
  }

  ASSERT_EQ(srpc_evtool_value_add(&a, &c), 1);
  ASSERT_EQ(a.type, EV_TYPE_MULTI_VALUE);

  unsigned int header_size =
      sizeof(TSuplaChannelExtendedValue) - sizeof(a.value);

  {
    TSuplaChannelExtendedValue x = {};
    ASSERT_EQ(srpc_evtool_value_get(&a, 1, &x), 1);
    ASSERT_EQ(memcmp(&x, &c, header_size + c.size), 0);
    ASSERT_EQ(srpc_evtool_value_get(&a, 2, &x), 0);
  }

  ASSERT_EQ(srpc_evtool_value_add(&a, &d), 1);
  ASSERT_EQ(srpc_evtool_value_add(&a, &e), 1);

  {
    TSuplaChannelExtendedValue x = {};
    ASSERT_EQ(srpc_evtool_value_get(&a, 0, &x), 1);
    ASSERT_EQ(memcmp(&x, &b, header_size + b.size), 0);
  }

  {
    TSuplaChannelExtendedValue x = {};
    ASSERT_EQ(srpc_evtool_value_get(&a, 1, &x), 1);
    ASSERT_EQ(memcmp(&x, &c, header_size + c.size), 0);
  }

  {
    TSuplaChannelExtendedValue x = {};
    ASSERT_EQ(srpc_evtool_value_get(&a, 2, &x), 1);
    ASSERT_EQ(memcmp(&x, &d, header_size + d.size), 0);
  }

  {
    TSuplaChannelExtendedValue x = {};
    ASSERT_EQ(srpc_evtool_value_get(&a, 3, &x), 1);
    ASSERT_EQ(memcmp(&x, &e, header_size + e.size), 0);
    ASSERT_EQ(srpc_evtool_value_get(&a, 4, &x), 0);
  }
}

TEST_F(SrpcTest, srpc_evtool_value_get_truncated_multi_value) {
  const unsigned int header_size =
      sizeof(TSuplaChannelExtendedValue) - SUPLA_CHANNELEXTENDEDVALUE_SIZE;

  TSuplaChannelExtendedValue b = {};
  TSuplaChannelExtendedValue c = {};
  TSuplaChannelExtendedValue multi = {};

  b.type = EV_TYPE_ELECTRICITY_METER_MEASUREMENT_V1;
  b.size = 10;
  set_random(b.value, b.size);
  c.type = EV_TYPE_IMPULSE_COUNTER_DETAILS_V1;
  c.size = 20;
  set_random(c.value, c.size);

  ASSERT_EQ(srpc_evtool_value_add(&multi, &b), 1);
  ASSERT_EQ(srpc_evtool_value_add(&multi, &c), 1);
  ASSERT_EQ(multi.type, EV_TYPE_MULTI_VALUE);

  const unsigned int full_size = 2 * header_size + b.size + c.size;
  ASSERT_EQ(multi.size, full_size);

  TSuplaChannelExtendedValue ev = {};
  TSuplaChannelExtendedValue x = {};

  // Empty container
  ev = multi;
  ev.size = 0;
  EXPECT_EQ(srpc_evtool_value_get(&ev, 0, &x), 0);

  // Truncated inside the header of the first element
  ev = multi;
  ev.size = header_size - 1;
  EXPECT_EQ(srpc_evtool_value_get(&ev, 0, &x), 0);

  // Complete header of the first element, truncated payload
  ev = multi;
  ev.size = header_size + 1;
  EXPECT_EQ(srpc_evtool_value_get(&ev, 0, &x), 0);
  ev.size = header_size + b.size - 1;
  EXPECT_EQ(srpc_evtool_value_get(&ev, 0, &x), 0);

  // Valid first element, second truncated inside its header
  ev = multi;
  ev.size = header_size + b.size + 2;
  x = {};
  EXPECT_EQ(srpc_evtool_value_get(&ev, 0, &x), 1);
  EXPECT_EQ(memcmp(&x, &b, header_size + b.size), 0);
  EXPECT_EQ(srpc_evtool_value_get(&ev, 1, &x), 0);

  // Valid first element, second with complete header and truncated payload
  ev = multi;
  ev.size = full_size - 1;
  x = {};
  EXPECT_EQ(srpc_evtool_value_get(&ev, 0, &x), 1);
  EXPECT_EQ(memcmp(&x, &b, header_size + b.size), 0);
  EXPECT_EQ(srpc_evtool_value_get(&ev, 1, &x), 0);

  // Declared size larger than the physical capacity of the buffer
  ev = multi;
  ev.size = 0xFFFFFFFF;
  x = {};
  EXPECT_EQ(srpc_evtool_value_get(&ev, 0, &x), 1);
  EXPECT_EQ(memcmp(&x, &b, header_size + b.size), 0);
  x = {};
  EXPECT_EQ(srpc_evtool_value_get(&ev, 1, &x), 1);
  EXPECT_EQ(memcmp(&x, &c, header_size + c.size), 0);
  EXPECT_EQ(srpc_evtool_value_get(&ev, 2, &x), 0);

  // Element size that would wrap the bounds arithmetic around
  ev = multi;
  ((TSuplaChannelExtendedValue *)&ev.value[header_size + b.size])->size =
      0xFFFFFFF0;
  EXPECT_EQ(srpc_evtool_value_get(&ev, 1, &x), 0);
}

//---------------------------------------------------------
// GET USER LOCALTIME
//---------------------------------------------------------

SRPC_CALL_WITH_NO_DATA(srpc_dcs_async_get_user_localtime,
                       SUPLA_DCS_CALL_GET_USER_LOCALTIME);

TEST_F(SrpcTest, call_get_user_localtime_result) {
  DECLARE_WITH_RANDOM(TSDC_UserLocalTimeResult, result);

  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  ASSERT_EQ(srpc_sdc_async_get_user_localtime_result(srpc, NULL), 0);

  result.timezoneSize = -1;
  ASSERT_EQ(srpc_sdc_async_get_user_localtime_result(srpc, &result), 0);

  result.timezoneSize = SUPLA_TIMEZONE_MAXSIZE + 1;
  ASSERT_EQ(srpc_sdc_async_get_user_localtime_result(srpc, &result), 0);

  result.timezoneSize = 0;
  ASSERT_GT(srpc_sdc_async_get_user_localtime_result(srpc, &result), 0);
  SendAndReceive(SUPLA_DCS_CALL_GET_USER_LOCALTIME_RESULT, 35);

  ASSERT_FALSE(cr_rd.data.sdc_user_localtime_result == NULL);

  free(cr_rd.data.sdc_user_localtime_result);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_get_user_localtime_result_with_timezone_maxsize) {
  DECLARE_WITH_RANDOM(TSDC_UserLocalTimeResult, result);

  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  result.timezoneSize = SUPLA_TIMEZONE_MAXSIZE;
  ASSERT_GT(srpc_sdc_async_get_user_localtime_result(srpc, &result), 0);
  SendAndReceive(SUPLA_DCS_CALL_GET_USER_LOCALTIME_RESULT, 86);

  ASSERT_FALSE(cr_rd.data.sdc_user_localtime_result == NULL);

  ASSERT_EQ(memcmp(cr_rd.data.sdc_user_localtime_result, &result,
                   sizeof(TSDC_UserLocalTimeResult)),
            0);

  free(cr_rd.data.sdc_user_localtime_result);
  srpc_free(srpc);
  srpc = NULL;
}

//---------------------------------------------------------
// GET CHANNEL STATE
//---------------------------------------------------------

SRPC_CALL_BASIC_TEST(srpc_csd_async_get_channel_state, TCSD_ChannelStateRequest,
                     SUPLA_CSD_CALL_GET_CHANNEL_STATE, 31,
                     csd_channel_state_request);

SRPC_CALL_BASIC_TEST(srpc_csd_async_channel_state_result, TDSC_ChannelState,
                     SUPLA_DSC_CALL_CHANNEL_STATE_RESULT, 73,
                     dsc_channel_state);

//---------------------------------------------------------
// GET CHANNEL BESIC CONFIGURATION
//---------------------------------------------------------
TEST_F(SrpcTest, call_cs_async_get_channel_basic_cfg) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  ASSERT_GT(srpc_cs_async_get_channel_basic_cfg(srpc, 55), 0);
  SendAndReceive(SUPLA_CS_CALL_GET_CHANNEL_BASIC_CFG, 27);

  ASSERT_FALSE(cr_rd.data.cs_channel_basic_cfg_request == NULL);

  ASSERT_EQ(55, cr_rd.data.cs_channel_basic_cfg_request->ChannelID);

  free(cr_rd.data.cs_channel_basic_cfg_request);
  srpc_free(srpc);
  srpc = NULL;
}

SRPC_CALL_BASIC_TEST_WITH_CAPTION(srpc_sc_async_channel_basic_cfg_result,
                                  TSC_ChannelBasicCfg,
                                  SUPLA_SC_CALL_CHANNEL_BASIC_CFG_RESULT, 282,
                                  683, sc_channel_basic_cfg,
                                  SUPLA_CHANNEL_CAPTION_MAXSIZE);

//---------------------------------------------------------
// SET CHANNEL FUNCTION
//---------------------------------------------------------

SRPC_CALL_BASIC_TEST(srpc_cs_async_set_channel_function, TCS_SetChannelFunction,
                     SUPLA_CS_CALL_SET_CHANNEL_FUNCTION, 31,
                     cs_set_channel_function);

SRPC_CALL_BASIC_TEST(srpc_sc_async_set_channel_function_result,
                     TSC_SetChannelFunctionResult,
                     SUPLA_SC_CALL_SET_CHANNEL_FUNCTION_RESULT, 32,
                     sc_set_channel_function_result);

//---------------------------------------------------------
// SET CHANNEL CAPTION
//---------------------------------------------------------

SRPC_CALL_BASIC_TEST_WITH_CAPTION(srpc_dcs_async_set_channel_caption,
                                  TDCS_SetCaption,
                                  SUPLA_DCS_CALL_SET_CHANNEL_CAPTION, 31, 432,
                                  dcs_set_caption,
                                  SUPLA_CHANNEL_CAPTION_MAXSIZE);

SRPC_CALL_BASIC_TEST_WITH_CAPTION(srpc_scd_async_set_channel_caption_result,
                                  TSCD_SetCaptionResult,
                                  SUPLA_SCD_CALL_SET_CHANNEL_CAPTION_RESULT, 32,
                                  433, scd_set_caption_result,
                                  SUPLA_CHANNEL_CAPTION_MAXSIZE);

//---------------------------------------------------------
// SET CHANNEL GROUP CAPTION
//---------------------------------------------------------

SRPC_CALL_BASIC_TEST_WITH_CAPTION(srpc_cs_async_set_channel_group_caption,
                                  TDCS_SetCaption,
                                  SUPLA_CS_CALL_SET_CHANNEL_GROUP_CAPTION, 31,
                                  432, dcs_set_caption,
                                  SUPLA_CHANNEL_GROUP_CAPTION_MAXSIZE);

SRPC_CALL_BASIC_TEST_WITH_CAPTION(
    srpc_sc_async_set_channel_group_caption_result, TSCD_SetCaptionResult,
    SUPLA_SC_CALL_SET_CHANNEL_GROUP_CAPTION_RESULT, 32, 433,
    scd_set_caption_result, SUPLA_CHANNEL_GROUP_CAPTION_MAXSIZE);

//---------------------------------------------------------
// SET LOCATION CAPTION
//---------------------------------------------------------

SRPC_CALL_BASIC_TEST_WITH_CAPTION(srpc_cs_async_set_location_caption,
                                  TDCS_SetCaption,
                                  SUPLA_CS_CALL_SET_LOCATION_CAPTION, 31, 432,
                                  dcs_set_caption,
                                  SUPLA_LOCATION_CAPTION_MAXSIZE);

SRPC_CALL_BASIC_TEST_WITH_CAPTION(srpc_sc_async_set_location_caption_result,
                                  TSCD_SetCaptionResult,
                                  SUPLA_SC_CALL_SET_LOCATION_CAPTION_RESULT, 32,
                                  433, scd_set_caption_result,
                                  SUPLA_LOCATION_CAPTION_MAXSIZE);

//---------------------------------------------------------
// SET SCENE CAPTION
//---------------------------------------------------------

SRPC_CALL_BASIC_TEST_WITH_CAPTION(srpc_cs_async_set_scene_caption,
                                  TDCS_SetCaption,
                                  SUPLA_CS_CALL_SET_SCENE_CAPTION, 31, 432,
                                  dcs_set_caption, SUPLA_SCENE_CAPTION_MAXSIZE);

SRPC_CALL_BASIC_TEST_WITH_CAPTION(srpc_sc_async_set_scene_caption_result,
                                  TSCD_SetCaptionResult,
                                  SUPLA_SC_CALL_SET_SCENE_CAPTION_RESULT, 32,
                                  433, scd_set_caption_result,
                                  SUPLA_SCENE_CAPTION_MAXSIZE);

//---------------------------------------------------------
// CLIENTS RECONNECT REQUEST
//---------------------------------------------------------

SRPC_CALL_WITH_NO_DATA(srpc_cs_async_clients_reconnect_request,
                       SUPLA_CS_CALL_CLIENTS_RECONNECT_REQUEST);

SRPC_CALL_BASIC_TEST(srpc_sc_async_clients_reconnect_request_result,
                     TSC_ClientsReconnectRequestResult,
                     SUPLA_SC_CALL_CLIENTS_RECONNECT_REQUEST_RESULT, 24,
                     sc_clients_reconnect_result);

//---------------------------------------------------------
// SET REGISTRATION ENABLED
//---------------------------------------------------------

SRPC_CALL_BASIC_TEST(srpc_cs_async_set_registration_enabled,
                     TCS_SetRegistrationEnabled,
                     SUPLA_CS_CALL_SET_REGISTRATION_ENABLED, 31,
                     cs_set_registration_enabled);

SRPC_CALL_BASIC_TEST(srpc_sc_async_set_registration_enabled_result,
                     TSC_SetRegistrationEnabledResult,
                     SUPLA_SC_CALL_SET_REGISTRATION_ENABLED_RESULT, 24,
                     sc_set_registration_enabled_result);

//---------------------------------------------------------
// DEVICE RECONNECT REQUEST
//---------------------------------------------------------

SRPC_CALL_BASIC_TEST(srpc_cs_async_device_reconnect_request,
                     TCS_DeviceReconnectRequest,
                     SUPLA_CS_CALL_DEVICE_RECONNECT_REQUEST, 27,
                     cs_device_reconnect_request);

SRPC_CALL_BASIC_TEST(srpc_sc_async_device_reconnect_request_result,
                     TSC_DeviceReconnectRequestResult,
                     SUPLA_SC_CALL_DEVICE_RECONNECT_REQUEST_RESULT, 28,
                     sc_device_reconnect_request_result);

//---------------------------------------------------------
// GET CHANNEL FUNCTIONS
//---------------------------------------------------------

SRPC_CALL_WITH_NO_DATA(srpc_ds_async_get_channel_functions,
                       SUPLA_DS_CALL_GET_CHANNEL_FUNCTIONS);

SRPC_CALL_BASIC_TEST_WITH_SIZE_PARAM(srpc_sd_async_get_channel_functions_result,
                                     TSD_ChannelFunctions,
                                     SUPLA_SD_CALL_GET_CHANNEL_FUNCTIONS_RESULT,
                                     24, 536, sd_channel_functions,
                                     SUPLA_CHANNELMAXCOUNT, Functions,
                                     ChannelCount);

SRPC_CALL_WITH_NO_DATA(srpc_sd_async_device_sync_done,
                       SUPLA_SD_CALL_DEVICE_SYNC_DONE);

//---------------------------------------------------------
// GET CHANNEL CONFIG
//---------------------------------------------------------

SRPC_CALL_BASIC_TEST(srpc_ds_async_get_channel_config_request,
                     TDS_GetChannelConfigRequest,
                     SUPLA_DS_CALL_GET_CHANNEL_CONFIG, 29,
                     ds_get_channel_config_request);

SRPC_CALL_BASIC_TEST_WITH_SIZE_PARAM(srpc_sd_async_get_channel_config_result,
                                     TSD_ChannelConfig,
                                     SUPLA_SD_CALL_GET_CHANNEL_CONFIG_RESULT,
                                     31, 543, sd_channel_config,
                                     SUPLA_CHANNEL_CONFIG_MAXSIZE, Config,
                                     ConfigSize);

//---------------------------------------------------------
// GET CHANNEL CONFIG
//---------------------------------------------------------

SRPC_CALL_BASIC_TEST(srpc_cs_async_get_channel_config_request,
                     TCS_GetChannelConfigRequest,
                     SUPLA_CS_CALL_GET_CHANNEL_CONFIG, 32,
                     cs_get_channel_config_request);

SRPC_CALL_BASIC_TEST_WITH_SIZE_PARAM(
    srpc_sc_async_channel_config_update_or_result,
    TSC_ChannelConfigUpdateOrResult,
    SUPLA_SC_CALL_CHANNEL_CONFIG_UPDATE_OR_RESULT, 35, 547,
    sc_channel_config_update_or_result, SUPLA_CHANNEL_CONFIG_MAXSIZE,
    Config.Config, Config.ConfigSize);

//---------------------------------------------------------
// SET CHANNEL CONFIG
//---------------------------------------------------------

SRPC_CALL_BASIC_TEST_WITH_SIZE_PARAM(srpc_ds_async_set_channel_config_request,
                                     TSDS_SetChannelConfig,
                                     SUPLA_DS_CALL_SET_CHANNEL_CONFIG, 31, 543,
                                     sds_set_channel_config_request,
                                     SUPLA_CHANNEL_CONFIG_MAXSIZE, Config,
                                     ConfigSize);

SRPC_CALL_BASIC_TEST(srpc_ds_async_set_channel_config_result,
                     TSDS_SetChannelConfigResult,
                     SUPLA_DS_CALL_SET_CHANNEL_CONFIG_RESULT, 26,
                     sds_set_channel_config_result);

SRPC_CALL_BASIC_TEST_WITH_SIZE_PARAM(srpc_sd_async_set_channel_config_request,
                                     TSDS_SetChannelConfig,
                                     SUPLA_SD_CALL_SET_CHANNEL_CONFIG, 31, 543,
                                     sds_set_channel_config_request,
                                     SUPLA_CHANNEL_CONFIG_MAXSIZE, Config,
                                     ConfigSize);

SRPC_CALL_BASIC_TEST(srpc_sd_async_set_channel_config_result,
                     TSDS_SetChannelConfigResult,
                     SUPLA_SD_CALL_SET_CHANNEL_CONFIG_RESULT, 26,
                     sds_set_channel_config_result);

SRPC_CALL_BASIC_TEST_WITH_SIZE_PARAM(srpc_cs_async_set_channel_config_request,
                                     TSCS_ChannelConfig,
                                     SUPLA_CS_CALL_SET_CHANNEL_CONFIG, 34, 546,
                                     scs_channel_config,
                                     SUPLA_CHANNEL_CONFIG_MAXSIZE, Config,
                                     ConfigSize);

SRPC_CALL_BASIC_TEST(srpc_sd_async_channel_config_finished,
                     TSD_ChannelConfigFinished,
                     SUPLA_SD_CALL_CHANNEL_CONFIG_FINISHED, 24,
                     sd_channel_config_finished);

//---------------------------------------------------------
// SET DEVICE CONFIG
//---------------------------------------------------------

SRPC_CALL_BASIC_TEST_WITH_SIZE_PARAM(srpc_ds_async_set_device_config_request,
                                     TSDS_SetDeviceConfig,
                                     SUPLA_DS_CALL_SET_DEVICE_CONFIG, 50, 562,
                                     sds_set_channel_config_request,
                                     SUPLA_DEVICE_CONFIG_MAXSIZE, Config,
                                     ConfigSize);

SRPC_CALL_BASIC_TEST(srpc_ds_async_set_device_config_result,
                     TSDS_SetDeviceConfigResult,
                     SUPLA_DS_CALL_SET_DEVICE_CONFIG_RESULT, 33,
                     sds_set_device_config_result);

SRPC_CALL_BASIC_TEST_WITH_SIZE_PARAM(srpc_sd_async_set_device_config_request,
                                     TSDS_SetDeviceConfig,
                                     SUPLA_SD_CALL_SET_DEVICE_CONFIG, 50, 562,
                                     sds_set_device_config_request,
                                     SUPLA_DEVICE_CONFIG_MAXSIZE, Config,
                                     ConfigSize);

SRPC_CALL_BASIC_TEST(srpc_sd_async_set_device_config_result,
                     TSDS_SetDeviceConfigResult,
                     SUPLA_SD_CALL_SET_DEVICE_CONFIG_RESULT, 33,
                     sds_set_device_config_result);

//---------------------------------------------------------
// GET DEVICE CONFIG
//---------------------------------------------------------

SRPC_CALL_BASIC_TEST(srpc_cs_async_get_device_config_request,
                     TCS_GetDeviceConfigRequest,
                     SUPLA_CS_CALL_GET_DEVICE_CONFIG, 43,
                     cs_get_device_config_request);

SRPC_CALL_BASIC_TEST_WITH_SIZE_PARAM(
    srpc_sc_async_device_config_update_or_result,
    TSC_DeviceConfigUpdateOrResult,
    SUPLA_SC_CALL_DEVICE_CONFIG_UPDATE_OR_RESULT, 55, 567,
    sc_device_config_update_or_result, SUPLA_DEVICE_CONFIG_MAXSIZE,
    Config.Config, Config.ConfigSize);

//---------------------------------------------------------
// ACTION TRIGGER
//---------------------------------------------------------

SRPC_CALL_BASIC_TEST(srpc_ds_async_action_trigger, TDS_ActionTrigger,
                     SUPLA_DS_CALL_ACTIONTRIGGER, 38, ds_action_trigger);

//---------------------------------------------------------
// PUSH NOTIFICATIONS
//---------------------------------------------------------

TEST_F(SrpcTest, srpc_ds_async_send_push_notification_with_over_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);
  DECLARE_WITH_RANDOM(TDS_PushNotification, param);
  param.TitleSize = SUPLA_PN_TITLE_MAXSIZE + 1;
  param.BodySize = SUPLA_PN_BODY_MAXSIZE;
  ASSERT_EQ(srpc_ds_async_send_push_notification(srpc, &param), 0);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, srpc_ds_async_send_push_notification_with_minimum_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);
  DECLARE_WITH_RANDOM(TDS_PushNotification, param);
  param.TitleSize = 0;
  param.BodySize = 0;
  ASSERT_GT(srpc_ds_async_send_push_notification(srpc, &param), 0);
  SendAndReceive(SUPLA_DS_CALL_SEND_PUSH_NOTIFICATION, 65);
  ASSERT_FALSE(cr_rd.data.ds_push_notification == NULL);
  ASSERT_EQ(0,
            memcmp(cr_rd.data.ds_push_notification, &param,
                   sizeof(TDS_PushNotification) - sizeof(param.TitleAndBody)));
  free(cr_rd.data.ds_push_notification);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, srpc_ds_async_send_push_notification_with_full_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);
  DECLARE_WITH_RANDOM(TDS_PushNotification, param);
  param.TitleSize = SUPLA_PN_TITLE_MAXSIZE;
  param.BodySize = SUPLA_PN_BODY_MAXSIZE;
  ASSERT_GT(srpc_ds_async_send_push_notification(srpc, &param), 0);
  SendAndReceive(SUPLA_DS_CALL_SEND_PUSH_NOTIFICATION, 422);
  ASSERT_FALSE(cr_rd.data.ds_push_notification == NULL);
  ASSERT_EQ(0, memcmp(cr_rd.data.ds_push_notification, &param,
                      sizeof(TDS_PushNotification)));
  free(cr_rd.data.ds_push_notification);
  srpc_free(srpc);
  srpc = NULL;
}

SRPC_CALL_BASIC_TEST(srpc_ds_async_register_push_notification,
                     TDS_RegisterPushNotification,
                     SUPLA_DS_CALL_REGISTER_PUSH_NOTIFICATION, 34,
                     ds_register_push_notification);

SRPC_CALL_BASIC_TEST_WITH_SIZE_PARAM(srpc_cs_async_register_pn_client_token,
                                     TCS_RegisterPnClientToken,
                                     SUPLA_CS_CALL_REGISTER_PN_CLIENT_TOKEN,
                                     477, 733, cs_register_pn_client_token,
                                     SUPLA_PN_CLIENT_TOKEN_MAXSIZE, Token.Token,
                                     Token.TokenSize);

SRPC_CALL_BASIC_TEST(srpc_sc_async_register_pn_client_token_result,
                     TSC_RegisterPnClientTokenResult,
                     SUPLA_SC_CALL_REGISTER_PN_CLIENT_TOKEN_RESULT, 27,
                     sc_register_pn_client_token_result);

//---------------------------------------------------------
// TIMER
//---------------------------------------------------------

SRPC_CALL_BASIC_TEST(srpc_cs_async_timer_arm, TCS_TimerArmRequest,
                     SUPLA_CS_CALL_TIMER_ARM, 32, cs_timer_arm_request);

//---------------------------------------------------------
// SCENE PACK UPDATE
//---------------------------------------------------------

TEST_F(SrpcTest, call_scene_pack_update_with_over_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaScenePack, pack);

  pack.count = SUPLA_SCENE_PACK_MAXCOUNT + 1;

  ASSERT_EQ(srpc_sc_async_scene_pack_update(srpc, &pack), 0);

  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_scene_pack_update_with_zero_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaScenePack, pack);

  pack.count = 0;

  ASSERT_EQ(srpc_sc_async_scene_pack_update(srpc, &pack), 0);

  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_scene_pack_update_with_caption_over_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaScenePack, pack);

  pack.count = SUPLA_SCENE_PACK_MAXCOUNT;

  pack.items[0].CaptionSize = SUPLA_SCENE_CAPTION_MAXSIZE + 1;

  for (int a = 1; a < SUPLA_SCENE_PACK_MAXCOUNT; a++) {
    pack.items[a].CaptionSize = SUPLA_SCENE_CAPTION_MAXSIZE;
  }

  ASSERT_GT(srpc_sc_async_scene_pack_update(srpc, &pack), 0);
  SendAndReceive(SUPLA_SC_CALL_SCENE_PACK_UPDATE, 8011);

  ASSERT_FALSE(cr_rd.data.sc_scene_pack == NULL);
  ASSERT_EQ(cr_rd.data.sc_scene_pack->count, SUPLA_SCENE_PACK_MAXCOUNT - 1);
  ASSERT_EQ(cr_rd.data.sc_scene_pack->total_left, pack.total_left);

  for (int a = 0; a < SUPLA_SCENE_PACK_MAXCOUNT - 1; a++) {
    ASSERT_EQ(memcmp(&cr_rd.data.sc_scene_pack->items[a], &pack.items[a + 1],
                     sizeof(TSC_SuplaScene) - SUPLA_SCENE_CAPTION_MAXSIZE +
                         pack.items[a + 1].CaptionSize),
              0);
  }

  free(cr_rd.data.sc_scene_pack);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_scene_pack_update_with_full_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaScenePack, pack);

  pack.count = SUPLA_SCENE_PACK_MAXCOUNT;

  for (int a = 0; a < SUPLA_SCENE_PACK_MAXCOUNT; a++) {
    pack.items[a].CaptionSize = SUPLA_SCENE_CAPTION_MAXSIZE;
  }

  ASSERT_GT(srpc_sc_async_scene_pack_update(srpc, &pack), 0);
  SendAndReceive(SUPLA_SC_CALL_SCENE_PACK_UPDATE, 8431);

  ASSERT_FALSE(cr_rd.data.sc_scene_pack == NULL);

  ASSERT_EQ(
      0, memcmp(cr_rd.data.sc_scene_pack, &pack, sizeof(TSC_SuplaScenePack)));

  free(cr_rd.data.sc_scene_pack);
  srpc_free(srpc);
  srpc = NULL;
}

//---------------------------------------------------------
// SCENE STATUS PACK UPDATE
//---------------------------------------------------------

TEST_F(SrpcTest, call_scene_state_pack_update_with_over_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaSceneStatePack, pack);

  pack.count = SUPLA_SCENE_STATE_PACK_MAXCOUNT + 1;

  ASSERT_EQ(srpc_sc_async_scene_state_pack_update(srpc, &pack), 0);

  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_scene_state_pack_update_with_zero_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaSceneStatePack, pack);

  pack.count = 0;

  ASSERT_EQ(srpc_sc_async_scene_state_pack_update(srpc, &pack), 0);

  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_scene_state_pack_update_with_caption_over_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaSceneStatePack, pack);

  pack.count = SUPLA_SCENE_STATE_PACK_MAXCOUNT;

  pack.items[0].InitiatorNameSize = SUPLA_INITIATOR_NAME_MAXSIZE + 1;

  for (int a = 1; a < SUPLA_SCENE_STATE_PACK_MAXCOUNT; a++) {
    pack.items[a].InitiatorNameSize = SUPLA_INITIATOR_NAME_MAXSIZE;
  }

  ASSERT_GT(srpc_sc_async_scene_state_pack_update(srpc, &pack), 0);
  SendAndReceive(SUPLA_SC_CALL_SCENE_STATE_PACK_UPDATE, 4211);

  ASSERT_FALSE(cr_rd.data.sc_scene_state_pack == NULL);
  ASSERT_EQ(cr_rd.data.sc_scene_state_pack->count,
            SUPLA_SCENE_STATE_PACK_MAXCOUNT - 1);
  ASSERT_EQ(cr_rd.data.sc_scene_state_pack->total_left, pack.total_left);

  for (int a = 0; a < SUPLA_SCENE_STATE_PACK_MAXCOUNT - 1; a++) {
    ASSERT_EQ(
        memcmp(&cr_rd.data.sc_scene_state_pack->items[a], &pack.items[a + 1],
               sizeof(TSC_SuplaSceneState) - SUPLA_INITIATOR_NAME_MAXSIZE +
                   pack.items[a + 1].InitiatorNameSize),
        0);
  }

  free(cr_rd.data.sc_scene_state_pack);
  srpc_free(srpc);
  srpc = NULL;
}

TEST_F(SrpcTest, call_scene_state_pack_update_with_full_size) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_FALSE(srpc == NULL);

  DECLARE_WITH_RANDOM(TSC_SuplaSceneStatePack, pack);

  pack.count = SUPLA_SCENE_STATE_PACK_MAXCOUNT;

  for (int a = 0; a < SUPLA_SCENE_STATE_PACK_MAXCOUNT; a++) {
    pack.items[a].InitiatorNameSize = SUPLA_INITIATOR_NAME_MAXSIZE;
  }

  ASSERT_GT(srpc_sc_async_scene_state_pack_update(srpc, &pack), 0);
  SendAndReceive(SUPLA_SC_CALL_SCENE_STATE_PACK_UPDATE, 4431);

  ASSERT_FALSE(cr_rd.data.sc_scene_state_pack == NULL);

  ASSERT_EQ(0, memcmp(cr_rd.data.sc_scene_state_pack, &pack,
                      sizeof(TSC_SuplaSceneStatePack)));

  free(cr_rd.data.sc_scene_state_pack);
  srpc_free(srpc);
  srpc = NULL;
}

//---------------------------------------------------------
// EXECUTE ACTION
//---------------------------------------------------------

SRPC_CALL_BASIC_TEST_WITH_SIZE_PARAM(srpc_cs_async_execute_action, TCS_Action,
                                     SUPLA_CS_CALL_EXECUTE_ACTION, 34, 534,
                                     cs_action, SUPLA_ACTION_PARAM_MAXSIZE,
                                     Param, ParamSize);

//---------------------------------------------------------
// EXECUTE ACTION WITH AUTHORIZATION
//---------------------------------------------------------

SRPC_CALL_BASIC_TEST_WITH_SIZE_PARAM(srpc_cs_async_execute_action_with_auth,
                                     TCS_ActionWithAuth,
                                     SUPLA_CS_CALL_EXECUTE_ACTION_WITH_AUTH,
                                     424, 924, cs_action_with_auth,
                                     SUPLA_ACTION_PARAM_MAXSIZE, Action.Param,
                                     Action.ParamSize);

//---------------------------------------------------------
// ACTION EXECUTION RESULT
//---------------------------------------------------------

SRPC_CALL_BASIC_TEST(srpc_sc_async_action_execution_result,
                     TSC_ActionExecutionResult,
                     SUPLA_SC_CALL_ACTION_EXECUTION_RESULT, 36,
                     sc_action_execution_result);

//---------------------------------------------------------
// GET CHANNEL VALUE WITH AUTHORIZATION
//---------------------------------------------------------

SRPC_CALL_BASIC_TEST(srpc_cs_async_get_channel_value_with_auth,
                     TCS_GetChannelValueWithAuth,
                     SUPLA_CS_CALL_GET_CHANNEL_VALUE_WITH_AUTH, 417,
                     cs_get_value_with_auth);

//---------------------------------------------------------
// GET CHANNEL VALUE RESULT
//---------------------------------------------------------

SRPC_CALL_BASIC_TEST_WITH_SIZE_PARAM(srpc_sc_async_get_channel_value_result,
                                     TSC_GetChannelValueResult,
                                     SUPLA_SC_CALL_GET_CHANNEL_VALUE_RESULT, 54,
                                     1078, sc_get_value_result,
                                     SUPLA_CHANNELEXTENDEDVALUE_SIZE,
                                     ExtendedValue.value, ExtendedValue.size);

//---------------------------------------------------------
// SET SUBDEVICE DETAILS
//---------------------------------------------------------

#if SUPLA_PROTO_VERSION >= 25
SRPC_CALL_BASIC_TEST(srpc_ds_async_set_subdevice_details, TDS_SubdeviceDetails,
                     SUPLA_DS_CALL_SET_SUBDEVICE_DETAILS, 348,
                     ds_subdevice_details);

#endif /*SUPLA_PROTO_VERSION >= 25*/

// SupLAN public v1: exercise the real SRPC encoder, transport and decoder.
#if defined(__SUPLA_SERVER) && defined(SRPC_WITH_PACKET_LOG_HOOKS)
TEST_F(SrpcTest, SupLanSourceCredentialNeverReachesPacketLogHooks) {
  data_read_result = -1;
  srpc = srpcInit();
  TDS_SuplaSetSuplanSourceAssociationResult q = {};
  q.PeerKeySize = SUPLA_SUPLAN_PEER_KEY_SIZE;
  memset(q.PeerKey, 0xA5, sizeof(q.PeerKey));
  ASSERT_GT(srpc_ds_async_set_suplan_source_association_result(srpc, &q), 0);
  SendAndReceive(SUPLA_DS_CALL_SET_SUPLAN_SOURCE_ASSOCIATION_RESULT,
                 sizeof(q) + offsetof(TSuplaDataPacket, data) + SUPLA_TAG_SIZE);
  EXPECT_EQ(0, packet_log_calls);
  ASSERT_NE(nullptr, cr_rd.data.ds_set_suplan_source_association_result);
  auto reply = cr_rd.data.ds_set_suplan_source_association_result;
  EXPECT_EQ(0, memcmp(q.PeerKey, reply->PeerKey, sizeof(q.PeerKey)));
  srpc_rd_free(&cr_rd);
}
TEST_F(SrpcTest, SupLanDestinationCredentialNeverReachesPacketLogHooks) {
  data_read_result = -1;
  srpc = srpcInit();
  TSDS_SuplaSetSuplanDestinationAssociation q = {};
  q.PeerKeySize = SUPLA_SUPLAN_PEER_KEY_SIZE;
  memset(q.PeerKey, 0xA5, sizeof(q.PeerKey));
  ASSERT_GT(srpc_sd_async_set_suplan_destination_association(srpc, &q), 0);
  const auto payload_size =
      offsetof(TSDS_SuplaSetSuplanDestinationAssociation, Resources);
  SendAndReceive(SUPLA_SD_CALL_SET_SUPLAN_DESTINATION_ASSOCIATION,
                 payload_size + offsetof(TSuplaDataPacket, data) +
                     SUPLA_TAG_SIZE);
  EXPECT_EQ(0, packet_log_calls);
  ASSERT_NE(nullptr, cr_rd.data.sd_set_suplan_destination_association);
  EXPECT_EQ(0, memcmp(q.PeerKey,
                     cr_rd.data.sd_set_suplan_destination_association->PeerKey,
                     sizeof(q.PeerKey)));
  srpc_rd_free(&cr_rd);
}
TEST_F(SrpcTest, NonsecretPacketLogHooksRemainEnabled) {
  data_read_result = -1;
  srpc = srpcInit();
  ASSERT_GT(srpc_dcs_async_getversion(srpc), 0);
  SendAndReceive(SUPLA_DCS_CALL_GETVERSION,
                 offsetof(TSuplaDataPacket, data) + SUPLA_TAG_SIZE);
  EXPECT_EQ(2, packet_log_calls);
}
#endif
void SrpcTest::ReceiveSuplanMalformed(unsigned int call_id, void *data,
                                      int size) {
  srpc = srpcInit();
  ASSERT_NE(nullptr, srpc);
  // Build a complete wire frame to bypass the typed senders' validation.
  const size_t header = offsetof(TSuplaDataPacket, data);
  data_read_result = header + size + SUPLA_TAG_SIZE;
  data_read = static_cast<char *>(calloc(1, data_read_result));
  ASSERT_NE(nullptr, data_read);
  TSuplaDataPacket *packet = reinterpret_cast<TSuplaDataPacket *>(data_read);
  memcpy(packet->tag, sproto_tag, SUPLA_TAG_SIZE);
  packet->version = SUPLA_PROTO_VERSION;
  packet->rr_id = 1;
  packet->call_id = call_id;
  packet->data_size = size;
  memcpy(data_read + header, data, size);
  memcpy(data_read + header + size, sproto_tag, SUPLA_TAG_SIZE);
  if (size > SUPLA_MAX_DATA_SIZE) {
    EXPECT_EQ(SUPLA_RESULT_FALSE, srpc_iterate(srpc));
    EXPECT_EQ(SRPC_ITERATE_REASON_PROTOCOL_ERROR,
              srpc_get_last_iterate_reason(srpc));
  } else {
    ASSERT_EQ(SUPLA_RESULT_TRUE, srpc_iterate(srpc));
    EXPECT_EQ(call_id, cr_call_id);
    EXPECT_EQ(SUPLA_RESULT_DATA_ERROR, srpc_getdata(srpc, &cr_rd, cr_rr_id));
    EXPECT_EQ(nullptr, cr_rd.data.dcs_ping);
  }
  srpc_free(srpc);
  srpc = nullptr;
  free(data_read);
  data_read = nullptr;
}

#define SUPLAN_VARIABLE_ROUND_TRIP(FUNCTION, TYPE, CALL, MEMBER, COUNT, ARRAY, \
                                   USED, SUFFIX)                               \
  TEST_F(SrpcTest, FUNCTION##_##SUFFIX) {                                      \
    data_read_result = -1;                                                     \
    srpc = srpcInit();                                                         \
    ASSERT_NE(nullptr, srpc);                                                  \
    TYPE param;                                                                \
    memset(&param, 0xA5, sizeof(param));                                       \
    param.COUNT = USED;                                                        \
    const size_t size =                                                        \
        offsetof(TYPE, ARRAY) + param.COUNT * sizeof(param.ARRAY[0]);          \
    ASSERT_GT(FUNCTION(srpc, &param), 0);                                      \
    SendAndReceive(CALL, 23 + size);                                           \
    ASSERT_NE(nullptr, cr_rd.data.MEMBER);                                     \
    EXPECT_EQ(0, memcmp(cr_rd.data.MEMBER, &param, size));                     \
    const unsigned char *decoded =                                             \
        reinterpret_cast<const unsigned char *>(cr_rd.data.MEMBER);            \
    for (size_t i = size; i < sizeof(TYPE); ++i) {                             \
      EXPECT_EQ(0, decoded[i]);                                                \
    }                                                                          \
    srpc_rd_free(&cr_rd);                                                      \
  }

#define SUPLAN_VARIABLE_TESTS(FUNCTION, TYPE, CALL, MEMBER, COUNT, ARRAY, MAX) \
  SUPLAN_VARIABLE_ROUND_TRIP(FUNCTION, TYPE, CALL, MEMBER, COUNT, ARRAY, 0,    \
                             empty)                                            \
  SUPLAN_VARIABLE_ROUND_TRIP(FUNCTION, TYPE, CALL, MEMBER, COUNT, ARRAY, 1,    \
                             one)                                              \
  SUPLAN_VARIABLE_ROUND_TRIP(FUNCTION, TYPE, CALL, MEMBER, COUNT, ARRAY, MAX,  \
                             max)                                              \
  TEST_F(SrpcTest, FUNCTION##_invalid_send) {                                  \
    srpc = srpcInit();                                                         \
    TYPE param = {};                                                           \
    EXPECT_EQ(0, FUNCTION(srpc, nullptr));                                     \
    param.COUNT = MAX + 1;                                                     \
    EXPECT_EQ(0, FUNCTION(srpc, &param));                                      \
    param.COUNT = 0;                                                           \
    srpc_set_proto_version(srpc, 29);                                          \
    EXPECT_EQ(SUPLA_RESULT_FALSE, FUNCTION(srpc, &param));                     \
  }                                                                            \
  TEST_F(SrpcTest, FUNCTION##_malformed_receive) {                             \
    TYPE param = {};                                                           \
    const int prefix = offsetof(TYPE, ARRAY);                                  \
    for (int size = 0; size < prefix; ++size) {                                \
      SCOPED_TRACE(size);                                                      \
      ReceiveSuplanMalformed(CALL, &param, size);                              \
    }                                                                          \
    param.COUNT = MAX + 1;                                                     \
    ReceiveSuplanMalformed(CALL, &param, sizeof(param));                       \
    param.COUNT = 1;                                                           \
    ReceiveSuplanMalformed(CALL, &param, prefix);                              \
    ReceiveSuplanMalformed(CALL, &param, prefix + sizeof(param.ARRAY[0]) - 1); \
    ReceiveSuplanMalformed(CALL, &param, prefix + sizeof(param.ARRAY[0]) + 1); \
    param.COUNT = 0;                                                           \
    ReceiveSuplanMalformed(CALL, &param, prefix + 1);                          \
    param.COUNT = MAX;                                                         \
    unsigned char oversized[sizeof(TYPE) + 1] = {};                            \
    memcpy(oversized, &param, sizeof(param));                                  \
    ReceiveSuplanMalformed(CALL, oversized, sizeof(oversized));                \
  }

SUPLAN_VARIABLE_TESTS(srpc_sd_async_suplan_device_identities,
                      TSD_SuplaDeviceIdentities,
                      SUPLA_SD_CALL_SUPLAN_DEVICE_IDENTITIES,
                      sd_suplan_device_identities, ChannelCount, ChannelId,
                      SUPLA_CHANNELMAXCOUNT)

SRPC_CALL_BASIC_TEST(srpc_ds_async_suplan_device_identities_result,
                     TDS_SuplaDeviceIdentitiesResult,
                     SUPLA_DS_CALL_SUPLAN_DEVICE_IDENTITIES_RESULT, 28,
                     ds_suplan_device_identities_result)

TEST_F(SrpcTest,
       srpc_ds_async_suplan_device_identities_result_malformed_receive) {
  TDS_SuplaDeviceIdentitiesResult param = {};
  for (size_t size = 0; size < sizeof(param); ++size) {
    SCOPED_TRACE(size);
    ReceiveSuplanMalformed(SUPLA_DS_CALL_SUPLAN_DEVICE_IDENTITIES_RESULT,
                           &param, size);
  }
  unsigned char oversized[sizeof(param) + 1] = {};
  ReceiveSuplanMalformed(SUPLA_DS_CALL_SUPLAN_DEVICE_IDENTITIES_RESULT,
                         oversized, sizeof(oversized));
}

TEST_F(SrpcTest, srpc_ds_async_suplan_device_identities_result_invalid_send) {
  srpc = srpcInit();
  TDS_SuplaDeviceIdentitiesResult param = {};
  EXPECT_EQ(0, srpc_ds_async_suplan_device_identities_result(srpc, nullptr));
  srpc_set_proto_version(srpc, 29);
  EXPECT_EQ(SUPLA_RESULT_FALSE,
            srpc_ds_async_suplan_device_identities_result(srpc, &param));
}

SUPLAN_VARIABLE_TESTS(srpc_sd_async_set_suplan_source_association,
                      TSDS_SuplaSetSuplanSourceAssociation,
                      SUPLA_SD_CALL_SET_SUPLAN_SOURCE_ASSOCIATION,
                      sd_set_suplan_source_association, AclEntryCount, Acl,
                      SUPLA_SUPLAN_MAX_ACL_ENTRIES)

SRPC_CALL_BASIC_TEST(srpc_ds_async_set_suplan_source_association_result,
                     TDS_SuplaSetSuplanSourceAssociationResult,
                     SUPLA_DS_CALL_SET_SUPLAN_SOURCE_ASSOCIATION_RESULT, 88,
                     ds_set_suplan_source_association_result)

TEST_F(SrpcTest,
       srpc_ds_async_set_suplan_source_association_result_malformed_receive) {
  TDS_SuplaSetSuplanSourceAssociationResult param = {};
  for (size_t size = 0; size < sizeof(param); ++size) {
    SCOPED_TRACE(size);
    ReceiveSuplanMalformed(SUPLA_DS_CALL_SET_SUPLAN_SOURCE_ASSOCIATION_RESULT,
                           &param, size);
  }
  unsigned char oversized[sizeof(param) + 1] = {};
  ReceiveSuplanMalformed(SUPLA_DS_CALL_SET_SUPLAN_SOURCE_ASSOCIATION_RESULT,
                         oversized, sizeof(oversized));
}

TEST_F(SrpcTest,
       srpc_ds_async_set_suplan_source_association_result_invalid_send) {
  srpc = srpcInit();
  TDS_SuplaSetSuplanSourceAssociationResult param = {};
  EXPECT_EQ(0,
            srpc_ds_async_set_suplan_source_association_result(srpc, nullptr));
  srpc_set_proto_version(srpc, 29);
  EXPECT_EQ(SUPLA_RESULT_FALSE,
            srpc_ds_async_set_suplan_source_association_result(srpc, &param));
}

SUPLAN_VARIABLE_TESTS(srpc_sd_async_set_suplan_destination_association,
                      TSDS_SuplaSetSuplanDestinationAssociation,
                      SUPLA_SD_CALL_SET_SUPLAN_DESTINATION_ASSOCIATION,
                      sd_set_suplan_destination_association, ResourceCount,
                      Resources, SUPLA_SUPLAN_MAX_ACL_ENTRIES)

SRPC_CALL_BASIC_TEST(srpc_ds_async_set_suplan_destination_association_result,
                     TDS_SuplaSetSuplanDestinationAssociationResult,
                     SUPLA_DS_CALL_SET_SUPLAN_DESTINATION_ASSOCIATION_RESULT,
                     55, ds_set_suplan_destination_association_result)

TEST_F(
    SrpcTest,
    srpc_ds_async_set_suplan_destination_association_result_malformed_receive) {
  TDS_SuplaSetSuplanDestinationAssociationResult param = {};
  for (size_t size = 0; size < sizeof(param); ++size) {
    SCOPED_TRACE(size);
    ReceiveSuplanMalformed(
        SUPLA_DS_CALL_SET_SUPLAN_DESTINATION_ASSOCIATION_RESULT, &param, size);
  }
  unsigned char oversized[sizeof(param) + 1] = {};
  ReceiveSuplanMalformed(
      SUPLA_DS_CALL_SET_SUPLAN_DESTINATION_ASSOCIATION_RESULT, oversized,
      sizeof(oversized));
}

TEST_F(SrpcTest,
       srpc_ds_async_set_suplan_destination_association_result_invalid_send) {
  srpc = srpcInit();
  TDS_SuplaSetSuplanDestinationAssociationResult param = {};
  EXPECT_EQ(0, srpc_ds_async_set_suplan_destination_association_result(
                   srpc, nullptr));
  srpc_set_proto_version(srpc, 29);
  EXPECT_EQ(
      SUPLA_RESULT_FALSE,
      srpc_ds_async_set_suplan_destination_association_result(srpc, &param));
}

SRPC_CALL_BASIC_TEST(srpc_ds_async_ensure_suplan_resource_access,
                     TDS_SuplaEnsureResourceAccess,
                     SUPLA_DS_CALL_ENSURE_SUPLAN_RESOURCE_ACCESS, 31,
                     ds_ensure_suplan_resource_access)

TEST_F(SrpcTest, srpc_ds_async_ensure_suplan_resource_access_reconcile_only) {
  data_read_result = -1;
  srpc = srpcInit();
  TDS_SuplaEnsureResourceAccess param = {};
  param.Resource.ResourceType = SUPLA_SUPLAN_RESOURCE_TYPE_CHANNEL;
  param.Resource.ResourceId = 0x04030201;
  param.Permissions = SUPLA_SUPLAN_PERMISSION_READ;
  param.DeliveryMode = SUPLA_RESOURCE_DELIVERY_SUPLAN_PEER;
  param.Flags = 0;
  const unsigned char expected[8] = {1, 1, 2, 3, 4, 1, 1, 0};
  ASSERT_EQ(0, memcmp(&param, expected, sizeof(expected)));
  ASSERT_GT(srpc_ds_async_ensure_suplan_resource_access(srpc, &param), 0);
  SendAndReceive(SUPLA_DS_CALL_ENSURE_SUPLAN_RESOURCE_ACCESS, 31);
  ASSERT_NE(nullptr, cr_rd.data.ds_ensure_suplan_resource_access);
  EXPECT_EQ(0,
            memcmp(cr_rd.data.ds_ensure_suplan_resource_access, expected,
                   sizeof(expected)));
  srpc_rd_free(&cr_rd);
}

TEST_F(SrpcTest, srpc_ds_async_ensure_suplan_resource_access_allow_approval) {
  data_read_result = -1;
  srpc = srpcInit();
  TDS_SuplaEnsureResourceAccess param = {};
  param.Resource.ResourceType = SUPLA_SUPLAN_RESOURCE_TYPE_CHANNEL;
  param.Resource.ResourceId = 0x04030201;
  param.Permissions = SUPLA_SUPLAN_PERMISSION_READ;
  param.DeliveryMode = SUPLA_RESOURCE_DELIVERY_SUPLAN_PEER;
  param.Flags = SUPLA_SUPLAN_ENSURE_ACCESS_FLAG_ALLOW_APPROVAL;
  const unsigned char expected[8] = {1, 1, 2, 3, 4, 1, 1, 1};
  ASSERT_EQ(0, memcmp(&param, expected, sizeof(expected)));
  ASSERT_GT(srpc_ds_async_ensure_suplan_resource_access(srpc, &param), 0);
  SendAndReceive(SUPLA_DS_CALL_ENSURE_SUPLAN_RESOURCE_ACCESS, 31);
  ASSERT_NE(nullptr, cr_rd.data.ds_ensure_suplan_resource_access);
  EXPECT_EQ(0,
            memcmp(cr_rd.data.ds_ensure_suplan_resource_access, expected,
                   sizeof(expected)));
  srpc_rd_free(&cr_rd);
}

TEST_F(SrpcTest,
       srpc_ds_async_ensure_suplan_resource_access_malformed_receive) {
  TDS_SuplaEnsureResourceAccess param = {};
  for (size_t size = 0; size < sizeof(param); ++size) {
    SCOPED_TRACE(size);
    ReceiveSuplanMalformed(SUPLA_DS_CALL_ENSURE_SUPLAN_RESOURCE_ACCESS, &param,
                           size);
  }
  unsigned char oversized[sizeof(param) + 1] = {};
  ReceiveSuplanMalformed(SUPLA_DS_CALL_ENSURE_SUPLAN_RESOURCE_ACCESS, oversized,
                         sizeof(oversized));
}

TEST_F(SrpcTest, srpc_ds_async_ensure_suplan_resource_access_invalid_send) {
  srpc = srpcInit();
  TDS_SuplaEnsureResourceAccess param = {};
  EXPECT_EQ(0, srpc_ds_async_ensure_suplan_resource_access(srpc, nullptr));
  srpc_set_proto_version(srpc, 29);
  EXPECT_EQ(SUPLA_RESULT_FALSE,
            srpc_ds_async_ensure_suplan_resource_access(srpc, &param));
}

SRPC_CALL_BASIC_TEST(srpc_sd_async_ensure_suplan_resource_access_result,
                     TSD_SuplaEnsureResourceAccessResult,
                     SUPLA_SD_CALL_ENSURE_SUPLAN_RESOURCE_ACCESS_RESULT, 26,
                     sd_ensure_suplan_resource_access_result)

TEST_F(SrpcTest,
       srpc_sd_async_ensure_suplan_resource_access_result_malformed_receive) {
  TSD_SuplaEnsureResourceAccessResult param = {};
  for (size_t size = 0; size < sizeof(param); ++size) {
    SCOPED_TRACE(size);
    ReceiveSuplanMalformed(SUPLA_SD_CALL_ENSURE_SUPLAN_RESOURCE_ACCESS_RESULT,
                           &param, size);
  }
  unsigned char oversized[sizeof(param) + 1] = {};
  ReceiveSuplanMalformed(SUPLA_SD_CALL_ENSURE_SUPLAN_RESOURCE_ACCESS_RESULT,
                         oversized, sizeof(oversized));
}

TEST_F(SrpcTest,
       srpc_sd_async_ensure_suplan_resource_access_result_invalid_send) {
  srpc = srpcInit();
  TSD_SuplaEnsureResourceAccessResult param = {};
  EXPECT_EQ(0,
            srpc_sd_async_ensure_suplan_resource_access_result(srpc, nullptr));
  srpc_set_proto_version(srpc, 29);
  EXPECT_EQ(SUPLA_RESULT_FALSE,
            srpc_sd_async_ensure_suplan_resource_access_result(srpc, &param));
}

SRPC_CALL_BASIC_TEST(srpc_ds_async_ensure_suplan_resource_share,
                     TDS_SuplaEnsureResourceShare,
                     SUPLA_DS_CALL_ENSURE_SUPLAN_RESOURCE_SHARE, 34,
                     ds_ensure_suplan_resource_share)

TEST_F(SrpcTest,
       srpc_ds_async_ensure_suplan_resource_share_malformed_receive) {
  TDS_SuplaEnsureResourceShare param = {};
  for (size_t size = 0; size < sizeof(param); ++size) {
    SCOPED_TRACE(size);
    ReceiveSuplanMalformed(SUPLA_DS_CALL_ENSURE_SUPLAN_RESOURCE_SHARE, &param,
                           size);
  }
  unsigned char oversized[sizeof(param) + 1] = {};
  ReceiveSuplanMalformed(SUPLA_DS_CALL_ENSURE_SUPLAN_RESOURCE_SHARE, oversized,
                         sizeof(oversized));
}

TEST_F(SrpcTest, srpc_ds_async_ensure_suplan_resource_share_invalid_send) {
  srpc = srpcInit();
  TDS_SuplaEnsureResourceShare param = {};
  EXPECT_EQ(0, srpc_ds_async_ensure_suplan_resource_share(srpc, nullptr));
  srpc_set_proto_version(srpc, 29);
  EXPECT_EQ(SUPLA_RESULT_FALSE,
            srpc_ds_async_ensure_suplan_resource_share(srpc, &param));
}

SRPC_CALL_BASIC_TEST(srpc_sd_async_ensure_suplan_resource_share_result,
                     TSD_SuplaEnsureResourceShareResult,
                     SUPLA_SD_CALL_ENSURE_SUPLAN_RESOURCE_SHARE_RESULT, 28,
                     sd_ensure_suplan_resource_share_result)

TEST_F(SrpcTest,
       srpc_sd_async_ensure_suplan_resource_share_result_malformed_receive) {
  TSD_SuplaEnsureResourceShareResult param = {};
  for (size_t size = 0; size < sizeof(param); ++size) {
    SCOPED_TRACE(size);
    ReceiveSuplanMalformed(SUPLA_SD_CALL_ENSURE_SUPLAN_RESOURCE_SHARE_RESULT,
                           &param, size);
  }
  unsigned char oversized[sizeof(param) + 1] = {};
  ReceiveSuplanMalformed(SUPLA_SD_CALL_ENSURE_SUPLAN_RESOURCE_SHARE_RESULT,
                         oversized, sizeof(oversized));
}

TEST_F(SrpcTest,
       srpc_sd_async_ensure_suplan_resource_share_result_invalid_send) {
  srpc = srpcInit();
  TSD_SuplaEnsureResourceShareResult param = {};
  EXPECT_EQ(0,
            srpc_sd_async_ensure_suplan_resource_share_result(srpc, nullptr));
  srpc_set_proto_version(srpc, 29);
  EXPECT_EQ(SUPLA_RESULT_FALSE,
            srpc_sd_async_ensure_suplan_resource_share_result(srpc, &param));
}

TEST_F(SrpcTest, suplan_device_identities_negative_count) {
  TSD_SuplaDeviceIdentities param = {};
  param.ChannelCount = -1;
  ReceiveSuplanMalformed(SUPLA_SD_CALL_SUPLAN_DEVICE_IDENTITIES, &param,
                         offsetof(TSD_SuplaDeviceIdentities, ChannelId));
  srpc = srpcInit();
  EXPECT_EQ(0, srpc_sd_async_suplan_device_identities(srpc, &param));
}

TEST_F(SrpcTest, suplan_call_ids_and_versions) {
  srpc = srpcInit();
  const vector<int> calls = {
      SUPLA_SD_CALL_SUPLAN_DEVICE_IDENTITIES,
      SUPLA_DS_CALL_SUPLAN_DEVICE_IDENTITIES_RESULT,
      SUPLA_SD_CALL_SET_SUPLAN_SOURCE_ASSOCIATION,
      SUPLA_DS_CALL_SET_SUPLAN_SOURCE_ASSOCIATION_RESULT,
      SUPLA_SD_CALL_SET_SUPLAN_DESTINATION_ASSOCIATION,
      SUPLA_DS_CALL_SET_SUPLAN_DESTINATION_ASSOCIATION_RESULT,
      SUPLA_DS_CALL_ENSURE_SUPLAN_RESOURCE_ACCESS,
      SUPLA_SD_CALL_ENSURE_SUPLAN_RESOURCE_ACCESS_RESULT,
      SUPLA_DS_CALL_ENSURE_SUPLAN_RESOURCE_SHARE,
      SUPLA_SD_CALL_ENSURE_SUPLAN_RESOURCE_SHARE_RESULT,
      SUPLA_SD_CALL_REMOTE_CHANNEL_STATE};
  ASSERT_EQ(11U, calls.size());
  for (size_t i = 0; i < calls.size(); ++i) {
    EXPECT_EQ(1280 + 10 * i, static_cast<size_t>(calls[i]));
    EXPECT_EQ(30, srpc_call_min_version_required(srpc, calls[i]));
  }
  // Includes existing calls, so collisions with the old namespace fail too.
  vector<int> all_calls;
  for (int version = 1; version <= SUPLA_PROTO_VERSION; ++version) {
    const vector<int> ids = get_call_ids(version);
    all_calls.insert(all_calls.end(), ids.begin(), ids.end());
  }
  for (size_t i = 0; i < all_calls.size(); ++i) {
    for (size_t j = i + 1; j < all_calls.size(); ++j) {
      EXPECT_NE(all_calls[i], all_calls[j]);
    }
  }
}

TEST_F(SrpcTest, srpc_ds_async_ensure_suplan_resource_access_server_stream) {
  data_read_result = -1;
  srpc = srpcInit();
  TDS_SuplaEnsureResourceAccess param = {};
  param.Resource.ResourceType = SUPLA_SUPLAN_RESOURCE_TYPE_CHANNEL;
  param.Resource.ResourceId = 0x04030201;
  param.Permissions = SUPLA_SUPLAN_PERMISSION_READ;
  param.DeliveryMode = SUPLA_RESOURCE_DELIVERY_SERVER_STREAM;
  const unsigned char expected[8] = {1, 1, 2, 3, 4, 1, 2, 0};
  ASSERT_EQ(0, memcmp(&param, expected, sizeof(expected)));
  ASSERT_GT(srpc_ds_async_ensure_suplan_resource_access(srpc, &param), 0);
  SendAndReceive(SUPLA_DS_CALL_ENSURE_SUPLAN_RESOURCE_ACCESS, 31);
  ASSERT_NE(nullptr, cr_rd.data.ds_ensure_suplan_resource_access);
  EXPECT_EQ(0, memcmp(cr_rd.data.ds_ensure_suplan_resource_access,
                      expected, sizeof(expected)));
  srpc_rd_free(&cr_rd);
}

TEST_F(SrpcTest, srpc_sd_async_ensure_suplan_resource_access_result_delivery) {
  data_read_result = -1;
  srpc = srpcInit();
  TSD_SuplaEnsureResourceAccessResult param = {};
  param.Result = SUPLA_SUPLAN_RESULT_OK;
  param.AccessStatus = SUPLA_SUPLAN_ACCESS_STATUS_GRANTED;
  param.DeliveryMode = SUPLA_RESOURCE_DELIVERY_SERVER_STREAM;
  const unsigned char expected[3] = {0, 1, 2};
  ASSERT_EQ(0, memcmp(&param, expected, sizeof(expected)));
  ASSERT_GT(srpc_sd_async_ensure_suplan_resource_access_result(srpc, &param),
            0);
  SendAndReceive(SUPLA_SD_CALL_ENSURE_SUPLAN_RESOURCE_ACCESS_RESULT, 26);
  ASSERT_NE(nullptr, cr_rd.data.sd_ensure_suplan_resource_access_result);
  EXPECT_EQ(0, memcmp(cr_rd.data.sd_ensure_suplan_resource_access_result,
                      expected, sizeof(expected)));
  srpc_rd_free(&cr_rd);
}

SRPC_CALL_BASIC_TEST(srpc_sd_async_remote_channel_state,
                     TSD_SuplaRemoteChannelState,
                     SUPLA_SD_CALL_REMOTE_CHANNEL_STATE, 63,
                     sd_remote_channel_state)

TEST_F(SrpcTest, srpc_sd_async_remote_channel_state_fixed_wire) {
  data_read_result = -1;
  srpc = srpcInit();
  TSD_SuplaRemoteChannelState param = {};
  param.ChannelId = 0x04030201;
  param.Channel.Number = 0xFF;
  param.Channel.Type = 0x08070605;
  param.Channel.FuncList = 0x0C0B0A09;
  param.Channel.Default = 0x100F0E0D;
  param.Channel.Flags = 0x1817161514131211LL;
  param.Channel.Offline = SUPLA_CHANNEL_OFFLINE_FLAG_OFFLINE;
  param.Channel.ValueValidityTimeSec = 0x1C1B1A19;
  const unsigned char value[8] = {0x21, 0x22, 0x23, 0x24,
                                 0x25, 0x26, 0x27, 0x28};
  memcpy(param.Channel.value, value, sizeof(value));
  param.Channel.DefaultIcon = 0x29;
  param.Channel.SubDeviceId = 0x2A;
  // Distinct field bytes detect dropped metadata, padding and reordering.
  const unsigned char expected[40] = {
      1, 2, 3, 4, 0xFF, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16,
      17, 18, 19, 20, 21, 22, 23, 24, 1, 25, 26, 27, 28,
      0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A};
  ASSERT_EQ(0, memcmp(&param, expected, sizeof(expected)));
  ASSERT_GT(srpc_sd_async_remote_channel_state(srpc, &param), 0);
  SendAndReceive(SUPLA_SD_CALL_REMOTE_CHANNEL_STATE, 63);
  ASSERT_NE(nullptr, cr_rd.data.sd_remote_channel_state);
  EXPECT_EQ(0, memcmp(cr_rd.data.sd_remote_channel_state,
                      expected, sizeof(expected)));
  srpc_rd_free(&cr_rd);
}

TEST_F(SrpcTest, srpc_sd_async_remote_channel_state_malformed_receive) {
  TSD_SuplaRemoteChannelState param = {};
  for (size_t size = 0; size < sizeof(param); ++size) {
    SCOPED_TRACE(size);
    ReceiveSuplanMalformed(SUPLA_SD_CALL_REMOTE_CHANNEL_STATE, &param, size);
  }
  unsigned char oversized[sizeof(param) + 1] = {};
  ReceiveSuplanMalformed(SUPLA_SD_CALL_REMOTE_CHANNEL_STATE,
                         oversized, sizeof(oversized));
}

TEST_F(SrpcTest, srpc_sd_async_remote_channel_state_invalid_send) {
  srpc = srpcInit();
  TSD_SuplaRemoteChannelState param = {};
  EXPECT_EQ(0, srpc_sd_async_remote_channel_state(srpc, nullptr));
  srpc_set_proto_version(srpc, 29);
  EXPECT_EQ(SUPLA_RESULT_FALSE,
            srpc_sd_async_remote_channel_state(srpc, &param));
}

}  // namespace
