// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <optional>
#include <variant>

#include "pgtest/core/types.hpp"

namespace pgtest {

struct serial_config_t {
  std::string port;
  unsigned    baudrate  = 115200;
  unsigned    data_bits = 8;
  unsigned    stop_bits = 1;
  std::string parity    = "none";
  bool        log       = true;
};

struct tcp_config_t {
  std::string    host;
  unsigned short port;
};

using transport_config_t = std::variant<serial_config_t, tcp_config_t>;

struct command_config_t {
  std::string command;
};

struct board_t {
  metadata_t metadata;

  std::map<std::string, transport_config_t> transports;

  std::optional<command_config_t> flasher;
  std::optional<command_config_t> reset;

  variables_t vars;
};

} // namespace pgtest
