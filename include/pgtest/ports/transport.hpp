// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <cstddef>
#include <cstdint>
#include <deque>
#include <span>
#include <string>
#include <vector>

#include "pgtest/core/operation.hpp"

namespace pgtest::ports {

class i_transport_t {
public:
  virtual ~i_transport_t() = default;

  void
  open() {
    ++session_;
    do_open();
  }

  void
  close() noexcept {
    ++session_;
    do_close();
  };

  std::uint64_t
  session() const noexcept {
    return session_;
  }

  virtual bool
  write_all(const std::string &a_data, const operation_t &a_op) = 0;

  virtual std::size_t
  read_some(std::span<char> a_dst, const operation_t &a_op) = 0;

private:
  virtual void
  do_open() = 0;

  virtual void
  do_close() noexcept = 0;

private:
  std::uint64_t session_ = 0;
};

// @TODO(galimzyanov, 19/12/26): Реализовать в будущем реализацию следующих
// транспортных классов
class serial_transport_t : public i_transport_t {};
class tcp_transport_t : public i_transport_t {};

class fake_transport_t : public i_transport_t {
public:
  std::deque<std::string>  incoming;
  std::vector<std::string> outgoing;

  bool
  write_all(const std::string &a_data, const operation_t &a_op) override;

  std::size_t
  read_some(std::span<char> a_dst, const operation_t &a_op) override;

private:
  void
  do_open() override {
    incoming.clear();
  }

  void
  do_close() noexcept override {
    incoming.clear();
  }
};

} // namespace pgtest::ports
