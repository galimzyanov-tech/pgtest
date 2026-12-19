// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <chrono>
#include <optional>
#include <string>
#include <variant>

#include "pgtest/core/types.hpp"

namespace pgtest {

struct reset_action_t {
  std::string method;
  std::string command{};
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
  std::string command{};
};

using action_t = std::variant<
  reset_action_t,
  send_action_t,
  expect_action_t,
  wait_action_t,
  flash_action_t>;

struct on_fail_t {
  std::string code;
  std::string message;
};

struct step_t {
  std::string              name;
  action_t                 action;
  std::optional<on_fail_t> on_fail = std::nullopt;
};

} // namespace pgtest
