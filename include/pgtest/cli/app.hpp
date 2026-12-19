// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <filesystem>
#include <functional>
#include <string>

#include "pgtest/plan/execution_plan.hpp"

namespace pgtest::cli {

struct run_options_t {
  std::string           serial_number;
  std::filesystem::path out;
};

using execute_t =
  std::function<int(const plan::execution_plan_t &, const run_options_t &)>;

int
run(int a_argc, const char *const *ap_argv, const execute_t &a_execute = {});

} // namespace pgtest::cli
