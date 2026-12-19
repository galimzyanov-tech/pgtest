// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <filesystem>

#include "pgtest/ports/transport.hpp"

namespace pgtest::ports {

class i_flasher_t {
public:
  virtual ~i_flasher_t() = default;

  virtual void
  flash(
    const std::filesystem::path &a_firmware,
    bool                         a_verify,
    deadline_t                   a_deadline) = 0;
};

// @TODO(galimzynov, 19/12/26): Реализовать в будущем следующие классы прошивки
// ПЗУ
class command_flasher_t : public i_flasher_t {};
class plugin_flasher_t : public i_flasher_t {};

} // namespace pgtest::ports
