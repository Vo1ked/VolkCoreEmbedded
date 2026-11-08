# Logger

Переносимий логер перевіряє `enable_logs`, рівень повідомлення та список
дозволених тегів **до виклику** `log_sender.send`. Однакові правила діють
для ESP, STM і власних відправників.

## Конфігурація

`logger_config_t` містить відправник, прапорець `enable_logs` і мінімальний
рівень `log_level` типу `logger_log_level_t`:

| Рівень | Повідомлення, що проходять фільтр рівня |
| --- | --- |
| `LOGGER_LOG_LEVEL_LOG` | Звичайні логи, попередження та помилки. |
| `LOGGER_LOG_LEVEL_WARNING` | Попередження та помилки. |
| `LOGGER_LOG_LEVEL_ERROR` | Лише помилки. |
| `LOGGER_LOG_LEVEL_NONE` | Жодні повідомлення. |

`enable_logs = false` також вимикає всі повідомлення, зберігаючи вибраний
рівень і теги. Тег має бути дозволений навіть для помилок. Порожній список
тегів не пропускає жодного повідомлення.

```c
#include "volk_core/system/logger.h"
#include "volk_core/system/log_sender_esp.h"

static logger_t logger;

void example(void) {
    const logger_config_t configuration = {
        .log_sender = log_sender_esp_create(),
        .enable_logs = true,
        .log_level = LOGGER_LOG_LEVEL_WARNING,
    };
    if (!logger_init(&logger, &configuration) ||
        !logger_add_log_tag(&logger, "uart") ||
        !logger_add_log_tag(&logger, "i2c")) {
        return;
    }

    logger_log(&logger, "uart", "Hidden by level");
    logger_warning(&logger, "uart", "Sent");
    logger_error(&logger, "spi", "Hidden by tag");

    logger_remove_log_tag(&logger, "uart");
    logger_error(&logger, "uart", "Tag no longer allowed");

    logger.configuration.log_level = LOGGER_LOG_LEVEL_NONE;
    logger_error(&logger, "i2c", "All logs disabled");
    logger.configuration.log_level = LOGGER_LOG_LEVEL_ERROR;
    logger.configuration.enable_logs = false; // Temporary pause.
    logger.configuration.enable_logs = true;  // Resume with ERROR level.
}
```

Для логів іншого модуля передайте йому `&logger`, увімкніть його власний
`enable_logs` і додайте його тег до логера. Поточні теги: `uart`, `i2c`,
`spi`, `web`, `button`, `async_delay`, `blink`, `rts_ds1307`,
`memory_at24c32e`, `oled_SSD1306`, `climate_bme280`.

## Теги та життєвий цикл

- `logger_add_log_tag()` додає тег; повторне додавання повертає `true`
  і не займає ще одного місця.
- `logger_remove_log_tag()` видаляє тег; відсутній тег повертає `false`.
- Порівняння точне, за вмістом рядка, з урахуванням регістру.
- `NULL` і порожні теги для додавання/видалення відхиляються.
- Список містить до `LOGGER_MAXIMUM_LOG_TAGS_COUNT` (16) тегів без heap.
  Додавання нового тегу до повного списку повертає `false`.
- Рядки тегів не копіюються. Зберігайте їх незмінними й доступними до
  видалення або повторної ініціалізації логера; зручно використовувати
  літерали рядків. Повторне додавання зберігає початковий вказівник.
- `NULL` у повідомленні замінюється тегом `"logger"`; його теж потрібно
  додати до списку. `NULL` замість тексту надсилається як порожній рядок.
- Успішний `logger_init()` копіює конфігурацію та очищає список тегів.
  Невалідний рівень або відсутній callback відправника повертає `false`.
- Після ініціалізації змінюйте `logger.configuration.enable_logs` і
  `logger.configuration.log_level`; зміни початкової конфігурації не діють.
  Виклики логера та зміни конфігурації потрібно серіалізувати зовні.

Стару ініціалізацію лише з `.log_sender` потрібно доповнити
`.enable_logs = true`, потрібним рівнем і реєстрацією тегів. Приклади
репозиторію вже використовують нову конфігурацію. Прямі виклики `ESP_LOG*`
не проходять через цей логер.

## Тести без обладнання

`tests/test_logger.c` використовує відправник, що записує виклики, та
перевіряє рівні (включно з `NONE`), увімкнення/вимкнення, теги, місткість,
повторну ініціалізацію та невалідні аргументи. Потрібен нативний компілятор C.
З кореня VolkCoreEmbedded:

```sh
cmake -S volk_core/system/logger/tests -B build-logger-tests
cmake --build build-logger-tests --config Debug
ctest --test-dir build-logger-tests -C Debug --output-on-failure
```
