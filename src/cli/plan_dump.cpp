// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#include "pgtest/cli/plan_dump.hpp"

#include <map>
#include <type_traits>
#include <utility>

#include <nlohmann/json.hpp>

#include "pgtest/plan/validator.hpp"
#include "pgtest/version.hpp"

namespace pgtest::cli {

std::string
dump_plan(const plan::execution_plan_t &a_plan) {
  using json = nlohmann::json;

  std::map<std::string, std::size_t> ids;
  json                               transports = json::array();

  // формирование обезличенного списка транспортов
  for (const auto &[alias, config] : a_plan.board.transports) {
    const auto *p_serial = std::get_if<serial_config_t>(&config);
    if (!p_serial) {
      throw plan::plan_error_t("Unsupported transport");
    }

    const auto id = ids.size() + 1;

    ids.emplace(alias, id);
    transports.push_back({
      {"id", id},
      {"type", "serial"},
      {"baudrate", p_serial->baudrate},
    });
  }

  // сериализация последовательности шагов
  auto steps = [&](const std::vector<step_t> &a_items) {
    json result = json::array();
    for (const auto &step : a_items) {
      json row = {
        {"index", result.size() + 1},
        {"has_on_fail", step.on_fail.has_value()},
      };

      std::visit(
        [&](const auto &action) {
          using T = std::decay_t<decltype(action)>;
          if constexpr (std::is_same_v<T, reset_action_t>) {
            row["action"] = "reset";
          } else if constexpr (std::is_same_v<T, flash_action_t>) {
            row["action"] = "flash";
            row["verify"] = action.verify;
          } else if constexpr (std::is_same_v<T, wait_action_t>) {
            row["action"]  = "wait";
            row["time_ms"] = action.duration.count();
          } else if constexpr (
            std::is_same_v<T, send_action_t>
            || std::is_same_v<T, expect_action_t>) {
            row["action"] =
              std::is_same_v<T, send_action_t> ? "send" : "except";
            row["transport_id"] = ids.at(action.transport);
            row["timeout_ms"]   = action.timeout.count();
          } else {
            throw plan::plan_error_t("Unsupported action");
          }
        },
        step.action);
      result.push_back(std::move(row));
    }
    return result;
  };

  const json document = {
    {"schema_version", PGTEST_JSON_SCHEMA_VERSION},
    {"redacted", true},
    {"transports", transports},
    {"sequence", steps(a_plan.sequence)},
    {"cleanup", steps(a_plan.cleanup)},
  };
  return document.dump(2);
}

} // namespace pgtest::cli
