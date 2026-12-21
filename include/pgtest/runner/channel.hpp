// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

#include "pgtest/ports/transport.hpp"

namespace pgtest::runner {

class channel_t {
public:
  static constexpr std::size_t rx_capacity = 4096;

  explicit channel_t(ports::i_transport_t &a_transport)
      : transport_(a_transport),
        session_(a_transport.session()) {}

  // Исполнение с подготовленным дедлайном.
  bool
  send(const std::string &a_data, const operation_t &a_op) {
    return a_op.active() && transport_.write_all(a_data, a_op) && a_op.active();
  }

  bool
  expect(const std::string &a_pattern, const operation_t &a_op);

  // Перегрузки для самостоятельного использования канала.
  bool
  send(const std::string &a_data, milliseconds_t a_timeout) {
    return send(a_data, operation_t::after(a_timeout));
  }

  bool
  expect(const std::string &a_pattern, milliseconds_t a_timeout) {
    return expect(a_pattern, operation_t::after(a_timeout));
  }

private:
  ports::i_transport_t &transport_;

  // Сеанс, которому принадлежат данные RX.
  std::uint64_t session_;

  // Фиксированный буфер приёма.
  std::array<char, rx_capacity> rx_{};

  // Позиция следующего непрочитанного байта.
  std::size_t next_ = 0;

  // Граница полученных данных.
  std::size_t end_  = 0;
};

} // namespace pgtest::runner
