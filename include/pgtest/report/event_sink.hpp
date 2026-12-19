// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

namespace pgtest::report {

class test_event_t;

class i_event_sink {
public:
  virtual ~i_event_sink() = default;

  virtual void
  publish(const test_event_t &event) = 0;
};

class console_event_sink : public i_event_sink {};
class json_event_sink : public i_event_sink {};
class file_event_sink : public i_event_sink {};
class composite_event_sink : public i_event_sink {};

} // namespace pgtest::report
