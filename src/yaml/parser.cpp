// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#include "pgtest/yaml/parser.hpp"

#include "pgtest/core/constants.hpp"
#include "pgtest/version.hpp"

namespace pgtest::yaml {

[[noreturn]] void
fail(
  file_ref_t         a_file,
  YAML::Mark         a_mark,
  const std::string &a_key,
  const std::string &a_message) {
  throw parse_error_t(
    {a_file,
     static_cast<std::size_t>(a_mark.line + 1),
     static_cast<std::size_t>(a_mark.column + 1),
     a_key,
     a_message});
}

YAML::Node
load_file(file_ref_t a_file) {
  try {
    return YAML::LoadFile(a_file.string());
  } catch (const YAML::Exception &e) {
    fail(a_file, e.mark, "$", e.msg);
  }
}

metadata_t
parse_metadata(node_ref_t a_node, file_ref_t a_file) {
  metadata_t result;

  result.api_version = required<std::string>(a_node, "api_version", a_file);
  if (result.api_version != PGTEST_YAML_API_VERSION) {
    fail(
      a_file,
      a_node["api_version"].Mark(),
      "api_version",
      "Unsupported API version: " + result.api_version);
  }

  result.id = required<std::string>(a_node, "id", a_file);

  if (a_node["description"]) {
    result.description = required<std::string>(a_node, "description", a_file);
  }

  return result;
}

action_t
parse_action(node_ref_t a_node, file_ref_t a_file) {
  const auto action = required<std::string>(a_node, "action", a_file);

  if (action == "expect") {
    return expect_action_t{
      .transport = required<std::string>(a_node, "transport", a_file),
      .pattern   = required<std::string>(a_node, "pattern", a_file),
      .timeout   = milliseconds_t{required<int>(a_node, "timeout_ms", a_file)}};
  }

  if (action == "send") {
    const int timeout = a_node["timeout_ms"]
                          ? required<int>(a_node, "timeout_ms", a_file)
                          : constans::SEND_ACTION_TIMEOUT_DEFAULT;
    return send_action_t{
      .transport = required<std::string>(a_node, "transport", a_file),
      .data      = required<std::string>(a_node, "send", a_file),
      .timeout   = milliseconds_t{timeout}};
  }

  if (action == "wait") {
    return wait_action_t{
      .duration = milliseconds_t{required<int>(a_node, "time_ms", a_file)}};
  }

  fail(
    a_file, a_node["action"].Mark(), "action", "Unsupported action: " + action);
}

} // namespace pgtest::yaml
