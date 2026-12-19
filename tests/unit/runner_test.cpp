// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#include <stdexcept>

#include <catch2/catch_test_macros.hpp>

#include "pgtest/runner/runner.hpp"

using namespace pgtest;
using namespace pgtest::runner;
using namespace std::chrono_literals;

namespace {

struct fake_flasher_t final : ports::i_flasher_t {
  std::filesystem::path file;
  bool                  verify = false;

  void
  flash(const std::filesystem::path &a_path, bool a_check, deadline_t)
    override {
    file   = a_path;
    verify = a_check;
  }
};

struct fake_reset_t final : ports::i_reset_t {
  int  calls  = 0;
  bool broken = false;

  void
  reset(deadline_t) override {
    ++calls;
    if (broken) {
      throw std::runtime_error("Reset failed");
    }
  }
};

} // namespace

TEST_CASE("Runner works without hardware") {
  ports::fake_transport_t uart;

  uart.incoming = {
    "BO",
    "OT_OK",
  };

  run_context_t context;
  context.serial_number     = "SN1";
  context.channels["uart0"] = std::make_unique<channel_t>(uart);

  auto flash                = std::make_unique<fake_flasher_t>();
  auto reset                = std::make_unique<fake_reset_t>();

  auto *p_flasher           = flash.get();
  auto *p_reset             = reset.get();

  context.flasher           = std::move(flash);
  context.reset             = std::move(reset);

  plan::execution_plan_t execution_plan;

  execution_plan.board.metadata.id = "demo";
  execution_plan.suite_id          = "smoke";

  execution_plan.sequence          = {
    {
      "Flash",
      flash_action_t{
        "test.bin",
        true,
      },
    },
    {
      "Reset",
      reset_action_t{
        "command",
      },
    },
    {
      "Boot",
      expect_action_t{
        "uart0",
        "BOOT_OK",
        1s,
      },
    },
    {
      "Query",
      send_action_t{
        "uart0",
        "version\n",
        1s,
      },
    },
    {
      "Wait",
      wait_action_t{
        1ms,
      },
    },
  };

  report::memory_event_sink_t sink;
  step_executor_t             executor(context);

  bool mismatch = false;
  auto run      = [&] {
    return runner_t{}.run(
      execution_plan,
      "R1",
      context.serial_number,

      [&](const step_t &a_step) {
        if (mismatch && a_step.name == "Boot") {

          return step_result_t{
            a_step.name,
            status_t::fail,
            error_code_t::value_out_of_range,
            "Mismatch",
          };
        }

        return executor.execute(a_step);
      },

      sink);
  };

  SECTION("PASS and events") {
    const auto result = run();

    REQUIRE(result.status == status_t::pass);
    REQUIRE(result.steps.size() == 5);
    REQUIRE(p_flasher->file == "test.bin");
    REQUIRE(p_flasher->verify);
    REQUIRE(p_reset->calls == 1);
    REQUIRE(uart.outgoing == std::vector<std::string>{"version\n"});
    REQUIRE(sink.events.size() == 12);
    REQUIRE(sink.events.front().kind == report::event_kind_t::run_started);
    REQUIRE(sink.events.back().kind == report::event_kind_t::run_finished);
    REQUIRE(sink.events.back().status == result.status);

    for (std::size_t i = 0; i < sink.events.size(); ++i) {
      REQUIRE(sink.events[i].number == i + 1);
      REQUIRE(sink.events[i].run_id == "R1");
    }
  }

  SECTION("TIMEOUT and SKIP") {
    uart.incoming.clear();
    const auto result = run();

    REQUIRE(result.status == status_t::timeout);
    REQUIRE(result.steps.at(2).code == error_code_t::no_match);
    REQUIRE(result.steps.at(3).status == status_t::skip);
    REQUIRE(uart.outgoing.empty());
  }

  SECTION("ERROR") {
    p_reset->broken   = true;
    const auto result = run();

    REQUIRE(result.status == status_t::error);
    REQUIRE(result.steps.at(1).code == error_code_t::reset_failed);
    REQUIRE(uart.outgoing.empty());
  }

  SECTION("FAIL from a simulated check") {
    mismatch          = true;
    const auto result = run();

    REQUIRE(result.status == status_t::fail);
    REQUIRE(result.steps.at(2).code == error_code_t::value_out_of_range);
    REQUIRE(uart.outgoing.empty());
  }
}
