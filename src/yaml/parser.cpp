// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#include "pgtest/yaml/parser.hpp"

#include <algorithm>
#include <charconv>
#include <fstream>
#include <initializer_list>
#include <set>
#include <string_view>

#include "pgtest/core/constants.hpp"
#include "pgtest/core/types.hpp"
#include "pgtest/version.hpp"

namespace pgtest::yaml {

[[noreturn]] void
fail(
  file_ref_t         a_file,
  YAML::Mark         a_mark,
  const std::string &a_key,
  const std::string &a_message) {
  throw parse_error_t(
    {a_file,
     static_cast<std::size_t>(a_mark.line + 1),
     static_cast<std::size_t>(a_mark.column + 1),
     a_key,
     a_message});
}

YAML::Node
load_file(file_ref_t a_file) {
  std::ifstream input(a_file);

  if (!input) {
    fail(a_file, YAML::Mark::null_mark(), "$", "Cannot open file");
  }

  return load_stream(input, a_file);
}

YAML::Node
load_stream(std::istream &a_stream, file_ref_t a_file) {
  std::string content;
  std::string line;

  YAML::Mark mark;

  while (std::getline(a_stream, line)) {
    const auto tab = line.find('\t');
    if (tab != std::string::npos) {
      mark.column = static_cast<int>(tab);
      fail(a_file, mark, "$", "Tab character is forbidden");
    }
    content += line + '\n';
    ++mark.line;
  }

  if (a_stream.bad()) {
    fail(a_file, mark, "$", "Read error");
  }

  try {
    return YAML::Load(content);
  } catch (const YAML::Exception &e) {
    fail(a_file, e.mark, "$", e.msg);
  }
}

namespace {

using keys_t = std::initializer_list<std::string_view>;

void
fields(node_ref_t a_node, file_ref_t a_file, keys_t a_allowed) {
  if (!a_node.IsMap()) {
    fail(a_file, a_node.Mark(), "$", "Expected a mapping");
  }

  std::set<std::string> seen;
  for (const auto &entry : a_node) {
    const auto &key = entry.first;
    if (!key.IsScalar()) {
      fail(a_file, key.Mark(), "$", "Expected scalar key");
    }

    const auto &name = key.Scalar();
    if (!seen.insert(name).second) {
      fail(a_file, key.Mark(), name, "Duplicate key");
    }

    if (
      a_allowed.size() != 0
      && std::ranges::find(a_allowed, name) == a_allowed.end()) {
      fail(a_file, key.Mark(), name, "Unknown field");
    }
  }
}

std::string
text(node_ref_t a_node, const std::string &a_key, file_ref_t a_file) {
  auto value = required<std::string>(a_node, a_key, a_file);
  if (value.find_first_not_of(" \t\r\n") == std::string::npos) {
    fail(a_file, a_node[a_key].Mark(), a_key, "Empty field");
  }
  return value;
}

milliseconds_t
duration(node_ref_t a_node, const char *ap_key, file_ref_t a_file) {
  const auto value        = text(a_node, ap_key, a_file);
  int        milliseconds = 0;
  const auto end          = value.data() + value.size();
  const auto [ptr, ec]    = std::from_chars(value.data(), end, milliseconds);

  if (ec != std::errc{} || ptr != end || milliseconds <= 0) {
    fail(
      a_file,
      a_node[ap_key].Mark(),
      ap_key,
      "Expected positive integer milliseconds");
  }

  return milliseconds_t{milliseconds};
}

variables_t
variables(node_ref_t a_node, file_ref_t a_file) {
  variables_t result;
  if (!a_node) {
    return result;
  }

  fields(a_node, a_file, {});
  for (const auto &item : a_node) {
    const auto key = item.first.Scalar();
    result[key]    = required<std::string>(a_node, key, a_file);
  }

  return result;
}

} // namespace

metadata_t
parse_metadata(node_ref_t a_node, file_ref_t a_file) {
  metadata_t result;

  result.api_version = required<std::string>(a_node, "api_version", a_file);
  if (result.api_version != PGTEST_YAML_API_VERSION) {
    fail(
      a_file,
      a_node["api_version"].Mark(),
      "api_version",
      "Unsupported API version: " + result.api_version);
  }

  result.id = text(a_node, "id", a_file);

  if (a_node["description"]) {
    result.description = required<std::string>(a_node, "description", a_file);
  }

  return result;
}

action_t
parse_action(node_ref_t a_node, file_ref_t a_file) {
  const auto action = text(a_node, "action", a_file);

  if (action == "expect" || action == "send") {
    const bool  expect = action == "expect";
    const char *p_key  = expect ? "pattern" : "send";
    fields(
      a_node,
      a_file,
      {
        "name",
        "action",
        "on_fail",
        "transport",
        p_key,
        "timeout_ms",
      });

    auto transport = text(a_node, "transport", a_file);
    auto data      = required<std::string>(a_node, p_key, a_file);
    auto timeout   = duration(a_node, "timeout_ms", a_file);

    if (!expect) {
      return send_action_t{transport, data, timeout};
    }

    if (data.empty()) {
      fail(a_file, a_node[p_key].Mark(), p_key, "Empty pattern");
    }

    return expect_action_t{transport, data, timeout};
  }

  if (action == "wait") {
    fields(
      a_node,
      a_file,
      {
        "name",
        "action",
        "on_fail",
        "time_ms",
      });
    return wait_action_t{duration(a_node, "time_ms", a_file)};
  }

  if (action == "reset" || action == "flash") {
    fields(
      a_node,
      a_file,
      {
        "name",
        "action",
        "on_fail",
        "params",
      });
    const auto params = a_node["params"];
    if (!params) {
      fail(a_file, a_node.Mark(), "params", "Missing required field");
    }

    if (action == "reset") {
      fields(params, a_file, {"method"});
      return reset_action_t{text(params, "method", a_file)};
    }

    fields(params, a_file, {"verify"});

    return flash_action_t{
      "{{ board.vars.image }}", required<bool>(params, "verify", a_file)};
  }

  fail(
    a_file, a_node["action"].Mark(), "action", "Unsupported action: " + action);
}

step_t
parse_step(node_ref_t a_node, file_ref_t a_file) {
  step_t step{text(a_node, "name", a_file), parse_action(a_node, a_file)};
  if (const auto hook = a_node["on_fail"]) {
    fields(hook, a_file, {"code", "message"});
    step.on_fail =
      on_fail_t{text(hook, "code", a_file), text(hook, "message", a_file)};
  }
  return step;
}

suite_t
parse_suite(node_ref_t a_node, file_ref_t a_file) {
  fields(
    a_node,
    a_file,
    {"api_version", "id", "description", "environment", "sequence"});

  suite_t suite;
  suite.metadata      = parse_metadata(a_node, a_file);
  suite.environment   = variables(a_node["environment"], a_file);

  const auto sequence = a_node["sequence"];
  if (!sequence || !sequence.IsSequence() || !sequence.size()) {
    fail(
      a_file,
      sequence ? sequence.Mark() : a_node.Mark(),
      "sequence",
      "Expected non-empty sequence");
  }

  std::set<std::string> names;
  for (const auto &item : sequence) {
    auto step = parse_step(item, a_file);
    if (!names.insert(step.name).second) {
      fail(a_file, item["name"].Mark(), "name", "Duplicate step: " + step.name);
    }
    suite.sequence.push_back(std::move(step));
  }

  return suite;
}

board_t
parse_board(node_ref_t a_node, file_ref_t a_file) {
  fields(
    a_node,
    a_file,
    {
      "api_version",
      "id",
      "description",
      "vars",
      "transports",
      "flasher",
      "reset",
    });

  board_t board;
  board.metadata   = parse_metadata(a_node, a_file);
  board.vars       = variables(a_node["vars"], a_file);

  const auto ports = a_node["transports"];
  if (ports) {
    fields(ports, a_file, {});
    for (const auto &item : ports) {
      const auto &port = item.second;

      // @TODO(galimzyanov, 19/12/26): В будущем сделать абстрактную проверку,
      // учитывая, что транспортный интерфейс может быть не только serial
      if (text(port, "type", a_file) != "serial") {
        fail(a_file, port["type"].Mark(), "type", "Expected serial");
      }

      fields(
        port,
        a_file,
        {
          "type",
          "port",
          "baudrate",
          "data_bits",
          "stop_bits",
          "parity",
          "log",
        });

      serial_config_t config;
      config.port = text(port, "port", a_file);

      if (port["baudrate"]) {
        config.baudrate = required<unsigned>(port, "baudrate", a_file);
      }

      if (port["data_bits"]) {
        config.data_bits = required<unsigned>(port, "data_bits", a_file);
      }

      if (port["stop_bits"]) {
        config.stop_bits = required<unsigned>(port, "stop_bits", a_file);
      }

      if (port["parity"]) {
        config.parity = text(port, "parity", a_file);
      }

      if (port["log"]) {
        config.log = required<bool>(port, "log", a_file);
      }

      board.transports.emplace(item.first.Scalar(), config);
    }
  }

  auto command = [&](node_ref_t a_command) -> std::optional<command_config_t> {
    if (!a_command) {
      return std::nullopt;
    }

    fields(a_command, a_file, {"type", "command"});

    if (text(a_command, "type", a_file) != "command") {
      fail(a_file, a_command["type"].Mark(), "type", "Expected command");
    }

    return command_config_t{text(a_command, "command", a_file)};
  };

  board.flasher = command(a_node["flasher"]);
  board.reset   = command(a_node["reset"]);

  return board;
}

} // namespace pgtest::yaml
