// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <optional>
#include <variant>

#include "pgtest/core/constants.hpp"
#include "pgtest/core/types.hpp"

namespace pgtest {

struct serial_config_t {
  std::string port;
  unsigned    baudrate  = constans::SERIAL_CONFIG_BAUDRATE_DEFAULT;
  unsigned    data_bits = constans::SERIAL_CONFIG_DATA_BITS_DEFAULT;
  unsigned    stop_bits = constans::SERIAL_CONFIG_STOP_BITS_DEFAULT;
  std::string parity    = std::string(constans::SERIAL_CONFIG_PARITY_DEFAULT);
  bool        log       = constans::SERIAL_CONFIG_LOG_DEFAULT;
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
