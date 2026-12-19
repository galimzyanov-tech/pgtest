// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <iostream>

#include <yaml-cpp/yaml.h>

#include "pgtest/core/board.hpp"
#include "pgtest/core/step.hpp"
#include "pgtest/core/suite.hpp"
#include "pgtest/core/types.hpp"
#include "pgtest/yaml/diagnostic.hpp"

namespace pgtest::yaml {

using node_ref_t = const YAML::Node &;
using file_ref_t = const std::filesystem::path &;

[[noreturn]] void
fail(
  file_ref_t         a_file,
  YAML::Mark         a_mark,
  const std::string &a_key,
  const std::string &a_message);

YAML::Node
load_file(file_ref_t a_file);

YAML::Node
load_stream(std::istream &a_stream, file_ref_t a_file = "<memory>");

template <typename T>
T
required(
  node_ref_t         a_node,
  const std::string &a_key,
  file_ref_t         a_file = "<memory>") {
  if (!a_node.IsDefined() || !a_node.IsMap()) {
    fail(
      a_file,
      a_node.IsDefined() ? a_node.Mark() : YAML::Mark::null_mark(),
      a_key,
      "Expected a mapping");
  }

  const auto value = a_node[a_key];

  if (!value) {
    fail(a_file, a_node.Mark(), a_key, "Missing required field");
  }

  if (value.IsNull()) {
    fail(a_file, value.Mark(), a_key, "Null value");
  }

  try {
    return value.as<T>();
  } catch (const YAML::Exception &e) {
    fail(a_file, value.Mark(), a_key, e.msg);
  }
}

metadata_t
parse_metadata(node_ref_t a_node, file_ref_t a_file = "<memory>");

action_t
parse_action(node_ref_t a_node, file_ref_t a_file = "<memory>");

board_t
parse_board(node_ref_t a_node, file_ref_t a_file = "<memory>");

suite_t
parse_suite(node_ref_t a_node, file_ref_t a_file = "<memory>");

step_t
parse_step(node_ref_t a_node, file_ref_t a_file = "<memory>");

// @TODO(galimzyanov, 19/12/26): В будущем необходимо реализовать: {
// block_t parse_block(node_ref_t node);
// limits_t parse_limits(node_ref_t node);
// }

} // namespace pgtest::yaml
