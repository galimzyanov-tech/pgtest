// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#include "pgtest/runner/step_executor.hpp"

#include <exception>
#include <thread>
#include <type_traits>

namespace pgtest::runner {

step_result_t
step_executor_t::execute(const step_t &a_step) {
  using namespace std::chrono_literals;

  step_result_t result;
  result.name    = a_step.name;
  result.code    = error_code_t::invalid_configuration;
  result.message = "Missing adapter or invalid action";

  try {
    std::visit(
      [&](const auto &action) {
        using T = std::decay_t<decltype(action)>;

        // send / expect
        if constexpr (
          std::is_same_v<T, send_action_t>
          || std::is_same_v<T, expect_action_t>) {
          const auto it = context_.channels.find(action.transport);

          if (it == context_.channels.end() || !it->second) {
            result.code    = error_code_t::unknown_transport;
            result.message = "Channel unavailable";
            return;
          }

          bool ok;

          // send
          if constexpr (std::is_same_v<T, send_action_t>) {
            result.code    = error_code_t::transport_write_failed;
            result.message = "Write failed";
            ok             = it->second->send(action.data, action.timeout);
          }
          // expect
          else {
            result.code    = error_code_t::transport_read_failed;
            result.message = "Read failed";
            ok             = it->second->expect(action.pattern, action.timeout);
          }

          if (!ok) {
            result.status = status_t::timeout;
            if constexpr (std::is_same_v<T, expect_action_t>) {
              result.code = error_code_t::no_match;
            }
            result.message = "Transport timeout";
            return;
          }
        }
        // reset
        else if constexpr (std::is_same_v<T, reset_action_t>) {
          if (!context_.reset || action.method != "command") {
            return;
          }

          result.code    = error_code_t::reset_failed;
          result.message = "Reset failed";
          context_.reset->reset(clock_t::now() + 5s);
        }
        // flash
        else if constexpr (std::is_same_v<T, flash_action_t>) {
          if (!context_.flasher || action.firmware.empty()) {
            return;
          }

          result.code    = error_code_t::flash_failed;
          result.message = "Flash failed";
          context_.flasher->flash(
            action.firmware, action.verify, clock_t::now() + 60s);
        }
        // wait
        else if constexpr (std::is_same_v<T, wait_action_t>) {
          if (action.duration <= 0ms) {
            return;
          }
          std::this_thread::sleep_for(action.duration);
        } else {
          return;
        }

        // действие успешно завершено
        result.status = status_t::pass;
        result.code   = error_code_t::none;

        result.message.clear();
      },
      a_step.action);
  } catch (const std::exception &) {
    result.status = status_t::error;
  }

  return result;
}

} // namespace pgtest::runner
