// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "pgtest/runner/channel.hpp"

#include "pgtest/core/types.hpp"

namespace pgtest::runner {

channel_t::channel_t(ports::i_transport_t &transport)
    : transport_(transport) {}

bool
channel_t::expect(const std::string &pattern, milliseconds_t timeout) {
  const auto deadline = clock_t::now() + timeout;
  for (;;) {
    const auto pos = buffer_.find(pattern);
    if (pos != std::string::npos) {
      buffer_.erase(0, pos + pattern.size());
      return true;
    }

    if (clock_t::now() >= deadline) {
      return false;
    }

    auto chunk = transport_.read_some(deadline);
    if (!chunk) {
      return false;
    }

    buffer_ += *chunk;
  }
}

} // namespace pgtest::runner
