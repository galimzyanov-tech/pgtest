// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#include <sstream>

#include <catch2/catch_test_macros.hpp>

#include "pgtest/yaml/parser.hpp"

namespace py = pgtest::yaml;

TEST_CASE("Invalid suite diagnostics") {
  const std::string header = "api_version: '0.1'\n"
                             "id: demo\n"
                             "sequence:\n";

  const std::string wait   = "- {name: w, action: wait, time_ms: 1}\n";

  auto check = [](const std::string &a_input, const char *a_key, int a_line) {
    CAPTURE(a_input);
    std::istringstream input(a_input);

    try {
      py::parse_suite(py::load_stream(input, "s.yaml"), "s.yaml");
      FAIL("Expected an error");
    } catch (const py::parse_error_t &e) {
      REQUIRE(e.info.file == "s.yaml");
      REQUIRE(e.info.key == a_key);
      REQUIRE(e.info.line == a_line);
    }
  };

  // Missing id
  check("api_version: '0.1'\n", "id", 1);

  // Unsupported API version
  check("api_version: '9.9'\nid: s", "api_version", 1);

  // Forbidden tab
  check(header + wait + "#\tcomment", "$", 5);

  // Duplicate step name
  check(header + wait + wait, "name", 5);

  // Unknown suite field
  check(header + wait + "typo: 1", "typo", 5);

  // Wrong field for wait
  check(header + "- {name: w, action: wait, timeout_ms: 1}", "timeout_ms", 4);

  // Missing send timeout
  check(
    header + "- {name: q, action: send, transport: u, send: ping}",
    "timeout_ms",
    4);

  // Invalid durations
  for (auto value : {"0", "-1", "1.5", "10ms", "2147483648"}) {

    check(
      header + "- {name: w, action: wait, time_ms: " + value + "}",
      "time_ms",
      4);

    check(
      header
        + "- {name: e, action: expect, transport: u, "
          "pattern: OK, timeout_ms: "
        + value + "}",
      "timeout_ms",
      4);
  }

  // Unknown serial configuration field
  REQUIRE_THROWS_AS(
    py::parse_board(
      YAML::Load(
        "api_version: '0.1'\n"
        "id: b\n"
        "transports: {u: {type: serial, "
        "port: COM7, baudrat: 1}}")),
    py::parse_error_t);
}

TEST_CASE("Valid suite preserves escaped tab and on_fail") {
  std::istringstream input(R"(api_version: "0.1"
id: smoke
sequence:
  - {name: query, action: send, transport: u, send: "v\t", timeout_ms: 1}
  - name: boot
    action: expect
    transport: u
    pattern: OK
    timeout_ms: 1000
    on_fail: {code: no_match, message: Missing}
)");

  const auto suite = py::parse_suite(py::load_stream(input));

  REQUIRE(suite.sequence.size() == 2);
  REQUIRE(
    std::get<pgtest::send_action_t>(suite.sequence[0].action).data == "v\t");
  REQUIRE(suite.sequence[1].on_fail.has_value());
  REQUIRE(suite.sequence[1].on_fail->code == "no_match");
}
