// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#include <catch2/catch_test_macros.hpp>

#include "pgtest/core/board.hpp"
#include "pgtest/core/suite.hpp"

using namespace std::chrono_literals;

TEST_CASE("Core models describe a full smoke sequence without YAML") {
  pgtest::board_t board;
  board.metadata.id = "demo_board";
  board.transports.emplace("uart0", pgtest::serial_config_t{.port = "COM7"});

  pgtest::suite_t suite;
  suite.metadata.id = "smoke";
  suite.sequence    = {
    {"flash", pgtest::flash_action_t{"demo.bin", true}},
    {"reset", pgtest::reset_action_t{"command"}},
    {"boot", pgtest::expect_action_t{"uart0", "BOOT_OK", 3000ms}},
    {"wait", pgtest::wait_action_t{10ms}},
    {"query", pgtest::send_action_t{"uart0", "version\n", 1000ms}},
  };

  const auto &boot =
    std::get<pgtest::expect_action_t>(suite.sequence[2].action);

  REQUIRE(board.transports.contains(boot.transport));
  REQUIRE(boot.timeout == 3s);
  REQUIRE(std::get<pgtest::flash_action_t>(suite.sequence[0].action).verify);
  REQUIRE(
    std::get<pgtest::reset_action_t>(suite.sequence[1].action).method
    == "command");
  REQUIRE(
    std::get<pgtest::wait_action_t>(suite.sequence[3].action).duration == 10ms);
  REQUIRE(
    std::get<pgtest::send_action_t>(suite.sequence[4].action).data
    == "version\n");
}
