// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <memory>

#include "pgtest/ports/flasher.hpp"
#include "pgtest/ports/reset.hpp"
#include "pgtest/runner/channel.hpp"

namespace pgtest::runner {

struct timeouts_t {
  milliseconds_t flash{60000};
  milliseconds_t reset{5000};
};

struct run_context_t {
  std::string serial_number;

  std::map<std::string, std::unique_ptr<channel_t>> channels;

  std::unique_ptr<ports::i_flasher_t> flasher;
  std::unique_ptr<ports::i_reset_t>   reset;

  timeouts_t timeouts;
};

} // namespace pgtest::runner
