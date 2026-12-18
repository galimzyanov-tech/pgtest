// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#include "pgtest/yaml/parser.hpp"

#include "pgtest/version.hpp"

namespace pgtest::yaml {

metadata_t
parse_metadata(const YAML::Node &node) {
  metadata_t result;

  result.api_version = required<std::string>(node, "api_version");
  result.id          = required<std::string>(node, "id");
  result.description = node["description"].as<std::string>("");

  if (result.api_version != std::to_string(PGTEST_YAML_API_VERSION)) {
    throw std::runtime_error("Unsupported API version: " + result.api_version);
  }

  return result;
}

action_t
parse_action(const YAML::Node &node) {
  const auto action = required<std::string>(node, "action");

  if (action == "expect") {
    return expect_action_t{
      .transport = required<std::string>(node, "transport"),
      .pattern   = required<std::string>(node, "pattern"),
      .timeout   = milliseconds_t{required<int>(node, "timeout_ms")}};
  }

  if (action == "send") {
    return send_action_t{
      .transport = required<std::string>(node, "transport"),
      .data      = required<std::string>(node, "send"),
      // @TODO(galimzyanov, 19/12/26): Вынести все константы в макросы или
      // констатные переменные
      .timeout   = milliseconds_t{node["timeout_ms"].as<int>(1000)}};
  }

  if (action == "wait") {
    return wait_action_t{
      .duration = milliseconds_t{required<int>(node, "time_ms")}};
  }

  throw std::runtime_error("Unsupported action: " + action);
}

} // namespace pgtest::yaml
