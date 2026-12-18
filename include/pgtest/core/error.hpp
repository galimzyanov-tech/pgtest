// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

namespace pgtest {

enum class error_code_t {
  none,

  invalid_configuration,
  unknown_transport,

  transport_open_failed,
  transport_read_failed,
  transport_write_failed,

  no_match,
  value_out_of_range,

  flash_failed,
  reset_failed,

  plugin_failed,
  cancelled,
};

} // namespace pgtest
