// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <map>
#include <string>

#ifndef PGTEST_API_VERSION
#  define PGTEST_API_VERSION "0.1"
#endif // PGTEST_API_VERSION

namespace pgtest {

struct metadata_t {
  std::string api_version;
  std::string id;
  std::string description;
};

using variables_t    = std::map<std::string, std::string>;

using milliseconds_t = std::chrono::milliseconds;
using clock_t        = std::chrono::steady_clock;
using deadline_t     = clock_t::time_point;

} // namespace pgtest
