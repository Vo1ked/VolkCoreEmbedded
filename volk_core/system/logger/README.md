# Logger

Переносимий логер перевіряє `enable_logs`, рівень повідомлення та список
дозволених тегів **до виклику** `log_sender.send`. Однакові правила діють
для ESP, STM і власних відправників. Одне повідомлення отримують усі
зареєстровані відправники (до `LOGGER_MAXIMUM_LOG_SENDERS_COUNT`, типово 4).
ESP, STM та новий UART-відправник мають FreeRTOS-задачі й незалежні черги.

## Конфігурація

`logger_config_t` містить відправники, прапорець `enable_logs` і мінімальний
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
  Невалідний рівень, порожній набір відправників або невалідний callback
  у масиві відправників повертає `false`; попередній стан залишається чинним.
- Після ініціалізації змінюйте `logger.configuration.enable_logs` і
  `logger.configuration.log_level`; зміни початкової конфігурації не діють.
  Зміни конфігурації, тегів та реєстрації потрібно серіалізувати з логуванням.
  За незмінної конфігурації кілька задач можуть логувати одночасно, якщо
  відправники підтримують конкурентні виклики (RTOS-відправники підтримують).
  Не копіюйте й не переміщуйте ініціалізований `logger_t`.

## Кілька відправників та пріоритети задач

Старе поле `.log_sender` залишається доступним. Для кількох виходів задайте
`.log_senders` і `.log_sender_count`; можна також додати їх до `.log_sender`.
`logger_init()` копіює дескриптори, тому початковий масив може бути локальним.
Контексти відправників мають залишатися доступними. Однакові пари
`(send, context)` реєструються лише один раз.

```c
#include "volk_core/system/log_sender_esp.h"
#include "volk_core/system/log_sender_uart.h"
#include "volk_core/communication/uart_esp.h"

static logger_t logger;
static log_sender_rtos_t console_worker;
static log_sender_uart_t uart_sender;
static uart_esp_context_t uart_hardware;

// Виконується один раз зі startup-задачі; контексти нуль-ініціалізовані.
log_sender_rtos_config_t console_config = log_sender_rtos_default_configuration();
console_config.task_name = "log_console";
console_config.task_priority = 1;
console_config.task_stack_size = 4096; // Байти, також на STM.
console_config.queue_capacity = 16;

log_sender_uart_config_t uart_config = log_sender_uart_default_configuration();
uart_config.adapter = uart_esp_create(&uart_hardware, UART_NUM_1, 17, 18, 512);
uart_config.baud_rate = 115200;
uart_config.task.task_priority = 2;
uart_config.task.queue_capacity = 32;

const log_sender_t senders[] = {
    log_sender_esp_create_with_config(&console_worker, &console_config),
    log_sender_uart_create(&uart_sender, &uart_config),
};
// Перевірте senders[i].send != NULL; при помилці завершіть створені задачі.
const logger_config_t config = {
    .log_senders = senders,
    .log_sender_count = sizeof(senders) / sizeof(senders[0]),
    .enable_logs = true,
    .log_level = LOGGER_LOG_LEVEL_LOG,
};
if (senders[0].send != NULL && senders[1].send != NULL &&
    logger_init(&logger, &config) && logger_add_log_tag(&logger, "app")) {
    logger_log(&logger, "app", "Sent to console and UART");
    vTaskPrioritySet(log_sender_rtos_get_task(&uart_sender.worker), 3);
}
```

Повний приклад із перевіркою помилок —
[examples/logger_multi](../../../examples/logger_multi/README.md).
Для ESP-IDF потрібні `logger log_sender_esp log_sender_uart uart_esp` у `REQUIRES`.

- `logger_add_log_sender()` додає відправник; дублікат повертає `true`.
- `logger_remove_log_sender()` відключає відправник від наступних повідомлень,
  але не зупиняє його задачу і не скасовує вже прийняті повідомлення.
- Після init використовуйте ці функції для реєстрації; поля конфігурації
  відправників не слід змінювати напряму.
- `log_sender_esp_create()` тепер повертає спільну задачу з типовими параметрами,
  створену при першому виклику. Вона живе до завершення програми; викликайте
  factory під час серіалізованої ініціалізації. Для незалежних параметрів і
  керованого життєвого циклу використовуйте `log_sender_esp_create_with_config()`.
  SDK-тег цього виходу — постійний `volk_core`, тег модуля друкується в тексті:
  `volk_core: [uart] message`. Це не дає кешу ESP-IDF зберігати вказівники на
  тимчасові рядки черги. `esp_log_level_set("volk_core", ...)` керує всім
  ESP-виходом; фільтрація модульних тегів залишається у logger.
- `log_sender_stm_create_with_config()` налаштовує задачу для наявного STM
  HAL-виходу. Контекст потрібно нуль-ініціалізувати; задайте UART handle і
  скінченний `timeout_milliseconds` (не `HAL_MAX_DELAY`).

