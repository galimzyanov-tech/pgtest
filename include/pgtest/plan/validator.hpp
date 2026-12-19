// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <stdexcept>

#include "pgtest/plan/execution_plan.hpp"

namespace pgtest::plan {

struct plan_error_t : std::runtime_error {
  using std::runtime_error::runtime_error;
};

class validator_t {
public:
  void
  validate(const execution_plan_t &a_plan) const;
};

} // namespace pgtest::plan
