// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#include <algorithm>
#include <stdexcept>

#include "catch2/catch_test_macros.hpp"
#include "pgtest/ports/transport.hpp"
#include "pgtest/runner/channel.hpp"

using namespace std::chrono_literals;

using pgtest::ports::fake_transport_t;
using pgtest::runner::channel_t;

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

TEST_CASE("RX spans blocks and retains unread replies") {
  fake_transport_t uart;
  channel_t        channel(uart);

  constexpr auto size = channel_t::rx_capacity;

  uart.incoming       = {
    std::string(size - 2, 'x') + "BOOT_OKREADY" + std::string(2 * size, 'z')
      + "END",
  };

  REQUIRE(channel.expect("BOOT_OK", 1s));
  REQUIRE(channel.expect("READY", 1s));
  REQUIRE(channel.expect("END", 1s));
  REQUIRE_FALSE(channel.expect("READY", 1s));
}

TEST_CASE("Expect handles overlapping prefixes and binary data") {
  fake_transport_t uart;
  channel_t        channel(uart);

  uart.incoming = {
    "AA",
    "AB",
    std::string("C\0D", 3),
  };

  // Пустой шаблон недопустим.
  REQUIRE_THROWS_AS(channel.expect("", 1s), std::invalid_argument);
  // Перекрывающиеся префиксы.
  REQUIRE(channel.expect("AAB", 1s));
  // Последовательность с нулевым байтом.
  REQUIRE(channel.expect(std::string("C\0D", 3), 1s));

  // Искомая последовательность длиннее RX-буфера.
  const std::string long_pattern(channel_t::rx_capacity + 1, 'a');
  uart.incoming = {
    long_pattern + "!",
  };

  REQUIRE(channel.expect(long_pattern, 1s));
  REQUIRE(channel.expect("!", 1s));
}

TEST_CASE("RX belongs to one channel and one session") {
  fake_transport_t a;
  fake_transport_t b;

  channel_t first(a);
  channel_t second(b);

  a.incoming = {
    "OKOLD",
    "QUEUED",
  };

  b.incoming = {
    "OKREADY",
  };

  REQUIRE(first.expect("OK", 1s));
  REQUIRE(second.expect("OK", 1s));

  SECTION("Channels keep separate tails") {
    REQUIRE(first.expect("OLD", 1s));
    REQUIRE(second.expect("READY", 1s));
  }

  SECTION("Reopen clears the tail and pending input") {
    a.close();
    a.open();

    // Остаток предыдущего RX.
    REQUIRE_FALSE(first.expect("OLD", 1s));
    // Данные предыдущего сеанса транспорта.
    REQUIRE_FALSE(first.expect("QUEUED", 1s));

    a.incoming = {
      "NEW",
    };

    REQUIRE(first.expect("NEW", 1s));
    // Второй канал сохранил своё состояние.
    REQUIRE(second.expect("READY", 1s));
  }
}

TEST_CASE("Continuous noise cannot extend the expect deadline") {
  struct noise_t : fake_transport_t {
    pgtest::deadline_t deadline{};
    std::size_t        reads = 0;

    std::size_t
    read_some(std::span<char> a_dst, const pgtest::operation_t &a_op) override {
      const auto a_deadline = a_op.deadline;
      if (++reads == 1) {
        deadline = a_deadline;
      }
      if (a_deadline != deadline || pgtest::clock_t::now() > deadline + 1s) {
        throw std::runtime_error("Deadline extended or ignored");
      }
      std::fill(a_dst.begin(), a_dst.end(), 'x');
      return a_dst.size();
    }
  } uart;

  channel_t channel(uart);

  REQUIRE_FALSE(channel.expect("BOOT_OK", 20ms));
  REQUIRE(uart.reads > 0);
  REQUIRE(pgtest::clock_t::now() >= uart.deadline);
}

TEST_CASE("Invalid RX count is an adapter error") {
  struct broken_t : fake_transport_t {
    std::size_t
    read_some(std::span<char> a_dst, const pgtest::operation_t &) override {
      return a_dst.size() + 1;
    }
  } uart;

  channel_t channel(uart);

  REQUIRE_THROWS_AS(channel.expect("OK", 1s), std::runtime_error);
}
