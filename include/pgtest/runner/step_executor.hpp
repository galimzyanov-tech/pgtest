// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <stop_token>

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
};

class step_executor_t {
public:
  explicit step_executor_t(run_context_t &a_context)
      : context_(a_context) {}

  step_result_t
  execute(const step_t &a_step, std::stop_token a_stop = {});

private:
  run_context_t &context_;
};

} // namespace pgtest::runner
