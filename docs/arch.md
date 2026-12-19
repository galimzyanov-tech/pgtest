# PG Test — Архитектурный план v2

## 1. Цель документа

Определяет архитектуру PG Test: слои, контракты между ними, структуру репозитория
и порядок появления фич. Основан на MVP-плане с учётом принятых решений:
ядро на C++, плагины — процессные (языко-нейтральные), единый канонический
YAML-формат, разделение «лимитов» и «логики».

## 2. Журнал решений (ADR)

| ID  | Решение                                                                       | Обоснование                                                                                      | Альтернатива                          |
| --- | ----------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------ | ------------------------------------- |
| A1  | Ядро — C++20, сборка CMake                                                    | опыт автора; дистрибуция одним бинарником без рантайма; культура embedded                        | Python (отложен)                      |
| A2  | Плагины — out-of-process (JSON-RPC над stdio)                                 | язык плагина не зависит от ядра (Python/Go/bash); крах плагина не роняет runner; нет проблем ABI | embedding pybind11 (отложен)          |
| A3  | YAML — единый dialect, один формат плана                                      | устраняет расхождение черновиков fct_full и sw_validation; условие для валидатора и schema       | два формата (отвергнуто)              |
| A4  | Числа не живут в планах — все допуски в limits/                               | технологии правят цифры, не трогая логику; сценарий не форкается на ревизии                      | числа в планах (отвергнуто)           |
| A5  | Статусы PASS/FAIL/SKIP/ERROR/TIMEOUT; exit codes 0/1/2                        | один словарь на весь продукт; ERROR информативнее EXCEPTION                                      | EXCEPTION (отвергнуто)                |
| A6  | Версия прошивки читается через интерфейс связи; JTAG-чтение памяти — резерв   | адрес структуры версии хрупок между сборками                                                     | version_address (отложено)            |
| A7  | Приборы (PSU/DMM/реле/CAN) — только через процессные плагины                  | ядро не знает о приборах; масштабирование через адаптеры                                         | встроенная поддержка (отвергнуто)     |
| A8  | Таймауты — только host-time («не дольше N»); точное время событий — из стенда | готовность к HIL без ломки формата                                                               | обещание rig-time в ядре (отвергнуто) |
| A9  | HTML-отчёт генерируется из того же JSON, что сохраняется как артефакт         | единый источник формата                                                                          | два генератора (отвергнуто)           |
| A10 | Дистрибуция — переносимый бандл, не один exe                                  | предсказуемость, offline-установка для закрытых контуров                                         | самораспаковка                        |

## 3. Слои системы

    CLI (pgtest run / validate / report / list-boards)
    Ядро (C++17)
      - загрузка и валидация YAML (yaml-cpp)
      - планировщик: sequence -> steps, depends_on, cleanup
      - подстановки (board, limits, vars)
      - StepExecutor: вызов адаптеров / плагинов
      - сборка StepResult, агрегация в RunResult
    Adapter API (внутренний, C++)
      Transport | Flasher | Reset | StepPlugin
    Plugin bridge (процессный)
      spawn process <-> JSON-RPC over stdio <-> Plugin SDK (PyPI)
    Адаптеры: serial, command_flasher, command_reset, shell_step
      (резерв: psu, dmm, can_adapter)

## 4. Структура репозитория

    /pgtest
        CMakeLists.txt
        conanfile.txt
        .git*/workflows/          # CI/CD
        LICENSE                   # Apache-2.0
        NOTICE
        THIRD-PARTY-NOTICES       # сторонние компоненты
        src/
            core/                 # runner, планировщик, подстановки, статусы
            yaml/                 # загрузка, валидация, schema-проверка
            adapters/             # serial, command_flasher, command_reset, shell_step
            plugin/               # rpc.h, process_host
            report/               # json_report, templates (mustache)
        schemas/                  # JSON Schema: suite, board, limits
        examples/                 # boards/, suites/
        tests/                    # GoogleTest или Catch2
        docs/
            yaml_spec.md          # канонический формат
            plugin_contract.md    # JSON-RPC контракт плагина
            roadmap.md            # план фич
