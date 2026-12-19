// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <vector>

#include "pgtest/core/status.hpp"
#include "pgtest/runner/step_executor.hpp"

namespace pgtest::runner {

struct run_result_t {
  std::string run_id;
  std::string board_id;
  std::string suite_id;
  std::string serial_number;

  status_t                   status = status_t::error;
  std::vector<step_result_t> steps;

  milliseconds_t duration{0};
};

class runner_t {
public:
  void
  run();
};

} // namespace pgtest::runner
