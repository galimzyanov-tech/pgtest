// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <filesystem>
#include <string>

namespace pgtest::yaml {

struct diagnostic_t {
  std::filesystem::path file;

  std::size_t line;
  std::size_t column;

  std::string key;
  std::string message;
};

class parse_error_t : public std::runtime_error {
public:
  explicit parse_error_t(diagnostic_t a_info)
      : std::runtime_error(
          a_info.file.string() + ":" + std::to_string(a_info.line) + ":"
          + std::to_string(a_info.column) + ": " + a_info.key + ": "
          + a_info.message),
        info(std::move(a_info)) {}

  diagnostic_t info;
};

} // namespace pgtest::yaml
