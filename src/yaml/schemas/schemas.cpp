// Copyright 2026 Galimzyanov Kirill
// SPDX-License-Identifier: Apache-2.0

#include "pgtest/yaml/schemas/schemas.hpp"

#include <cassert>
#include <stdexcept>

#include "pgtest/core/types.hpp"

schema_base_t::schema_base_t(YAML::Node node) {
  if (!node["api_version"]) {
    std::runtime_error("There is not defined `api_version` in YAML Node!");
  }
  m_api_version = node["api_version"].as<std::string>();
  assert(m_api_version == std::string(PGTEST_API_VERSION));

  if (!node["id"]) {
    std::runtime_error("There is not defined `id` in YAML Node!");
  }
  m_id = node["id"].as<std::string>();

  if (node["description"]) {
    m_description = node["description"].as<std::string>();
  }
}

schema_base_t::schema_base_t(
  std::string api_version,
  std::string id,
  std::string description)
    : m_api_version(api_version),
      m_id(id),
      m_description(description) {
  assert(m_api_version == std::string(PGTEST_API_VERSION));
}

std::string
schema_base_t::get_api_version() const {
  return m_api_version;
}

std::string
schema_base_t::get_id() const {
  return m_id;
}

std::string
schema_base_t::get_description() const {
  return m_description;
}
