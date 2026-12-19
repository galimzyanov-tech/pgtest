// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#include "pgtest/yaml/parser.hpp"

#include "pgtest/core/constants.hpp"
#include "pgtest/version.hpp"

namespace pgtest::yaml {

metadata_t
parse_metadata(node_ref_t a_node) {
  metadata_t result;

  result.api_version = required<std::string>(a_node, "api_version");
  result.id          = required<std::string>(a_node, "id");
  result.description = a_node["description"].as<std::string>("");

  if (result.api_version != std::to_string(PGTEST_YAML_API_VERSION)) {
    throw std::runtime_error("Unsupported API version: " + result.api_version);
  }

  return result;
}

action_t
parse_action(node_ref_t a_node) {
  const auto action = required<std::string>(a_node, "action");

  if (action == "expect") {
    return expect_action_t{
      .transport = required<std::string>(a_node, "transport"),
      .pattern   = required<std::string>(a_node, "pattern"),
      .timeout   = milliseconds_t{required<int>(a_node, "timeout_ms")}};
  }

  if (action == "send") {
    return send_action_t{
      .transport = required<std::string>(a_node, "transport"),
      .data      = required<std::string>(a_node, "send"),
      .timeout   = milliseconds_t{
        a_node["timeout_ms"].as<int>(constans::SEND_ACTION_TIMEOUT_DEFAULT)}};
  }

  if (action == "wait") {
    return wait_action_t{
      .duration = milliseconds_t{required<int>(a_node, "time_ms")}};
  }

  throw std::runtime_error("Unsupported action: " + action);
}

} // namespace pgtest::yaml
