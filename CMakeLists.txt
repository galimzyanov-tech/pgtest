# Copyright 2026 Galimzyanov Kirill
# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.20)

project(pgtest
  VERSION 0.1.0
  LANGUAGES CXX
)

# -----------------------------------------------------------------------------
# Используемые директории
# -----------------------------------------------------------------------------

set(PGTEST_SOURCE_DIR ${CMAKE_SOURCE_DIR}/src)
set(PGTEST_INCLUDE_DIR ${CMAKE_SOURCE_DIR}/include)
set(PGTEST_TESTS_DIR ${CMAKE_SOURCE_DIR}/tests)
set(PGTEST_3RDPARTY_DIR ${CMAKE_SOURCE_DIR}/3rdparty)

# -----------------------------------------------------------------------------
# Параметры сборки
# -----------------------------------------------------------------------------

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_MODULE_STD OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# -----------------------------------------------------------------------------
# Конфигурация файлов
# -----------------------------------------------------------------------------

configure_file(
  ${PGTEST_INCLUDE_DIR}/pgtest/version.hpp.in
  ${CMAKE_BINARY_DIR}/generated/pgtest/version.hpp
  @ONLY
)

# -----------------------------------------------------------------------------
# Исполняемый файл pgtest (cli)
# -----------------------------------------------------------------------------

file(GLOB_RECURSE _SOURCES CONFIGURE_DEPENDS
  ${PGTEST_SOURCE_DIR}/*.cpp
)

add_executable(pgtest ${_SOURCES})

target_include_directories(pgtest
  PRIVATE
    ${PGTEST_INCLUDE_DIR}
    ${CMAKE_BINARY_DIR}/generated
)

# -----------------------------------------------------------------------------
# Зависимости
# -----------------------------------------------------------------------------

find_package(Threads REQUIRED)
find_package(yaml-cpp CONFIG REQUIRED)
find_package(CLI11 CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(asio CONFIG REQUIRED)
find_package(Boost CONFIG REQUIRED)
find_package(kainjow_mustache CONFIG REQUIRED)

target_link_libraries(pgtest
  PRIVATE
    Threads::Threads
    yaml-cpp::yaml-cpp
    CLI11::CLI11
    nlohmann_json::nlohmann_json
    asio::asio
    Boost::headers
    kainjow_mustache::kainjow_mustache
)

# -----------------------------------------------------------------------------
# Тесты
# -----------------------------------------------------------------------------

include(CTest)

if(BUILD_TESTING)
  find_package(Catch2 3 CONFIG REQUIRED)

  file(GLOB_RECURSE _TESTS_SOURCES CONFIGURE_DEPENDS
    ${PGTEST_TESTS_DIR}/*.cpp
    ${PGTEST_SOURCE_DIR}/*.cpp
  )
  list(FILTER _TESTS_SOURCES EXCLUDE REGEX "${PGTEST_SOURCE_DIR}/main\\.cpp$")

  add_executable(pgtest_tests ${_TESTS_SOURCES})

  target_include_directories(pgtest_tests
  PRIVATE
    ${PGTEST_INCLUDE_DIR}
    ${CMAKE_BINARY_DIR}/generated
)

  target_link_libraries(pgtest_tests
    PRIVATE
      Threads::Threads
      yaml-cpp::yaml-cpp
      CLI11::CLI11
      nlohmann_json::nlohmann_json
      asio::asio
      Boost::headers
      kainjow_mustache::kainjow_mustache
      Catch2::Catch2WithMain
  )

  include(Catch)
  catch_discover_tests(pgtest_tests)

  # ---------------------------------------------------------------------------
  # Интеграционная проверка примеров конфигураций
  # ---------------------------------------------------------------------------

  add_test(
    NAME examples.validate

    COMMAND "${CMAKE_COMMAND}"
      "-DPGTEST=$<TARGET_FILE:pgtest>"
      -P "${PGTEST_TESTS_DIR}/examples.cmake"
  )

endif()
# -----------------------------------------------------------------------------
# Установка проекта
# -----------------------------------------------------------------------------

install(
  TARGETS pgtest
  RUNTIME DESTINATION bin
)

