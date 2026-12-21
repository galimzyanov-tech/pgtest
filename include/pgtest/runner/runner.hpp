// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <functional>
#include <stop_token>
#include <vector>

#include "pgtest/core/status.hpp"
#include "pgtest/plan/execution_plan.hpp"
#include "pgtest/report/event_sink.hpp"
#include "pgtest/runner/step_executor.hpp"

namespace pgtest::runner {

struct run_result_t {
  std::string run_id;
  std::string board_id;
  std::string suite_id;
  std::string serial_number;

  status_t                   status = status_t::error;
  std::vector<step_result_t> steps;
  milliseconds_t             duration{0};
  bool                       cancelled = false;
};

class runner_t {
public:
  using execute_t =
    std::function<step_result_t(const step_t &, std::stop_token)>;

  run_result_t
  run(
    const plan::execution_plan_t &a_plan,
    const std::string            &a_run_id,
    const std::string            &a_serial,
    const execute_t              &a_execute,
    report::i_event_sink         &a_sink,
    std::stop_token               a_stop = {}) const;
};

} // namespace pgtest::runner
