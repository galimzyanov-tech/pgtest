// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <filesystem>

#include "pgtest/core/operation.hpp"

namespace pgtest::ports {

class i_flasher_t {
public:
  virtual ~i_flasher_t() = default;

  virtual void
  flash(
    const std::filesystem::path &a_firmware,
    bool                         a_verify,
    const operation_t           &a_op) = 0;
};

class command_flasher_t : public i_flasher_t {};
class plugin_flasher_t : public i_flasher_t {};

} // namespace pgtest::ports
