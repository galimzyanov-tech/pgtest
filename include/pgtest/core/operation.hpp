// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <limits>
#include <stdexcept>
#include <stop_token>

#include "pgtest/core/types.hpp"

namespace pgtest {

struct operation_t {
  deadline_t      deadline;
  std::stop_token stop;

  // Создание операции с ограничением времени
  static operation_t
  after(milliseconds_t a_ms, std::stop_token a_stop = {}) {
    if (a_ms.count() <= 0 || a_ms.count() > std::numeric_limits<int>::max()) {
      throw std::invalid_argument("Invalid operation duration");
    }
    return {
      clock_t::now() + a_ms,
      a_stop,
    };
  }

  // Операция может продолжаться до истечения дедлайна
  // или получения запроса отмены
  bool
  active() const noexcept {
    return !stop.stop_requested() && clock_t::now() < deadline;
  }
};

} // namespace pgtest
