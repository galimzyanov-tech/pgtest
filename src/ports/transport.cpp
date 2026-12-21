// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#include "pgtest/ports/transport.hpp"

#include <algorithm>
#include <stdexcept>

namespace pgtest::ports {

bool
fake_transport_t::write_all(
  const std::string &a_data,
  const operation_t &a_op) {
  if (!a_op.active()) {
    return false;
  }
  outgoing.push_back(a_data);
  return true;
}

std::size_t
fake_transport_t::read_some(std::span<char> a_dst, const operation_t &a_op) {
  if (a_dst.empty()) {
    throw std::invalid_argument("Empty RX destination");
  }

  while (!incoming.empty() && a_op.active()) {
    auto      &chunk = incoming.front();
    const auto n     = std::min(chunk.size(), a_dst.size());
    std::copy_n(chunk.data(), n, a_dst.data());

    if (n == chunk.size()) {
      incoming.pop_front();
    } else {
      chunk.erase(0, n);
    }

    if (n != 0) {
      return n;
    }
  }

  return 0;
}

} // namespace pgtest::ports
