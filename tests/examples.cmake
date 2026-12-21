# Copyright 2026 Galimzyanov Kirill
# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.20)

# -----------------------------------------------------------------------------
# Проверка конфигурации через CLI
# -----------------------------------------------------------------------------

function(check_example board suite code expected)

  set(options)

  # Для корректных конфигураций получаем структуру плана.
  if(code EQUAL 0)
    list(APPEND options --dump-plan)
  endif()

  execute_process(
    COMMAND "${PGTEST}" validate ${options}
      --board "examples/boards/${board}.yaml"
      --suite "examples/${suite}.yaml"

    WORKING_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/.."

    RESULT_VARIABLE result
    OUTPUT_VARIABLE out
    ERROR_VARIABLE err

    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_STRIP_TRAILING_WHITESPACE

    TIMEOUT 10
  )

  # Проверка кода завершения процесса.
  if(NOT "${result}" STREQUAL "${code}")
    message(FATAL_ERROR
      "${suite}: exit=${result}, stdout=${out}, stderr=${err}"
    )
  endif()

  if(code EQUAL 0)

    # Извлечение последовательности действий из JSON.
    string(JSON count LENGTH "${out}" sequence)

    math(EXPR last "${count} - 1")

    set(actions "")

    foreach(i RANGE 0 ${last})
      string(JSON action GET "${out}" sequence ${i} action)
      list(APPEND actions "${action}")
    endforeach()

    # Проверка состава и порядка действий.
    if(NOT actions STREQUAL expected OR NOT err STREQUAL "")
      message(FATAL_ERROR
        "${suite}: actions=${actions}, stderr=${err}"
      )
    endif()

  else()

    # Проверка ожидаемой диагностики.
    string(FIND "${err}" "${expected}" pos)

    if(pos EQUAL -1 OR NOT out STREQUAL "")
      message(FATAL_ERROR
        "${suite}: stdout=${out}, stderr=${err}"
      )
    endif()

  endif()

  message(STATUS "OK: ${suite}")

endfunction()

# -----------------------------------------------------------------------------
# Поддерживаемые конфигурации
# -----------------------------------------------------------------------------

check_example(
  demo_board
  suites/factory_smoke
  0
  "reset;expect;send;expect"
)

check_example(
  validation_board
  suites/mvp_smoke
  0
  "flash;reset;expect;wait;send;expect"
)

# -----------------------------------------------------------------------------
# Некорректные конфигурации
# -----------------------------------------------------------------------------

check_example(
  demo_board
  invalid/missing_timeout
  2
  "timeout_ms: Missing required field"
)

check_example(
  demo_board
  invalid/unknown_transport
  2
  "Unknown transport: uart9"
)

# -----------------------------------------------------------------------------
# Неподдерживаемые возможности будущих версий
# -----------------------------------------------------------------------------

check_example(
  demo_board
  drafts/0.3/suites/factory_smoke
  2
  "include: Unknown field"
)
