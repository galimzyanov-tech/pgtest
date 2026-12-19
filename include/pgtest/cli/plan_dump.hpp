// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <string>

#include "pgtest/plan/execution_plan.hpp"

namespace pgtest::cli {

std::string
dump_plan(const plan::execution_plan_t &a_plan);

} // namespace pgtest::cli
