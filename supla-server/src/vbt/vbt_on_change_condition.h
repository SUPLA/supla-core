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

#ifndef ABSTRACT_VALUE_BASED_TRIGGER_CONDITION_H_
#define ABSTRACT_VALUE_BASED_TRIGGER_CONDITION_H_

#include <string>

#include "cJSON.h"
#include "proto.h"
#include "vbt/vbt_value.h"

enum _vbt_operator_e { op_unknown, op_eq, op_ne, op_le, op_lt, op_gt, op_ge };

class supla_vbt_on_change_condition {
 private:
  double value;
  std::string text_value;
  bool saved_old_text_available;
  _vbt_var_name_e var_name;
  _vbt_operator_e op;
  _vbt_operator_e resume_op;
  int duration_sec;
  double saved_old_value;
  std::string saved_old_text;
  struct timeval condition_met_at;
  double resume_value;
  bool paused;
  bool on_change;
  bool text_comparison;

  bool get_operator_and_value(cJSON *root, _vbt_operator_e *op, double *value,
                              std::string *text_value,
                              bool *text_comparison);

  bool is_condition_met(_vbt_operator_e op, double old_value, double new_value,
                        double expected);
  bool is_condition_met(_vbt_operator_e op, const std::string &old_value,
                        const std::string &new_value,
                        const std::string &expected, bool old_value_available);
  bool is_condition_met(double old_value, double new_value,
                        _supla_int64_t *milliseconds_left);
  bool is_condition_met(const std::string &old_value,
                        const std::string &new_value,
                        _supla_int64_t *milliseconds_left,
                        bool old_value_available);
  _supla_int64_t ms_left(const struct timeval &now);

 public:
  supla_vbt_on_change_condition(void);
  virtual ~supla_vbt_on_change_condition(void);

  void apply_json_config(cJSON *json);

  double get_value(void) const;
  _vbt_var_name_e get_var_name(void) const;
  _vbt_operator_e get_op(void) const;
  _vbt_operator_e get_resume_op(void) const;
  int get_duration_sec(void) const;
  double get_resume_value(void) const;
  bool is_paused(void) const;

  virtual bool is_condition_met(supla_vbt_value *old_value,
                                supla_vbt_value *new_value,
                                _supla_int64_t *milliseconds_left);
  virtual bool is_condition_met(supla_vbt_value *old_value,
                                supla_vbt_value *new_value);
  virtual bool is_condition_met(_supla_int64_t *milliseconds_left);

  bool operator==(const supla_vbt_on_change_condition &cnd) const;
};

#endif /* ABSTRACT_VALUE_BASED_TRIGGER_CONDITION_H_ */
