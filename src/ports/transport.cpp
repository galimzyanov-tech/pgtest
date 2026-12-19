// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#include "pgtest/ports/transport.hpp"

namespace pgtest::ports {

void
fake_transport_t::open() {}

void
fake_transport_t::close() noexcept {}

bool
fake_transport_t::write_all(const std::string &a_data, deadline_t a_deadline) {
  outgoing.push_back(a_data);
  return true;
}

std::optional<std::string>
fake_transport_t::read_some(deadline_t a_deadline) {
  if (incoming.empty()) {
    return std::nullopt;
  }

  auto data = std::move(incoming.front());
  incoming.pop_front();

  return data;
}

} // namespace pgtest::ports
