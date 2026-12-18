// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <yaml-cpp/yaml.h>

#include "pgtest/core/step.hpp"
#include "pgtest/core/types.hpp"

namespace pgtest::yaml {

template <typename T>
T
required(const YAML::Node &node, const std::string &key) {
  const auto value = node[key];
  if (!value || value.IsNull()) {
    throw std::runtime_error("Missing required field: " + key);
  }
  return value.as<T>();
}

metadata_t
parse_metadata(const YAML::Node &node);

action_t
parse_action(const YAML::Node &node);

} // namespace pgtest::yaml
