// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "pgtest/core/suite.hpp"
#include "pgtest/plan/execution_plan.hpp"

namespace pgtest::plan {

class plan_builder_t {
public:
  execution_plan_t
  build(
    const board_t     &board,
    const suite_t     &suite,
    const variables_t &overrides) const;
};

} // namespace pgtest::plan
