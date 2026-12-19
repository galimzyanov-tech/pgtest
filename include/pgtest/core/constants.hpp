// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <string_view>

namespace pgtest::constans {

inline constexpr unsigned         SERIAL_CONFIG_BAUDRATE_DEFAULT  = 115'200;
inline constexpr unsigned         SERIAL_CONFIG_DATA_BITS_DEFAULT = 8;
inline constexpr unsigned         SERIAL_CONFIG_STOP_BITS_DEFAULT = 1;
inline constexpr std::string_view SERIAL_CONFIG_PARITY_DEFAULT    = "none";
inline constexpr bool             SERIAL_CONFIG_LOG_DEFAULT       = true;

inline constexpr int SEND_ACTION_TIMEOUT_DEFAULT                  = 1000;

} // namespace pgtest::constans
