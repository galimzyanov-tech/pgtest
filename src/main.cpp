// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#include <iostream>

#include "pgtest/plan/plan_builder.hpp"
#include "pgtest/plan/validator.hpp"
#include "pgtest/yaml/parser.hpp"

int
main() {
  const std::filesystem::path board_file = "examples/boards/demo_board.yaml";
  const std::filesystem::path suite_file = "examples/suites/factory_smoke.yaml";

  try {
    const auto board = pgtest::yaml::parse_board(
      pgtest::yaml::load_file(board_file), board_file);
    const auto suite = pgtest::yaml::parse_suite(
      pgtest::yaml::load_file(suite_file), suite_file);
    const auto plan = pgtest::plan::plan_builder_t{}.build(board, suite, {});

    std::cout << "Plan ready: " << plan.suite_id
              << ", steps: " << plan.sequence.size() << std::endl;

  } catch (const pgtest::plan::plan_error_t &e) {
    std::cerr << e.what() << std::endl;
    return 2;
  } catch (const pgtest::yaml::parse_error_t &e) {
    std::cerr << e.what() << std::endl;
    return 2;
  }

  return 0;
}
