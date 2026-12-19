// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <yaml-cpp/yaml.h>

#include "pgtest/core/board.hpp"
#include "pgtest/core/step.hpp"
#include "pgtest/core/suite.hpp"
#include "pgtest/core/types.hpp"

namespace pgtest::yaml {

using node_ref_t = const YAML::Node &;

template <typename T>
T
required(node_ref_t a_node, const std::string &a_key) {
  const auto value = a_node[a_key];
  if (!value || value.IsNull()) {
    throw std::runtime_error("Missing required field: " + a_key);
  }
  return value.as<T>();
}

metadata_t
parse_metadata(node_ref_t a_node);

action_t
parse_action(node_ref_t a_node);

board_t
parse_board(node_ref_t a_node);

suite_t
parse_suite(node_ref_t a_node);

step_t
parse_step(node_ref_t a_node);

// @TODO(galimzyanov, 19/12/26): В будущем необходимо реализовать: {
// block_t parse_block(node_ref_t node);
// limits_t parse_limits(node_ref_t node);
// }

} // namespace pgtest::yaml
