// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <chrono>
#include <map>
#include <string>

#include <yaml-cpp/yaml.h>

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

using node_ref_t     = const YAML::Node &;

} // namespace pgtest
