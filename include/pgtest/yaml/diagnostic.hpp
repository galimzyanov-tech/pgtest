// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <filesystem>
#include <string>

namespace pgtest::yaml {

// @TODO(galimzyanov, 19/12/26): Добавить вывод диагностической информации в
// случае ошибок/предупреждений. Для этого возможно использовать
// YAML::Node::Mark().
struct diagnostic_t {
  std::filesystem::path file;

  std::size_t line;
  std::size_t column;

  std::string key;
  std::string message;
};

} // namespace pgtest::yaml
