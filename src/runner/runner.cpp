// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#include "pgtest/runner/runner.hpp"

#include <stdexcept>
#include <utility>

namespace pgtest::runner {

run_result_t
runner_t::run(
  const plan::execution_plan_t &a_plan,
  const std::string            &a_run_id,
  const std::string            &a_serial,
  const execute_t              &a_execute,
  report::i_event_sink         &a_sink) const {
  using kind_t = report::event_kind_t;

  if (a_run_id.empty() || !a_execute || a_plan.sequence.empty()) {
    throw std::invalid_argument("Invalid run request");
  }

  // полноценная поддержка cleanup появится только в 1.4.3
  if (!a_plan.cleanup.empty()) {
    throw std::invalid_argument("Cleanup is not implemented yet");
  }

  run_result_t result;
  result.run_id        = a_run_id;
  result.board_id      = a_plan.board.metadata.id;
  result.suite_id      = a_plan.suite_id;
  result.serial_number = a_serial;

  result.steps.reserve(a_plan.sequence.size());

  const auto start = clock_t::now();

  auto elapsed     = [](deadline_t a_from) {
    return std::chrono::duration_cast<milliseconds_t>(clock_t::now() - a_from);
  };

  std::size_t number = 0;

  auto emit          = [&](
                         kind_t                  a_event,
                         const std::string      &a_name,
                         std::optional<status_t> a_status) {
    a_sink.publish({
      a_run_id,
      ++number,
      a_event,
      a_name,
      a_status,
      elapsed(start),
    });
  };

  emit(kind_t::run_started, {}, std::nullopt);

  bool stopped = false;
  bool passed  = false;

  for (const auto &step : a_plan.sequence) {
    step_result_t current;

    if (stopped) {
      current.status  = status_t::skip;
      current.message = "Previous step failed";
    } else {
      emit(kind_t::step_started, step.name, std::nullopt);
      const auto begin = clock_t::now();
      try {
        current = a_execute(step);
      } catch (...) {
        current.status  = status_t::error;
        current.message = "Unexpected executor exception";
      }

      current.duration = elapsed(begin);

      if (current.status == status_t::pass) {
        passed = true;
      } else if (current.status != status_t::skip) {
        stopped       = true;
        result.status = current.status;
      }
    }

    current.name = step.name;
    emit(kind_t::step_finished, step.name, current.status);
    result.steps.push_back(std::move(current));
  }

  if (!stopped && passed) {
    result.status = status_t::pass;
  }

  result.duration = elapsed(start);
  emit(kind_t::run_finished, {}, result.status);
  return result;
}

} // namespace pgtest::runner
