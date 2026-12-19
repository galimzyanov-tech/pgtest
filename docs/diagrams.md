# Архитектура PG Test

[План](PLAN.md) · [Автономная галерея](gallery.html)

Номера схем служат постоянными идентификаторами. Для изменения схемы отредактируйте исходник Mermaid и обновите SVG, блок ниже и галерею.

## 01 · Архитектура ядра

Оба режима CLI используют один и тот же план. Только run открывает оборудование.

[Mermaid](mermaid/01-core.mmd) · [SVG](svg/01-core.svg)

```mermaid
flowchart TD
 A["CLI · validate / run"] --> B["YAML Loader → Validator"]
 B --> C["PlanBuilder → ExecutionPlan"]
 C -->|validate| V["Диагностика"]
 C -->|run| D["TestRunner → StepExecutor"]
 D --> F["Serial / TCP"]
 D --> G["Flash / Reset"]
 D --> H["PluginHost"]
 F --> I["Raw log"]
 D --> J["StepResult → RunResult"]
 J --> K["result.json"] --> L["report.html"]
```

## 02 · Сборка ExecutionPlan

Неизвестный порт в последнем шаге должен остановить подготовку до первого reset.

[Mermaid](mermaid/02-plan.mmd) · [SVG](svg/02-plan.svg)

```mermaid
flowchart LR
 A["board.yaml"] --> L["Loader"]
 B["suite.yaml"] --> L
 C["blocks и limits · 0.3"] -.-> L
 L --> P["PlanBuilder"]
 V["CLI --var"] --> P
 P --> Q{"Все ссылки верны?"}
 Q -->|да| E["ExecutionPlan"] --> R["Runner"]
 Q -->|нет| X["Файл, строка, ключ"]
```

## 03 · Процессные плагины

Плагин сообщает значение и единицу. Ядро проверяет допуск. Диагностика процесса идёт в stderr.

[Mermaid](mermaid/03-plugins.mmd) · [SVG](svg/03-plugins.svg)

```mermaid
flowchart LR
 A["StepExecutor"] --> B["PluginHost"]
 B <-->|JSON-RPC · stdio| C["Python / Go"]
 C --> D["PSU · питание"]
 C --> E["DMM · измерение"]
 C -.-> F["stderr · журнал"]
 B --> G["Ядро · проверка допуска"]
```

## 06 · Сброс и ранний BOOT_OK

Для общего порта требуется команда запроса состояния или другой независимый способ подтвердить загрузку.

[Mermaid](mermaid/06-uart.mmd) · [SVG](svg/06-uart.svg)

```mermaid
sequenceDiagram
 participant R as Runner
 participant U as UART
 participant T as Утилита сброса
 participant D as Плата
 alt Независимый reset
 R->>U: Открыть порт и начать приём
 R->>T: Сбросить плату
 T->>D: Reset
 D-->>U: BO + OT_OK + READY
 U-->>R: BOOT_OK, сохранить остаток
 else Общий COM-порт
 R->>U: Завершить чтение и закрыть
 R->>T: Передать порт утилите
 T->>D: Reset
 T-->>R: Процесс завершён, порт свободен
 R->>U: Открыть повторно
 R->>D: Запросить состояние по UART
 D-->>R: Ответ на запрос
 end
```

## 07 · Остановка и завершение

Ошибка cleanup сохраняется вместе с исходной причиной сбоя. Итоговый PASS разрешён только после успешной записи обязательных артефактов.

[Mermaid](mermaid/07-results.mmd) · [SVG](svg/07-results.svg)

```mermaid
flowchart TD
 A["План проверен"] --> B["Выполнить шаг"]
 B --> C{"Статус"}
 C -->|PASS| D{"Есть ещё шаги?"}
 D -->|да| B
 D -->|нет| F["Cleanup"]
 C -->|FAIL / TIMEOUT / ERROR| E["Остальные шаги → SKIP"]
 B -->|отмена| E
 E --> F
 F --> G["Свести результаты и записать отчёт"]
 G --> H{"Ошибка стенда, отмена или записи?"}
 H -->|да| I["2 · ERROR"]
 H -->|нет| J{"FAIL или TIMEOUT?"}
 J -->|да| K["1 · Изделие не прошло"]
 J -->|нет| L["0 · PASS"]
```

## 08 · Буфер UART

Один абсолютный дедлайн на весь expect. Остаток доступен следующему шагу только в рамках текущего сеанса.

[Mermaid](mermaid/08-buffer.mmd) · [SVG](svg/08-buffer.svg)

```mermaid
flowchart LR
 A["BO"] --> D["RX-буфер"]
 B["OT_"] --> D
 C["OK + READY"] --> D
 D --> E["Найден BOOT_OK"]
 E --> F["Шаг завершён"]
 E --> G["READY остаётся в буфере"]
```