## Неблокуюча черга й UART

Виклик логування виконує фільтрацію, копіювання та `xQueueSend(..., 0)` для
кожного відправника: не очікує вільного місця чи передавання. Повільний вихід
не затримує обробку черг інших виходів. RTOS усе ще може витіснити задачу
виклику, якщо розбуджений відправник має вищий пріоритет.

Черга зберігає тип, тег і текст **за значенням**, без heap-алокацій у викликах
логування. Тег обрізається до 63 байтів, текст — до 255 байтів, з `\0` у кінці;
це байтове обрізання може розділити UTF-8 символ. Повна черга відкидає нове
повідомлення лише для цього виходу, зберігаючи порядок уже прийнятих.
`log_sender_rtos_try_send()` повертає `false`, якщо повідомлення не прийняте;
звичайні `logger_log/warning/error()` залишаються `void` і втрат не звітують.
Доставка та відсутність втрат не гарантуються. API призначений для задач,
не для ISR. Черга й стек виділяються під час створення задачі.

Новий `log_sender_uart` працює через `uart_adapter_t` (`uart_esp_create()` або
`uart_stm_create()`) і володіє окремим UART. Формат:
`[LOG|WARNING|ERROR][tag] text\r\n`. Не використовуйте цей порт одночасно для
`uart_t`, консолі або прямих викликів драйвера. Відправник не викликає logger
для власної діагностики, тому немає рекурсивного логування передач.

`transmit_timeout` задається в RTOS ticks. Під час очікування TX задача
віддає процесор через `vTaskDelay(1)`; при помилці або тайм-ауті викликає
`abort_transmit`, відкидає поточне повідомлення та переходить до наступного.
Дані залишаються доступними адаптеру до завершення або abort.
Частково передані байти можуть лишитися на лінії. Приклад використовує
UART1, TX GPIO17, RX GPIO18; перевірте призначення пінів своєї плати.

Для власного синхронного callback використовуйте `log_sender_rtos_init()`
і передайте в logger результат `log_sender_rtos_create()`. Сам logger
залишається переносимим C: якщо передати йому звичайний синхронний callback
без RTOS-обгортки, він виконається в задачі виклику.

## Завершення задач

Спочатку зупиніть виробників логів і викличте `logger_remove_log_sender()`.
Потім для ESP/STM/власного виходу викликайте `log_sender_rtos_deinit()`,
для UART — `log_sender_uart_deinit()`. `timeout` тут у ticks, значення 0
дає неблокуючу спробу. Функція ставить stop після прийнятих повідомлень;
`false` означає повторити пізніше, зберігаючи всі контексти доступними.
Після початку зупинки нові повідомлення відхиляються. Поки stop не вдалося
додати через повну чергу, задача продовжує звичайну роботу.

Задача завершується сама після обробки черги; примусового `vTaskDelete(handle)`
немає. Не завершуйте задачу зовні і не викликайте deinit із її callback.
Власний callback повинен скінченно завершуватись. UART shutdown виконується
лише після завершення worker; при помилці shutdown можна повторити deinit.

На STM потрібно додати `log_sender_rtos.c` і FreeRTOS до проєкту; увімкнути
динамічні алокації, `INCLUDE_vTaskDelete`, `INCLUDE_vTaskDelay` та
`INCLUDE_xTaskGetCurrentTaskHandle`. Для зміни пріоритету також потрібен
`INCLUDE_vTaskPrioritySet`. `task_stack_size` задається в байтах; обгортка
переводить їх у слова на звичайному FreeRTOS, бо
[ESP-IDF задає стек у байтах](https://docs.espressif.com/projects/esp-idf/en/v5.5/esp32/api-reference/system/freertos_idf.html).

Стару ініціалізацію лише з `.log_sender` потрібно доповнити
`.enable_logs = true`, потрібним рівнем і реєстрацією тегів. Приклади
репозиторію вже використовують нову конфігурацію. Прямі виклики `ESP_LOG*`
не проходять через цей логер.

## Тести без обладнання

`tests/test_logger.c` використовує відправник, що записує виклики, та
перевіряє рівні (включно з `NONE`), увімкнення/вимкнення, теги, місткість,
повторну ініціалізацію, кілька виходів та невалідні аргументи.
`test_log_sender_rtos.c` із детермінованим mock RTOS перевіряє відкладений
callback, копії рядків, незалежність черг, переповнення, параметри задач,
відмови алокацій, завершення задач і UART busy/timeout/error/recovery.
Ці тести не замінюють перевірку реального планувальника й обладнання.
Потрібен нативний компілятор C.
З кореня VolkCoreEmbedded:

```sh
cmake -S volk_core/system/logger/tests -B build-logger-tests
cmake --build build-logger-tests --config Debug
ctest --test-dir build-logger-tests -C Debug --output-on-failure
```
