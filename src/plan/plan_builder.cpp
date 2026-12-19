// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#include "pgtest/plan/plan_builder.hpp"

#include <filesystem>
#include <set>
#include <type_traits>

#include "pgtest/plan/resolver.hpp"
#include "pgtest/plan/validator.hpp"

namespace pgtest::plan {

void
variable_resolver_t::add_scope(const variables_t &a_vars) {
  for (const auto &[key, value] : a_vars) {
    variables_.insert_or_assign(key, value);
  }
}

// @TODO(galimzyanov, 19/12/26): На текущий момент вложенные переменные не
// работают. Возможно, будет реализовано в будущем
std::string
variable_resolver_t::resolve(std::string_view a_input) const {
  std::string result;
  while (!a_input.empty()) {
    const auto open = a_input.find("{{");
    if (a_input.find("}}") < open) {
      throw plan_error_t("Unexpected }}");
    }

    if (open == a_input.npos) {
      result += a_input;
      break;
    }

    result += a_input.substr(0, open);
    a_input.remove_prefix(open + 2);

    const auto close = a_input.find("}}");
    if (close == a_input.npos) {
      throw plan_error_t("Missing }}");
    }

    auto       key   = a_input.substr(0, close);
    const auto first = key.find_first_not_of(" \t");
    if (first == key.npos) {
      throw plan_error_t("Empty variable");
    }

    key           = key.substr(first, key.find_last_not_of(" \t") - first + 1);
    const auto it = variables_.find(std::string(key));

    if (it == variables_.end()) {
      throw plan_error_t("Unknown variable: " + std::string(key));
    }

    if (
      it->second.find("{{") != std::string::npos
      || it->second.find("}}") != std::string::npos) {
      throw plan_error_t("Nested template: " + it->first);
    }

    result += it->second;
    a_input.remove_prefix(close + 2);
  }

  return result;
}

namespace {

bool
blank(const std::string &a_value) {
  return a_value.find_first_not_of(" \t\r\n") == std::string::npos;
}

void
check_action(const board_t &a_board, const action_t &a_action) {
  std::visit(
    [&](const auto &action) {
      using T = std::decay_t<decltype(action)>;
      if constexpr (
        std::is_same_v<T, send_action_t>
        || std::is_same_v<T, expect_action_t>) {
        const auto it = a_board.transports.find(action.transport);

        if (blank(action.transport) || it == a_board.transports.end()) {
          throw plan_error_t("Unknown transport: " + action.transport);
        }

        // @TODO(galimzyanov, 19/12/26): Использовать в будущем более
        // абстрактный подход в виду разных транспортных каналов
        const auto *p_port = std::get_if<serial_config_t>(&it->second);
        if (!p_port || blank(p_port->port) || !p_port->baudrate) {
          throw plan_error_t("Invalid serial transport: " + action.transport);
        }

        if (action.timeout.count() <= 0) {
          throw plan_error_t("Invalid timeout_ms");
        }

        if constexpr (std::is_same_v<T, send_action_t>) {
          if (action.data.empty()) {
            throw plan_error_t("Empty send");
          }
        } else {
          if (action.pattern.empty()) {
            throw plan_error_t("Empty pattern");
          }
        }
      } else if constexpr (std::is_same_v<T, wait_action_t>) {
        if (action.duration.count() <= 0) {
          throw plan_error_t("Invalid time_ms");
        }
      } else if constexpr (std::is_same_v<T, reset_action_t>) {
        if (
          action.method != "command" || !a_board.reset
          || blank(action.command)) {
          throw plan_error_t("Invalid reset method or command");
        }
      } else if constexpr (std::is_same_v<T, flash_action_t>) {
        if (!a_board.flasher || blank(action.command)) {
          throw plan_error_t("Missing flasher command");
        }

        std::error_code ec;
        if (
          blank(action.firmware)
          || !std::filesystem::is_regular_file(action.firmware, ec)) {
          throw plan_error_t("Invalid firmware file: " + action.firmware);
        }
      } else {
        throw plan_error_t("Unsupported action");
      }
    },
    a_action);
}

} // namespace

void
validator_t::validate(const execution_plan_t &a_plan) const {
  if (
    blank(a_plan.board.metadata.id) || blank(a_plan.suite_id)
    || a_plan.sequence.empty()) {
    throw plan_error_t("Missing board id, suite id or sequence");
  }

  for (const auto *p_steps : {&a_plan.sequence, &a_plan.cleanup}) {
    std::set<std::string> names;
    for (const auto &step : *p_steps) {
      if (blank(step.name) || !names.insert(step.name).second) {
        throw plan_error_t("Empty or duplicate step: " + step.name);
      }

      try {
        check_action(a_plan.board, step.action);

        if (
          step.on_fail
          && (blank(step.on_fail->code) || blank(step.on_fail->message))) {
          throw plan_error_t("Incomplete on_fail");
        }
      } catch (const plan_error_t &e) {
        throw plan_error_t(step.name + ": " + e.what());
      }
    }
  }
}

execution_plan_t
plan_builder_t::build(
  const board_t     &a_board,
  const suite_t     &a_suite,
  const variables_t &a_overrides) const {
  if (!a_suite.includes.empty()) {
    // @TODO(galimzynov, 20/12/26): Необходимо реализовать в последующих
    // версиях
    throw plan_error_t("include is unsupported");
  }

  execution_plan_t plan{
    a_board,
    a_suite.metadata.id,
    a_suite.sequence,
    {},
  };

  variable_resolver_t base;
  // исходные переменные платы
  for (const auto &[key, value] : a_board.vars) {
    base.add_scope({{"board.vars." + key, value}});
  }

  // переменные с учетом приоритета областей видимости
  for (const auto *p_scope :
       {&a_board.vars, &a_suite.environment, &a_overrides}) {
    for (const auto &[key, value] : *p_scope) {
      base.add_scope({{"vars." + key, value}});
    }
  }

  // подготовка конфигурации транспортов
  for (auto &[id, config] : plan.board.transports) {
    if (auto *p_serial = std::get_if<serial_config_t>(&config)) {
      p_serial->port = base.resolve(p_serial->port);
    }
  }

  // подготовка каждого шага
  for (auto &step : plan.sequence) {
    auto resolver = base;
    auto command  = [&](const std::optional<command_config_t> &a_config) {
      if (!a_config) {
        throw plan_error_t("Missing command adapter");
      }

      // @TODO(galimzynov, 20/12/26): На текущий момент разрешен только один
      // {{ port }} при одном транспорте типа serial. В будущем необходимо
      // добавить возможность работы с разными транспортами с одинаковыми типами
      // и использовании их параметров как переменных
      if (plan.board.transports.size() == 1) {
        const auto &transport = plan.board.transports.begin()->second;
        if (
          auto *p_serial = std::get_if<serial_config_t>(&transport);
          p_serial && !blank(p_serial->port)) {
          resolver.add_scope({{"port", p_serial->port}});
        }
      }

      return resolver.resolve(a_config->command);
    };

    try {
      std::visit(
        [&](auto &action) {
          using T = std::decay_t<decltype(action)>;
          if constexpr (
            std::is_same_v<T, send_action_t>
            || std::is_same_v<T, expect_action_t>) {
            resolver.add_scope({
              {
                "params.timeout_ms",
                std::to_string(action.timeout.count()),
              },
            });

            action.transport = resolver.resolve(action.transport);

            if constexpr (std::is_same_v<T, send_action_t>) {
              action.data = resolver.resolve(action.data);
            } else {
              action.pattern = resolver.resolve(action.pattern);
            }
          } else if constexpr (std::is_same_v<T, wait_action_t>) {
            resolver.add_scope({
              {
                "params.time_ms",
                std::to_string(action.duration.count()),
              },
            });
          } else if constexpr (std::is_same_v<T, reset_action_t>) {
            action.method  = resolver.resolve(action.method);
            action.command = command(a_board.reset);
          } else if constexpr (std::is_same_v<T, flash_action_t>) {
            action.firmware = resolver.resolve(action.firmware);
            resolver.add_scope({
              {
                "firmware",
                action.firmware,
              },
            });
            action.command = command(a_board.flasher);
          }
        },
        step.action);
      if (step.on_fail) {
        step.on_fail->message = resolver.resolve(step.on_fail->message);
      }
    } catch (const plan_error_t &e) {
      throw plan_error_t(step.name + ": " + e.what());
    }
  }

  validator_t{}.validate(plan);
  return plan;
}

} // namespace pgtest::plan
