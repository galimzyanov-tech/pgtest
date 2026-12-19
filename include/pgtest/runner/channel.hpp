// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "pgtest/ports/transport.hpp"

namespace pgtest::runner {

class channel_t {
public:
  explicit channel_t(ports::i_transport_t &transport);

  bool
  expect(const std::string &pattern, milliseconds_t timeout);

private:
  ports::i_transport_t &transport_;
  std::string           buffer_;
};

} // namespace pgtest::runner
