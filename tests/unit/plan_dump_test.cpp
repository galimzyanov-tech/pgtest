// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#include <catch2/catch_test_macros.hpp>
#include <nlohmann/json.hpp>

#include "pgtest/cli/plan_dump.hpp"
#include "pgtest/yaml/parser.hpp"

using namespace pgtest;
using namespace std::chrono_literals;

TEST_CASE("Plan dump excludes user strings and preserves action order") {
  plan::execution_plan_t execution_plan;
  const std::string      secret           = "PRIVATE_7ZA";
  execution_plan.suite_id                 = secret;
  execution_plan.board.metadata.id        = secret;
  execution_plan.board.vars["x"]          = secret;
  execution_plan.board.transports[secret] = serial_config_t{
    .port = secret,
  };

  execution_plan.sequence = {
    {
      secret,
      reset_action_t{
        "command",
        secret,
      },
    },
    {
      "Flash",
      flash_action_t{
        secret,
        true,
        secret,
      },
    },
    {
      "Send",
      send_action_t{
        secret,
        secret,
        50ms,
      },
    },
    {
      "Check",
      expect_action_t{
        secret,
        secret,
        100ms,
      },
      on_fail_t{
        "no_match",
        secret,
      },
    },
  };

  execution_plan.cleanup = {
    {
      secret,
      wait_action_t{10ms},
    },
  };

  const auto raw = cli::dump_plan(execution_plan);

  // Секрет отсутствует в сериализованном JSON.
  REQUIRE(raw.find(secret) == std::string::npos);

  const auto json = nlohmann::json::parse(raw);
  REQUIRE(json.at("redacted") == true);

  // Проверка экспортированных транспортов
  const auto &transports = json.at("transports");

  REQUIRE(transports.is_array());
  REQUIRE(transports.size() == 1);

  const auto &id = transports.at(0).at("id");

  REQUIRE(id.is_number_unsigned());

  // Проверка количества и порядка действий.
  const auto &sequence = json.at("sequence");

  REQUIRE(sequence.is_array());
  REQUIRE(sequence.size() == 4);

  REQUIRE(sequence.at(0).at("action") == "reset");
  REQUIRE(sequence.at(1).at("action") == "flash");
  REQUIRE(sequence.at(2).at("action") == "send");
  REQUIRE(sequence.at(3).at("action") == "expect");

  // Проверка параметров действий.
  REQUIRE(sequence.at(1).at("verify") == true);
  REQUIRE(sequence.at(2).at("timeout_ms") == 50);
  REQUIRE(sequence.at(3).at("timeout_ms") == 100);

  // Проверка ссылок на транспорт.
  REQUIRE(sequence.at(2).at("transport_id") == id);
  REQUIRE(sequence.at(3).at("transport_id") == id);

  // Проверка наличия обработчика ошибки.
  REQUIRE(sequence.at(3).at("has_on_fail") == true);

  // Проверка последовательности завершения.
  const auto &cleanup = json.at("cleanup");

  REQUIRE(cleanup.is_array());
  REQUIRE(cleanup.size() == 1);

  REQUIRE(cleanup.at(0).at("action") == "wait");
  REQUIRE(cleanup.at(0).at("time_ms") == 10);

  // Исходный план остаётся неизменным.
  REQUIRE(
    std::get<send_action_t>(execution_plan.sequence[2].action).data == secret);
}

TEST_CASE("Reject actions outside the MVP") {
  for (const auto *name : {
         "shell",
         "plugin",
         "unknown",
       }) {
    CAPTURE(name);
    const auto node = YAML::Load(std::string("action: ") + name);
    REQUIRE_THROWS_AS(yaml::parse_action(node), yaml::parse_error_t);
  }
}
