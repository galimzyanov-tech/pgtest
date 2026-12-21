// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#include "pgtest/runner/channel.hpp"

#include <stdexcept>
#include <vector>

namespace pgtest::runner {

bool
channel_t::expect(const std::string &a_pattern, const operation_t &a_op) {
  if (a_pattern.empty()) {
    throw std::invalid_argument("Empty expect pattern");
  }

  if (!a_op.active()) {
    return false;
  }

  // Данные предыдущего сеанса использовать запрещено.
  if (session_ != transport_.session()) {
    session_ = transport_.session();
    next_    = 0;
    end_     = 0;
  }

  // Таблица префиксов алгоритма Кнута — Морриса — Пратта.
  std::vector<std::size_t> prefix(a_pattern.size());
  auto                     advance = [&](std::size_t n, char c) {
    while (n && a_pattern[n] != c) {
      n = prefix[n - 1];
    }
    return n + (a_pattern[n] == c);
  };

  // Подготовка таблицы префиксов.
  for (std::size_t i = 1; i < a_pattern.size(); ++i) {
    if (i % 256 == 0 && !a_op.active()) {
      return false;
    }
    prefix[i] = advance(prefix[i - 1], a_pattern[i]);
  }

  std::size_t matched = 0;

  while (a_op.active()) {
    // Читаем следующую порцию после обработки
    // ранее полученных данных.
    if (next_ == end_) {
      const auto n = transport_.read_some(rx_, a_op);
      if (n > rx_.size()) {
        throw std::runtime_error("Invalid RX byte count");
      }
      // Не принимаем ответ, полученный после отмены
      // или истечения дедлайна.
      if (!n || !a_op.active()) {
        return false;
      }
      next_ = 0;
      end_  = n;
    }

    while (next_ < end_) {
      if (next_ % 256 == 0 && !a_op.active()) {
        return false;
      }

      matched = advance(matched, rx_[next_++]);
      if (matched == a_pattern.size()) {
        return a_op.active();
      }
    }
  }

  return false;
}

} // namespace pgtest::runner
