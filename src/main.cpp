// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#include <iostream>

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

    std::cout << "Board: " << board.metadata.id << std::endl
              << "Suite: " << suite.metadata.id << std::endl
              << "API version: " << board.metadata.api_version << std::endl
              << "Transports: " << board.transports.size() << std::endl
              << "Steps: " << suite.sequence.size() << std::endl;

    for (const auto &step : suite.sequence) {
      std::cout << "\t- " << step.name << std::endl;
    }

    std::cout << "\nYAML parsing successful." << std::endl;
  } catch (const pgtest::yaml::parse_error_t &e) {
    std::cerr << e.what() << std::endl;
    return 2;
  }

  return 0;
}
