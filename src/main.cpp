// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#include <iostream>

#include "pgtest/yaml/parser.hpp"

int
main() {
  const std::filesystem::path file = "examples/boards/demo_board.yaml";

  try {
    const auto node     = pgtest::yaml::load_file(file);
    const auto metadata = pgtest::yaml::parse_metadata(node, file);

    std::cout << metadata.id << std::endl;
    std::cout << metadata.api_version << std::endl;
  } catch (const pgtest::yaml::parse_error_t &e) {
    std::cerr << e.what() << std::endl;
    return 2;
  }

  return 0;
}
