// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "pgtest/cli/app.hpp"

TEST_CASE("CLI validates the complete plan before execution") {
  const auto root   = std::filesystem::absolute(__FILE__)
                        .parent_path()
                        .parent_path()
                        .parent_path();
  const auto board  = (root / "examples/boards/demo_board.yaml").string();
  const auto suite  = (root / "tests/fixtures/cli.yaml").string();

  int         calls = 0;
  std::string pattern;

  auto execute = [&](const auto &a_plan, const auto &a_options) {
    ++calls;
    pattern =
      std::get<pgtest::expect_action_t>(a_plan.sequence.back().action).pattern;
    return a_options.serial_number == "SN1" && a_options.out == "reports" ? 1
                                                                          : 2;
  };

  auto invoke = [&](const char *a_command, const char *a_channel) {
    std::vector<const char *> args{
      "pgtest",
      a_command,

      "--board",
      board.c_str(),

      "--suite",
      suite.c_str(),

      "--var",
      a_channel,

      "--var",
      "reply=A=B",
    };

    if (std::string(a_command) == "run") {
      args.insert(
        args.end(),
        {
          "--serial-number",
          "SN1",

          "--out",
          "reports",
        });
    }

    const auto argc = static_cast<int>(args.size());
    args.push_back(nullptr);

    return pgtest::cli::run(argc, args.data(), execute);
  };

  // Корректная конфигурация.
  REQUIRE(invoke("validate", "channel=uart0") == 0);

  // Ошибка в последнем шаге при validate.
  REQUIRE(invoke("validate", "channel=typo") == 2);

  // Ошибка в последнем шаге при run.
  REQUIRE(invoke("run", "channel=typo") == 2);

  // Некорректное переопределение.
  REQUIRE(invoke("run", "bad") == 2);

  // Исполнитель ещё ни разу не был вызван.
  REQUIRE(calls == 0);

  // Корректный запуск.
  REQUIRE(invoke("run", "channel=uart0") == 1);

  REQUIRE(calls == 1);

  // Значение с дополнительным символом '=' сохранено.
  REQUIRE(pattern == "A=B");
}
