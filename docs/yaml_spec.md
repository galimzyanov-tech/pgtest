# PG Test — Спецификация YAML-формата

## 1. Принципы

1. **Один dialect.** Единый формат планов/бордов/лимитов; параллельные
   форматы запрещены.
2. **Числа отделены от логики.** В планах нет допусков и магических чисел,
   кроме явно разрешённых (таймауты, счётчики повторов, значения для
   управления, помеченные как `ctrl`).
3. **Единицы строгие.** Число и единица — разные поля; сравнение выполняет
   ядро, а не конвертация строк.
4. **Только пробелы.** Табуляция в YAML-файлах запрещена.
5. **Подстановки единые.** Ссылки на любые значения — синтаксис
   `{{ path.to.value }}` в двойных кавычках.
6. **Порядок важен.** Последовательность выполнения наследуется от порядка
   элементов `sequence`. Явные зависимости — только для нестандартных
   переходов.

## 2. Структура каталогов

    /project
        boards/
            demo_board.yaml      # плата: порты, алиасы, полярность reset
        suites/
            factory_smoke.yaml   # сценарий(ы)
        blocks/
            power_up_default.yaml
        limits/
            demo_board.rev_A.yaml

Система `products/ + firmware_repo/ + profiles/` (производственный контур)
зарезервирована под v1.0 — см. roadmap.

## 3. board.yaml

```yaml
# /boards/demo_board.yaml
api_version: "0.1"
board_id: "demo_board"
description: "Демо-плата PG Test"

transports:
  uart0:
    type: serial
    port: "COM7" # или /dev/ttyUSB0; переопределяется profile-ом
    baudrate: 115200
    data_bits: 8
    parity: "none"
    stop_bits: 1
    log: true # писать raw-лог

flasher:
  type: command
  command: "stm32flash -w {{ firmware }} -v {{ port }}"

reset:
  type: command
  command: "stm32flash -R {{ port }}"

vars: # значения по умолчанию, переопределяются CLI
  image: "demo_board_v1.0.bin"
  expected_version: "1.0.0"
```

## 4. suite.yaml

```yaml
# /suites/factory_smoke.yaml
api_version: "0.1"
suite_id: "factory_smoke"
description: "Приёмочный дымовой тест демо-платы"

environment:
  uart_baud: 115200

include:
  - "../blocks/power_up_default.yaml"

sequence:
  - name: "Сброс платы"
    action: reset
    params:
      method: "command"

  - name: "Проверка загрузки"
    action: expect
    transport: "uart0"
    pattern: "BOOT_OK"
    timeout_ms: 3000
    on_fail:
      code: no_match
      message: "Плата не сообщила о загрузке за {{ params.timeout_ms }} мс"

  - name: "Проверка версии прошивки"
    action: send
    transport: "uart0"
    send: "version\n"
  - name: "Ответ версии"
    action: expect
    transport: "uart0"
    pattern: "FW v{{ board.vars.expected_version }}"
    timeout_ms: 1000
    on_fail:
      code: no_match
      message: "Версия не совпала; ожидается {{ board.vars.expected_version }}"
```

## 5. Правила для шагов

| Поле       | Тип    | Обязательное    | Примечание                        |
| ---------- | ------ | --------------- | --------------------------------- |
| name       | string | да              | человекочитаемое имя              |
| action     | enum   | да              | см. §6                            |
| transport  | string | для uart-шагов  | ссылка на transports              |
| pattern    | string | для expect      | подстановки разрешены             |
| timeout_ms | int    | для expect/send | Максимальное ожидание, строго > 0 |
| time_ms    | int    | для wait        | Минимальная задержка, строго > 0  |
| on_fail    | map    | нет             | `{ code: enum, message: string }` |
| params     | map    | по действию     | не содержит допусков              |

## 6. Реестр действий (MVP)

