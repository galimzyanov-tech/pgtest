// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "pgtest/core/error.hpp"
#include "pgtest/core/status.hpp"
#include "pgtest/core/step.hpp"
#include "pgtest/runner/run_context.hpp"

namespace pgtest::runner {

struct step_result_t {
  std::string    name;
  status_t       status = status_t::error;
  error_code_t   code   = error_code_t::none;
  std::string    message;
  milliseconds_t duration{0};

  // @TODO(galimzyanov, 19/12/26): Реализовать фабричные методы pass(),
  // timeout(), skip() и другие.
};

class step_executor_t {
public:
  explicit step_executor_t(run_context_t &context);

  step_result_t
  execute(const step_t &step);

private:
  step_result_t
  execute_action(const expect_action_t &action);

  step_result_t
  execute_action(const send_action_t &action);

  step_result_t
  execute_action(const reset_action_t &action);

  step_result_t
  execute_action(const wait_action_t &action);

  step_result_t
  execute_action(const flash_action_t &action);

  run_context_t &context_;
};

} // namespace pgtest::runner
