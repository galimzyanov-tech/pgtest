// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <deque>
#include <optional>
#include <vector>

#include "pgtest/core/types.hpp"

namespace pgtest::ports {

class i_transport_t {
public:
  virtual ~i_transport_t() = default;

  virtual void
  open() = 0;

  virtual void
  close() noexcept = 0;

  virtual bool
  write_all(const std::string &a_data, deadline_t a_deadline) = 0;

  virtual std::optional<std::string>
  read_some(deadline_t a_deadline) = 0;
};

// @TODO(galimzyanov, 19/12/26): Реализовать в будущем реализацию следующих
// транспортных классов
class serial_transport_t : public i_transport_t {};
class tcp_transport_t : public i_transport_t {};

class fake_transport_t : public i_transport_t {
public:
  std::deque<std::string>  incoming;
  std::vector<std::string> outgoing;

  void
  open() override;

  void
  close() noexcept override;

  bool
  write_all(const std::string &a_data, deadline_t a_deadline) override;

  std::optional<std::string>
  read_some(deadline_t a_deadline) override;
};

} // namespace pgtest::ports
