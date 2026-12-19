// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <string_view>

#include "pgtest/core/types.hpp"

namespace pgtest::plan {

class variable_resolver_t {
public:
  void
  add_scope(const variables_t &vars);

  std::string
  resolve(std::string_view input) const;

private:
  variables_t variables_;
};

} // namespace pgtest::plan
