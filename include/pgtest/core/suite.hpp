// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <filesystem>
#include <vector>

#include "pgtest/core/step.hpp"
#include "pgtest/core/types.hpp"

namespace pgtest {

struct suite_t {
  metadata_t                         metadata;
  variables_t                        environment;
  std::vector<std::filesystem::path> includes;
  std::vector<step_t>                sequence;
};

} // namespace pgtest
