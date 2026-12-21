// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#include <iostream>
#include <iterator>
#include <sstream>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <nlohmann/json.hpp>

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

namespace {

// Перехват стандартных потоков приложения на время теста.
struct output_capture_t {
  std::ostringstream out;
  std::ostringstream err;

  std::streambuf *old_out = std::cout.rdbuf(out.rdbuf());
  std::streambuf *old_err = std::cerr.rdbuf(err.rdbuf());

  ~output_capture_t() {
    std::cerr.rdbuf(old_err);
    std::cout.rdbuf(old_out);
  }
};

} // namespace

TEST_CASE("CLI dump-plan hides secrets on success and failure") {
  const auto root  = std::filesystem::absolute(__FILE__)
                       .parent_path()
                       .parent_path()
                       .parent_path();
  const auto board = (root / "examples/boards/demo_board.yaml").string();
  const auto suite = (root / "tests/fixtures/cli.yaml").string();

  const std::string secret = "PRIVATE_7ZA";
  const auto        reply  = "reply=" + secret;

  auto check               = [&](const std::string &a_channel, int a_expected) {
    const char *args[] = {
      "pgtest",
      "validate",
      "--dump-plan",

      "--board",
      board.c_str(),

      "--suite",
      suite.c_str(),

      "--var",
      a_channel.c_str(),

      "--var",
      reply.c_str(),

      nullptr,
    };

    int code;

    std::string out;
    std::string err;

    // Перехватываем вывод только на время выполнения CLI.
    {
      output_capture_t capture;

      code = pgtest::cli::run(static_cast<int>(std::size(args) - 1), args);

      out  = capture.out.str();
      err  = capture.err.str();
    }

    // Проверка кода завершения.
    REQUIRE(code == a_expected);

    // Пользовательские данные отсутствуют в обоих потоках.
    REQUIRE(out.find(secret) == std::string::npos);
    REQUIRE(err.find(secret) == std::string::npos);

    if (code == 0) {
      // Успешный экспорт.
      REQUIRE(err.empty());

      const auto json = nlohmann::json::parse(out);

      REQUIRE(json.at("redacted") == true);
      REQUIRE(json.at("sequence").at(1).at("action") == "expect");

    } else {
      // Ошибка подготовки плана.
      REQUIRE(out.empty());
      REQUIRE_FALSE(err.empty());
    }
  };

  SECTION("Valid plan") { check("channel=uart0", 0); }
  SECTION("Unknown transport") { check("channel=" + secret, 2); }
  SECTION("Malformed override") { check(secret, 2); }
}
