// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "pgtest/yaml/parser.hpp"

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
parse_metadata(const YAML::Node &node) {
  metadata_t result;

  result.api_version = required<std::string>(node, "api_version");
  result.id          = required<std::string>(node, "id");
  result.description = node["description"].as<std::string>("");

  if (result.api_version != PGTEST_API_VERSION) {
    throw std::runtime_error("Unsupported API version: " + result.api_version);
  }

  return result;
}

} // namespace pgtest::yaml
