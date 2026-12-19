// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#include <catch2/catch_test_macros.hpp>

#include "pgtest/yaml/parser.hpp"

namespace py = pgtest::yaml;

TEST_CASE("YAML version 0.1 is accepted") {
  const auto node = YAML::Load(
    "api_version: '0.1'\n"
    "id: demo");
  REQUIRE(py::parse_metadata(node).id == "demo");
}

TEST_CASE("Invalid send timeout retains source location") {
  const auto node = YAML::Load(
    "action: send\n"
    "transport: uart0\n"
    "send: ping\n"
    "timeout_ms: bad\n");

  try {
    py::parse_action(node, "suite.yaml");
    FAIL("Expected parse_error_t");
  } catch (const py::parse_error_t &e) {
    REQUIRE(e.info.file == "suite.yaml");
    REQUIRE(e.info.line == 4);
    REQUIRE(e.info.column == 13);
    REQUIRE(e.info.key == "timeout_ms");
    REQUIRE_FALSE(e.info.message.empty());
  }
}
