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

#include "channel_general_purpose_text_extended_value.h"

#include <string.h>

#include <string>

#include "log.h"
#include "proto.h"

using std::string;

namespace {

bool is_valid_utf8(const char *text, size_t size) {
  const auto is_continuation = [](unsigned char byte) {
    return (byte & 0xc0) == 0x80;
  };

  for (size_t i = 0; i < size;) {
    const unsigned char first = static_cast<unsigned char>(text[i]);
    if (first <= 0x7f) {
      ++i;
      continue;
    }

    const size_t remaining = size - i;
    if (first >= 0xc2 && first <= 0xdf) {
      if (remaining < 2 ||
          !is_continuation(static_cast<unsigned char>(text[i + 1]))) {
        return false;
      }
      i += 2;
      continue;
    }

    if (first >= 0xe0 && first <= 0xef) {
      if (remaining < 3) {
        return false;
      }
      const unsigned char second = static_cast<unsigned char>(text[i + 1]);
      const unsigned char third = static_cast<unsigned char>(text[i + 2]);
      if (!is_continuation(second) || !is_continuation(third) ||
          (first == 0xe0 && second < 0xa0) ||
          (first == 0xed && second > 0x9f)) {
        return false;
      }
      i += 3;
      continue;
    }

    if (first >= 0xf0 && first <= 0xf4) {
      if (remaining < 4) {
        return false;
      }
      const unsigned char second = static_cast<unsigned char>(text[i + 1]);
      const unsigned char third = static_cast<unsigned char>(text[i + 2]);
      const unsigned char fourth = static_cast<unsigned char>(text[i + 3]);
      if (!is_continuation(second) || !is_continuation(third) ||
          !is_continuation(fourth) || (first == 0xf0 && second < 0x90) ||
          (first == 0xf4 && second > 0x8f)) {
        return false;
      }
      i += 4;
      continue;
    }

    return false;
  }

  return true;
}

}  // namespace

supla_channel_general_purpose_text_extended_value::
    supla_channel_general_purpose_text_extended_value()
    : supla_abstract_channel_extended_value() {}

supla_channel_general_purpose_text_extended_value::
    supla_channel_general_purpose_text_extended_value(
        const TSuplaChannelExtendedValue *value)
    : supla_abstract_channel_extended_value(value) {}

supla_channel_general_purpose_text_extended_value::
    ~supla_channel_general_purpose_text_extended_value(void) {}

supla_abstract_channel_extended_value *
supla_channel_general_purpose_text_extended_value::copy(void) {  // NOLINT
  supla_channel_general_purpose_text_extended_value *result =
      new supla_channel_general_purpose_text_extended_value();
  result->set_raw_value(get_value_ptr());
  return result;
}

bool supla_channel_general_purpose_text_extended_value::get_vbt_text_value(
    _vbt_var_name_e var_name, std::string *value) {
  if (var_name != var_name_none || !value) {
    return false;
  }

  return get_text(value);
}

bool supla_channel_general_purpose_text_extended_value::supports_vbt_text_value(
    _vbt_var_name_e var_name) const {
  return var_name == var_name_none;
}

nlohmann::json
supla_channel_general_purpose_text_extended_value::get_template_data(void) {
  nlohmann::json result =
      supla_abstract_channel_extended_value::get_template_data();
  std::string text;
  if (get_text(&text)) {
    result["value"] = text;
  } else {
    result["value"] = nullptr;
  }
  return result;
}

bool supla_channel_general_purpose_text_extended_value::get_text(
    std::string *text) {
  if (!text) {
    return false;
  }

  TSuplaChannelExtendedValue ev = {};
  if (!get_raw_value(&ev)) {
    return false;
  }

  const size_t size = static_cast<size_t>(ev.size);
  const size_t max_size = SUPLA_GENERAL_PURPOSE_TEXT_PAYLOAD_HEADER_SIZE +
                          SUPLA_GENERAL_PURPOSE_TEXT_MAX_SIZE;
  if (ev.type != EV_TYPE_GENERAL_PURPOSE_TEXT ||
      size < SUPLA_GENERAL_PURPOSE_TEXT_PAYLOAD_HEADER_SIZE ||
      size > max_size) {
    supla_log(LOG_WARNING, "Invalid general purpose text payload size or type");
    return false;
  }

  if (ev.value[0] != 0) {
    supla_log(LOG_WARNING, "Unsupported general purpose text payload format");
    return false;
  }

  const char *payload =
      ev.value + SUPLA_GENERAL_PURPOSE_TEXT_PAYLOAD_HEADER_SIZE;
  const size_t text_size =
      size - SUPLA_GENERAL_PURPOSE_TEXT_PAYLOAD_HEADER_SIZE;
  if (memchr(payload, '\0', text_size) != nullptr ||
      !is_valid_utf8(payload, text_size)) {
    supla_log(LOG_WARNING, "Invalid general purpose text encoding");
    return false;
  }

  text->assign(payload, text_size);
  return true;
}

// static
bool supla_channel_general_purpose_text_extended_value::is_ev_type_supported(
    char type) {
  return type == EV_TYPE_GENERAL_PURPOSE_TEXT;
}
