// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <optional>
#include <vector>

#include "pgtest/core/status.hpp"
#include "pgtest/core/types.hpp"

namespace pgtest::report {

enum class event_kind_t {
  run_started,
  step_started,
  step_finished,
  run_finished,
};

struct test_event_t {
  std::string             run_id;
  std::size_t             number;
  event_kind_t            kind;
  std::string             step;
  std::optional<status_t> status;
  milliseconds_t          elapsed;
};

class i_event_sink {
public:
  virtual ~i_event_sink() = default;

  virtual void
  publish(const test_event_t &a_event) = 0;
};

class memory_event_sink_t final : public i_event_sink {
public:
  std::vector<test_event_t> events;

  void
  publish(const test_event_t &a_event) override {
    events.push_back(a_event);
  }
};

class console_event_sink : public i_event_sink {};
class json_event_sink : public i_event_sink {};
class file_event_sink : public i_event_sink {};
class composite_event_sink : public i_event_sink {};

} // namespace pgtest::report
