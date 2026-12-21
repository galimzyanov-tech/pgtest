// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#include "pgtest/runner/channel.hpp"

#include <stdexcept>
#include <vector>

namespace pgtest::runner {

bool
channel_t::expect(const std::string &a_pattern, milliseconds_t a_timeout) {
  if (a_pattern.empty()) {
    throw std::invalid_argument("Empty expect pattern");
  }

  const auto deadline = clock_t::now() + a_timeout;

  // Данные предыдущего сеанса использовать запрещено.
  if (session_ != transport_.session()) {
    session_ = transport_.session();
    next_    = 0;
    end_     = 0;
  }

  // Таблица префиксов алгоритма Кнута — Морриса — Пратта.
  std::vector<std::size_t> prefix(a_pattern.size());

  // Переход к следующему состоянию поиска.
  auto advance = [&](std::size_t n, char c) {
    while (n && a_pattern[n] != c) {
      n = prefix[n - 1];
    }
    return n + (a_pattern[n] == c);
  };

  // Подготовка таблицы префиксов.
  for (std::size_t i = 1; i < a_pattern.size(); ++i) {
    prefix[i] = advance(prefix[i - 1], a_pattern[i]);
  }

  std::size_t matched = 0;

  while (clock_t::now() < deadline) {
    // Читаем следующую порцию только после обработки
    // всех ранее полученных данных.
    if (next_ == end_) {
      const auto n = transport_.read_some(rx_, deadline);

      if (n > rx_.size()) {
        throw std::runtime_error("Invalid RX byte count");
      }

      next_ = 0;
      end_  = n;

      if (!n || clock_t::now() >= deadline) {
        return false;
      }
    }

    // Последовательная обработка полученных байт.
    while (next_ < end_) {
      matched = advance(matched, rx_[next_++]);
      // Остаток RX сохраняется для следующего expect.
      if (matched == a_pattern.size()) {
        return clock_t::now() < deadline;
      }
    }
  }

  return false;
}

} // namespace pgtest::runner
