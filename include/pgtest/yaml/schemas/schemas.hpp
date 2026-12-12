// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <string>

#include <yaml-cpp/yaml.h>

class schema_base_t {
public:
  schema_base_t(YAML::Node node);
  schema_base_t(
    std::string api_version,
    std::string id,
    std::string description);

  std::string
  get_api_version() const;

  std::string
  get_id() const;

  std::string
  get_description() const;

private:
  std::string m_api_version;
  std::string m_id;
  std::string m_description;
};

class schema_board_t : public schema_base_t {
private:
};

class schema_suite_t : public schema_base_t {};

class schema_limit_t : public schema_base_t {};

class schema_block_t : public schema_base_t {};
