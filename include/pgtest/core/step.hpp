// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <chrono>
#include <optional>
#include <string>
#include <variant>

namespace pgtest {

using milliseconds_t = std::chrono::milliseconds;

struct reset_action_t {
  std::string method;
};

struct send_action_t {
  std::string    transport;
  std::string    data;
  milliseconds_t timeout;
};

struct expect_action_t {
  std::string    transport;
  std::string    pattern;
  milliseconds_t timeout;
};

struct wait_action_t {
  milliseconds_t duration;
};

struct flash_action_t {
  std::string firmware;
  bool        verify = true;
};

using action_t = std::variant<
  reset_action_t,
  send_action_t,
  expect_action_t,
  wait_action_t,
  flash_action_t>;

struct step_t {
  std::string name;
  action_t    action;
};

} // namespace pgtest
