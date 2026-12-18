// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <yaml-cpp/yaml.h>

#include "pgtest/core/types.hpp"

namespace pgtest::yaml {

metadata_t
parse_metadata(const YAML::Node &node);

} // namespace pgtest::yaml
