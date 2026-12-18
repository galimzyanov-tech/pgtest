// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#include <iostream>

#include "pgtest/core/board.hpp"
#include "pgtest/version.hpp"

int
main() {
  std::cout << PGTEST_VERSION_STRING << std::endl;

  pgtest::board_t board;
  board.metadata.id = "demo_board";

  board.transports.emplace(
    "uart0", pgtest::serial_config_t{.port = "COM7", .baudrate = 115200});

  return EXIT_SUCCESS;
}