| action             | Статус         | Параметры                                   |
| ------------------ | -------------- | ------------------------------------------- |
| reset              | есть           | method: command                             |
| send               | есть           | transport, send                             |
| expect             | есть           | transport, pattern, timeout_ms              |
| wait               | есть           | time_ms (нижняя граница)                    |
| flash              | есть           | файл из board.vars.image, verify            |
| shell              | есть           | произвольная команда; результат — exit code |
| plugin             | есть           | adapter: имя процессного плагина; op: метод |
| measure_resistance | резерв (v0.5+) | alias, limits: {{ limits.… }}               |
| psu_set / dmm_read | резерв (v0.5+) | через plugin                                |
| can\_\*            | резерв (v0.5+) | через plugin                                |

## 7. Числа и единицы — правила

1. В плане допустимы только: `timeout_ms`, `time_ms`, счётчики повторов и
   значения, помеченные `unit`-полем как `ctrl` (управление, без допуска).
2. Допуски — только в `limits/`:

```yaml
# /limits/demo_board.rev_A.yaml
api_version: "0.1"
board_id: "demo_board"
revision: "A"
limits:
  vcc_main:
    value: 3.3
    unit: "V"
    tolerance_pct: 5
  short_to_gnd:
    min: 500
    unit: "kOhm"
    max: .inf # бесконечность — литералом .inf, не строкой
  pwm_freq:
    value: 1000
    unit: "Hz"
    tolerance_pct: 5
```

3. Единица фиксирована в схеме (перечень: V, A, Ohm, kOhm, Hz, ms, %, C,
   byte). Конвертация не выполняется.
4. Допуск задаётся `tolerance_pct` или `tolerance_abs` — ровно один из них.

## 8. Подстановки

1. Синтаксис: `"{{ path.to.value }}"` — только внутри кавычек.
2. Области видимости (приоритет возрастает):
   `defaults (board.vars) < suite.environment < CLI (--var)`.
3. Ссылки на лимиты — всегда через `{{ limits.… }}`; загрузчик подставляет
   объект limit целиком, executor выполняет сравнение.
4. Подстановка не выполняет вычислений и конкатенаций чисел.

## 9. blocks/ — переиспользуемые секвенции

Файл содержит `sequence` и опционально локальные `vars`; включается через
`include:`. Вложенность include — не глубже 2. Циклические включения — ошибка
валидации.

```yaml
# /blocks/power_up_default.yaml
api_version: "0.1"
block_id: "power_up_default"
sequence:
  - name: "Подача питания"
    action: plugin
    params:
      adapter: "psu"
      op: "set"
      channel: "VCC_MAIN"
      value: 3.3
      unit: "V"
      mode: "ctrl"
```

## 10. on_fail — правила

1. `code` — значение из закрытого enum.
2. `message` — шаблон с подстановками; отображается оператору.
3. Если on_fail не задан, применяются системные сообщения по коду.

## 11. Валидация (чек-лист executor'а)

1. `api_version` присутствует и поддерживается.
2. Все ссылки `{{ … }}` разрешаются в области видимости.
3. `action` входит в реестр; параметры соответствуют схеме действия.
4. Числа с единицами — только в разрешённых местах (§7).
5. Табуляция отсутствует.
6. `depends_on` ссылается на существующие шаги и не образует циклов.
7. Все `include` существуют, без циклов, глубина ≤ 2.
8. Дубликаты `name` внутри одного `sequence` — ошибка.

## 12. Матрица зарезервированных полей (на будущее)

| Поле                                | Появится | Примечание                       |
| ----------------------------------- | -------- | -------------------------------- |
| limits.<key>.tolerance_pct/abs      | 0.3      | допуск из limits                 |
| suite.on_pass / on_fail (глобально) | 0.3      | пост-обработка                   |
| environment.rig_time_zone           | 0.5      | HIL                              |
| steps[].capture_signals             | 0.5      | HIL                              |
| steps[].inject_fault                | 0.5      | HIL                              |
| product_id / station_id             | 1.0      | производственный контур          |
| profiles.station\_\*.yaml           | 1.0      | маппинг алиасов на железо стойки |

## 13. Что остаётся вне языка (осознанно)

1. Циклы и ветвления внутри DSL — только через `depends_on` и уровни `skip if`;
   полноценные вычисления — в плагинах.
2. JTAG-чтение памяти как основной способ получения версии — запрещено (A6);
   допускается как резервный шаг диагностики.
3. Прямые адреса/регистры в планах — запрещены; доступ только через плагины.
