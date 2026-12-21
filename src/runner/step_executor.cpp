// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#include "pgtest/runner/step_executor.hpp"

#include <condition_variable>
#include <exception>
#include <mutex>
#include <type_traits>

namespace pgtest::runner {

step_result_t
step_executor_t::execute(const step_t &a_step, std::stop_token a_stop) {
  using namespace std::chrono_literals;

  step_result_t result;

  result.name    = a_step.name;
  result.code    = error_code_t::invalid_configuration;
  result.message = "Missing adapter or invalid action";

  // Отмена до начала операции.
  if (a_stop.stop_requested()) {
    return {
      a_step.name,
      status_t::error,
      error_code_t::cancelled,
      "Cancelled",
    };
  }

  try {
    std::visit(
      [&](const auto &action) {
        using T = std::decay_t<decltype(action)>;
        // Send / Expect.
        if constexpr (
          std::is_same_v<T, send_action_t>
          || std::is_same_v<T, expect_action_t>) {
          const auto it = context_.channels.find(action.transport);
          if (it == context_.channels.end() || !it->second) {
            result.code    = error_code_t::unknown_transport;
            result.message = "Channel unavailable";
            return;
          }
          const auto op = operation_t::after(action.timeout, a_stop);
          bool       ok;
          // Send.
          if constexpr (std::is_same_v<T, send_action_t>) {
            result.code    = error_code_t::transport_write_failed;
            result.message = "Write failed";
            ok             = it->second->send(action.data, op);
          }
          // Expect.
          else {
            result.code    = error_code_t::transport_read_failed;
            result.message = "Read failed";
            ok             = it->second->expect(action.pattern, op);
          }
          if (!ok) {
            if constexpr (std::is_same_v<T, expect_action_t>) {
              result.status  = status_t::timeout;
              result.code    = error_code_t::no_match;
              result.message = "Response timeout";
            }
            return;
          }
        }
        // Reset.
        else if constexpr (std::is_same_v<T, reset_action_t>) {
          if (!context_.reset || action.method != "command") {
            return;
          }
          const auto op  = operation_t::after(context_.timeouts.reset, a_stop);
          result.code    = error_code_t::reset_failed;
          result.message = "Reset failed";
          if (!op.active()) {
            return;
          }
          context_.reset->reset(op);
          if (!op.active()) {
            return;
          }
        }
        // Flash.
        else if constexpr (std::is_same_v<T, flash_action_t>) {
          if (!context_.flasher || action.firmware.empty()) {
            return;
          }
          const auto op  = operation_t::after(context_.timeouts.flash, a_stop);
          result.code    = error_code_t::flash_failed;
          result.message = "Flash failed";
          if (!op.active()) {
            return;
          }
          context_.flasher->flash(action.firmware, action.verify, op);
          if (!op.active()) {
            return;
          }
        }
        // Wait.
        else if constexpr (std::is_same_v<T, wait_action_t>) {
          if (action.duration <= 0ms) {
            return;
          }
          const auto op = operation_t::after(action.duration, a_stop);
          std::mutex mutex;
          std::condition_variable_any cv;
          std::unique_lock            lock(mutex);
          cv.wait_until(lock, op.stop, op.deadline, [] { return false; });
        } else {
          return;
        }
        // Действие успешно завершено.
        result.status = status_t::pass;
        result.code   = error_code_t::none;
        result.message.clear();
      },
      a_step.action);
  } catch (const std::exception &) {
    result.status = status_t::error;
  }

  // Отмена во время выполнения операции.
  if (a_stop.stop_requested()) {
    return {
      a_step.name,
      status_t::error,
      error_code_t::cancelled,
      "Cancelled",
    };
  }

  return result;
}

} // namespace pgtest::runner
