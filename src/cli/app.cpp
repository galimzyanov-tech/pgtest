// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#include "pgtest/cli/app.hpp"

#include <iostream>
#include <string_view>
#include <vector>

#include <CLI/CLI.hpp>

#include "pgtest/cli/plan_dump.hpp"
#include "pgtest/plan/plan_builder.hpp"
#include "pgtest/plan/validator.hpp"
#include "pgtest/version.hpp"
#include "pgtest/yaml/parser.hpp"

namespace pgtest::cli {

namespace {

struct inputs_t {
  std::string              board;
  std::string              suite;
  std::vector<std::string> vars;
};

void
add_inputs(CLI::App &a_command, inputs_t &a_inputs) {
  a_command.add_option("--board", a_inputs.board, "Board YAML")->required();

  a_command.add_option("--suite", a_inputs.suite, "Suite YAML")->required();

  a_command
    .add_option("--var", a_inputs.vars, "Override KEY=VALUE (repeatable)")
    ->expected(1)
    ->take_all();
}

plan::execution_plan_t
prepare(const inputs_t &a_inputs) {
  variables_t overrides;
  for (const auto &arg : a_inputs.vars) {
    const auto pos = arg.find('=');
    const auto key = arg.substr(0, pos);
    if (
      pos == std::string::npos || key.empty()
      || key.find_first_of(" \t\r\n{}") != std::string::npos) {
      throw plan::plan_error_t("expected --var KEY=VALUE");
    }
    overrides.insert_or_assign(key, arg.substr(pos + 1));
  }

  const auto board =
    yaml::parse_board(yaml::load_file(a_inputs.board), a_inputs.board);
  const auto suite =
    yaml::parse_suite(yaml::load_file(a_inputs.suite), a_inputs.suite);

  return plan::plan_builder_t{}.build(board, suite, overrides);
}

} // namespace

int
run(int a_argc, const char *const *ap_argv, const execute_t &a_execute) {

  inputs_t inputs;

  bool dump           = false;
  bool dump_requested = false;

  // Определяем запрос экспорта до разбора CLI.
  // Это позволяет скрывать значения даже при ошибках аргументов.
  for (int i = 1; i < a_argc; ++i) {
    const std::string_view arg = ap_argv[i];

    if (arg == "--dump-plan" || arg.starts_with("--dump-plan=")) {

      dump_requested = true;
    }
  }

  std::string serial_number;
  std::string out;

  CLI::App app{
    "PG Test",
    "pgtest",
  };

  app.set_version_flag("--version", PGTEST_VERSION_STRING);

  app.require_subcommand(1);

  auto *p_validate = app.add_subcommand("validate", "Check the test plan");

  auto *p_run = app.add_subcommand("run", "Validate and execute the test plan");

  p_validate->add_flag("--dump-plan", dump, "Print redacted plan as JSON")
    ->disable_flag_override();

  add_inputs(*p_validate, inputs);
  add_inputs(*p_run, inputs);

  p_run->add_option("--serial-number", serial_number, "Device serial number")
    ->required();

  p_run->add_option("--out", out, "Report directory")->required();

  try {
    app.parse(a_argc, ap_argv);

    if (
      p_run->parsed()
      && (serial_number.find_first_not_of(" \t\r\n") == std::string::npos || out.find_first_not_of(" \t\r\n") == std::string::npos)) {

      throw plan::plan_error_t("Empty --serial-number or --out");
    }

    // Единый механизм подготовки плана.
    const auto execution_plan = prepare(inputs);

    // Команда validate.
    if (p_validate->parsed()) {
      if (dump) {
        const auto json = dump_plan(execution_plan);

        std::cout << json << std::endl;

        if (!std::cout) {
          std::cerr << "Cannot write plan JSON\n";
          return 2;
        }

        return 0;
      }

      std::cout << "Plan valid. Steps: " << execution_plan.sequence.size()
                << std::endl;

      return 0;
    }

    // Исполнитель появится на этапе 1.4.
    if (!a_execute) {
      std::cerr << "Plan valid, but runner is unavailable. "
                   "No tests executed."
                << std::endl;

      return 2;
    }

    // До этой точки оборудование не открывается.
    return a_execute(
      execution_plan,
      run_options_t{
        serial_number,
        out,
      });

  } catch (const CLI::ParseError &e) {
    if (dump_requested && e.get_exit_code() != 0) {
      std::cerr << "Invalid arguments. "
                   "See pgtest validate --help.\n";

      return 2;
    }

    return app.exit(e) == 0 ? 0 : 2;

  } catch (const yaml::parse_error_t &e) {
    if (dump_requested) {
      std::cerr << "Invalid YAML at " << e.info.line << ':' << e.info.column
                << '\n';

    } else {
      std::cerr << e.what() << '\n';
    }

    return 2;

  } catch (const std::exception &e) {
    std::cerr << (dump_requested ? "Cannot prepare or export plan" : e.what())
              << '\n';

    return 2;
  }
}

} // namespace pgtest::cli
