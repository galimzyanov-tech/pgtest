// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>

#include "pgtest/plan/plan_builder.hpp"
#include "pgtest/plan/resolver.hpp"
#include "pgtest/plan/validator.hpp"

using namespace pgtest;
using namespace pgtest::plan;
using namespace std::chrono_literals;

TEST_CASE("Build a plan without touching hardware") {
  board_t board;

  board.metadata.id     = "demo";
  board.vars["v"]       = "1";
  board.transports["u"] = serial_config_t{.port = "COM7"};
  board.reset           = command_config_t{"reset {{ port }}"};

  suite_t suite;
  suite.metadata.id      = "smoke";
  suite.environment["v"] = "2";
  suite.sequence         = {
    {
      "reset",
      reset_action_t{"command"},
    },
    {
      "boot",
      expect_action_t{
        "u",
        "{{vars.v}}/{{ board.vars.v }}",
        10ms,
      },
      on_fail_t{
        "no_match",
        "after {{ params.timeout_ms }} ms",
      },
    },
  };

  plan_builder_t builder;

  auto build = [&] { return builder.build(board, suite, {}); };

  SECTION("Priority and immutable inputs") {
    const auto plan = builder.build(board, suite, {{"v", "3"}});

    REQUIRE(
      std::get<reset_action_t>(plan.sequence[0].action).command
      == "reset COM7");
    REQUIRE(
      std::get<expect_action_t>(plan.sequence[1].action).pattern == "3/1");
    REQUIRE(plan.sequence[1].on_fail->message == "after 10 ms");
    REQUIRE(
      std::get<expect_action_t>(build().sequence[1].action).pattern == "2/1");
    REQUIRE(board.vars.at("v") == "1");
  }

  SECTION("Last step references missing transport") {
    std::get<expect_action_t>(suite.sequence.back().action).transport = "typo";
    REQUIRE_THROWS_WITH(build(), "boot: Unknown transport: typo");
  }

  SECTION("Reset unavailable") {
    board.reset.reset();
    REQUIRE_THROWS_AS(build(), plan_error_t);
  }

  SECTION("Invalid arguments") {
    suite.sequence.back().action = wait_action_t{0ms};
    suite.sequence.back().on_fail.reset();
    REQUIRE_THROWS_AS(build(), plan_error_t);
  }

  SECTION("Validate firmware only for flash") {
    const auto path     = std::filesystem::absolute(__FILE__);
    board.vars["image"] = path.string();
    suite.sequence.push_back({
      "flash",
      flash_action_t{
        "{{ board.vars.image }}",
        true,
      },
    });
    REQUIRE_THROWS_AS(build(), plan_error_t);

    board.flasher   = command_config_t{"write {{ firmware }}"};
    const auto plan = build();
    REQUIRE(
      std::get<flash_action_t>(plan.sequence.back().action).command
      == "write " + path.string());

    board.vars["image"] = path.parent_path().string();
    REQUIRE_THROWS_AS(build(), plan_error_t);

    board.vars["image"] = path.string() + ".missing";
    REQUIRE_THROWS_AS(build(), plan_error_t);
  }
}

TEST_CASE("Reject malformed or unresolved placeholders") {
  variable_resolver_t resolver;
  for (auto input : {
         "{{ vars.missing }}",
         "{{ }}",
         "{{ v",
         "v }}",
       }) {
    REQUIRE_THROWS_AS(resolver.resolve(input), plan_error_t);
  }
}
