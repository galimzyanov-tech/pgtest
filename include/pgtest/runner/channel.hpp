// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "pgtest/ports/transport.hpp"

namespace pgtest::runner {

class channel_t {
public:
  explicit channel_t(ports::i_transport_t &transport);

  bool
  send(const std::string &a_data, milliseconds_t a_timeout) {
    return transport_.write_all(a_data, clock_t::now() + a_timeout);
  }

  bool
  expect(const std::string &pattern, milliseconds_t timeout);

private:
  ports::i_transport_t &transport_;
  std::string           buffer_;
};

} // namespace pgtest::runner
