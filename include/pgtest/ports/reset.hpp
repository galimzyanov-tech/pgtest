// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "pgtest/core/types.hpp"

namespace pgtest::ports {

class i_reset_t {
public:
  virtual ~i_reset_t() = default;

  virtual void
  reset(deadline_t a_deadline) = 0;
};

// @TODO(galimzyanov, 19/12/26): Реализовать в будущем следующие классы сброса
// платы
class command_reset_t : public i_reset_t {};
class serial_reset_t : public i_reset_t {};
class plugin_reset_t : public i_reset_t {};

} // namespace pgtest::ports
