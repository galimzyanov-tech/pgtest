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

find_package(yaml-cpp CONFIG REQUIRED)
target_link_libraries(pgtest
  PRIVATE
    yaml-cpp::yaml-cpp
)

# -----------------------------------------------------------------------------
# Тесты
# -----------------------------------------------------------------------------

include(CTest)

if(BUILD_TESTING)
  file(GLOB_RECURSE _TESTS_SOURCES CONFIGURE_DEPENDS
    ${PGTEST_TESTS_DIR}/*.cpp
  )

  add_executable(pgtest_tests ${_TESTS_SOURCES})

  target_link_libraries(pgtest_tests
    PRIVATE
      yaml-cpp::yaml-cpp
  )
endif()

# -----------------------------------------------------------------------------
# Установка проекта
# -----------------------------------------------------------------------------

install(
  TARGETS pgtest
  RUNTIME DESTINATION bin
)

