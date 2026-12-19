// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#include "catch2/catch_test_macros.hpp"
#include "pgtest/ports/transport.hpp"
#include "pgtest/runner/channel.hpp"

using namespace std::chrono_literals;

TEST_CASE("Expect handles fragmented UART data") {
  pgtest::ports::fake_transport_t uart;

  uart.incoming = {
    "BO",
    "OT_",
    "OK\r\nREADY\r\n",
  };

  pgtest::runner::channel_t channel(uart);

  REQUIRE(channel.expect("BOOT_OK", 3000ms));
  REQUIRE(channel.expect("READY", 1000ms));

  REQUIRE_FALSE(channel.expect("BOOT_OK", 1000ms));
}
