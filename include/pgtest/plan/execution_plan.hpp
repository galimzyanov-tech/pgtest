// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <vector>

#include "pgtest/core/board.hpp"
#include "pgtest/core/step.hpp"

namespace pgtest::plan {

struct execution_plan_t {
  board_t             board;
  std::string         suite_id;
  std::vector<step_t> sequence;
  std::vector<step_t> cleanup;
};

} // namespace pgtest::plan
