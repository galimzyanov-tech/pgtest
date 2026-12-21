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
  report::i_event_sink         &a_sink,
  std::stop_token               a_stop) const {
  using kind_t = report::event_kind_t;

  if (a_run_id.empty() || !a_execute || a_plan.sequence.empty()) {
    throw std::invalid_argument("Invalid run request");
  }

  // Поддержка cleanup появится в пункте 4.2.3.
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

    // Прогон отменён до начала очередного шага.
    if (a_stop.stop_requested()) {
      current.status  = status_t::skip;
      current.code    = error_code_t::cancelled;
      current.message = "Run cancelled";
    }
    // Предыдущий шаг завершился с ошибкой.
    else if (stopped) {
      current.status  = status_t::skip;
      current.message = "Previous step failed";
    }
    // Выполнение очередного шага.
    else {
      emit(kind_t::step_started, step.name, std::nullopt);
      const auto begin = clock_t::now();
      try {
        if (!a_stop.stop_requested()) {
          current = a_execute(step, a_stop);
        }
      } catch (...) {
        current.status  = status_t::error;
        current.message = "Unexpected executor exception";
      }
      // Контроль отмены после возврата исполнителя.
      if (a_stop.stop_requested()) {
        current = {
          step.name,
          status_t::error,
          error_code_t::cancelled,
          "Cancelled",
        };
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

  result.cancelled = a_stop.stop_requested();

  if (result.cancelled) {
    result.status = status_t::error;
  } else if (!stopped && passed) {
    result.status = status_t::pass;
  }

  result.duration = elapsed(start);
  emit(kind_t::run_finished, {}, result.status);
  return result;
}

} // namespace pgtest::runner
