# Logger

`logger_t` володіє **однією чергою та однією FreeRTOS-задачею**.
Задачі-виробники фільтрують і копіюють повідомлення в чергу; worker послідовно
викликає всі зареєстровані `log_sender_t`. ESP, STM і UART — транспортні
відправники, без власних задач та черг. Повільний вихід затримує інші виходи
цього логера, але виробники не очікують передавання.

## Ініціалізація

```c
#include "volk_core/system/logger.h"
#include "volk_core/system/log_sender_esp.h"

static logger_t logger;

void example(void) {
    logger_task_config_t task = logger_default_task_configuration();
    task.task_name = "app_logger";
    task.task_priority = 1;
    task.task_stack_size = 4096; // Байти на ESP і STM.
    task.queue_capacity = 16;
    const logger_config_t config = {
        .log_sender = log_sender_esp_create(),
        .enable_logs = true,
        .log_level = LOGGER_LOG_LEVEL_LOG,
        .task = &task,
    };
    if (!logger_init(&logger, &config)) {
        return;
    }
    if (!logger_add_log_tag(&logger, "app")) {
        (void)logger_deinit(&logger, portMAX_DELAY);
        return;
    }
    logger_log(&logger, "app", "Queued by logger");
}
```

`.task = NULL` вибирає типові параметри: `logger`, 4096 байтів, пріоритет 1,
16 повідомлень. Структура параметрів копіюється; для назви задачі використовуйте
літерал або рядок, що живе не менше логера. Для кількох виходів задайте
`.log_senders` і `.log_sender_count` (до 4); їх можна поєднувати з `.log_sender`.
Дескриптори копіюються, однакові пари `(send, context)` не дублюються.
Контексти транспортів залишаються власністю застосунку.

На ESP-IDF додайте `logger log_sender_esp` у `REQUIRES`, для окремого UART —
також `log_sender_uart uart_esp`. На STM додайте `system/logger/logger.c`,
обраний транспорт і FreeRTOS. Потрібні динамічні алокації,
`INCLUDE_vTaskDelete`, `INCLUDE_xTaskGetCurrentTaskHandle`,
`INCLUDE_vTaskSuspend = 1` для безстрокового очікування черги.
UART також використовує `vTaskDelay`. Пріоритет можна змінювати через
`vTaskPrioritySet(logger_get_task(&logger), priority)`; не видаляйте й не
призупиняйте worker ззовні.

## Фільтрація та черга

- `enable_logs = false` вимикає приймання нових повідомлень.
- `log_level`: `LOG` пропускає все, `WARNING` — попередження та помилки,
  `ERROR` — лише помилки, `NONE` — нічого.
- Тег обов'язково має бути в дозволеному списку, навіть для помилки.
  Порожній список нічого не пропускає. До 16 тегів, порівняння за вмістом,
  із урахуванням регістру. Дублікати не займають місця; NULL/порожні теги
  для реєстрації відхиляються. Рядок зареєстрованого тегу позичається.
- NULL у повідомленні означає тег `logger` / порожній текст.
- Черга містить копії типу, тегу і тексту. Межі: 63 та 255 байтів плюс `\0`.
  Обрізання байтове, тому може розділити символ UTF-8.
- `logger_try_log(logger, type, tag, text)` повертає `false` для відфільтрованих,
  невалідних повідомлень, повної черги, зупинки або відсутності виходів.
  При переповненні відкидається нове повідомлення для всіх виходів.
- `logger_log/warning/error()` зберігають `void` API, не звітують про втрати.
  Виклики використовують `xQueueSend(..., 0)` без очікування місця чи TX;
  RTOS може витіснити виробника, якщо розбуджений worker має вищий пріоритет.
- Алокації відбуваються при init, не при логуванні. Усі API — лише для задач,
  не ISR. Кілька виробників можуть логувати одночасно за сталої конфігурації.

Зміни тегів, `enable_logs` і рівня серіалізуйте з виробниками. Фільтри діють
під час постановки в чергу; вже прийняті повідомлення обробляються далі.
Для зміни набору відправників зупиніть виробників і успішно виконайте
`logger_flush()` перед `logger_add_log_sender()` / `logger_remove_log_sender()`.
Це також потрібно перед звільненням контексту видаленого відправника.

## Flush, завершення і майбутній Light Sleep

Коли черга порожня, worker блокується на `xQueueReceive(..., portMAX_DELAY)`:
таймера та періодичного опитування в логері немає.

`logger_flush(logger, timeout)` додає FIFO-маркер і очікує завершення всіх
callbacks перед ним, включно з передаванням, яке worker уже почав.
Перевірки лише порожньої черги для цього недостатньо. `timeout` — загальний
бюджет у ticks, `0` — неблокуюча спроба, `portMAX_DELAY` — без обмеження.
Після тайм-ауту повторний виклик завершує той самий pending-маркер; повідомлення,
додані після нього, потребують нового flush. Виклики flush/deinit серіалізуйте.

Для майбутнього ручного Light Sleep:

1. Призупиніть виробників логів і дочекайтеся завершення їхніх поточних викликів.
2. Завершіть попередній pending flush, якщо він був, і виконайте новий
   `logger_flush()`; при тайм-ауті не переходьте до сну.
3. Дочекайтеся фізичного завершення TX засобами обраного драйвера, якщо його
   callback лише буферизує дані. Успішний flush означає завершення callbacks,
   а не гарантію доставки; ESP-консоль може мати власні буфери.
4. Виконайте підготовку периферії й перехід до сну на рівні застосунку.
   Після пробудження відновіть виробників; перестворювати логер не потрібно.

Режим сну тут **не вмикається**. Автоматичний Light Sleep потребує окремого
налаштування PM, tickless idle і врахування периферії та інших задач — див.
[ESP-IDF Power Management](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/system/power_management.html).

Для повного завершення зупиніть виробників і викличте `logger_deinit()`.
Він ставить stop після прийнятих повідомлень, чекає кооперативного завершення
worker і звільняє ресурси. `false` означає повторити пізніше, зберігаючи всі
контексти. Якщо stop ще не вмістився в чергу, логер продовжує працювати.
Після успіху можна звільняти транспорти (`log_sender_uart_deinit(&sender)`).
Не викликайте flush/deinit із worker. Відправники мають скінченно завершувати
callback. Не копіюйте живий `logger_t`; повторний init вимагає успішного deinit.

## Транспорти та міграція

`log_sender_esp_create()` повертає синхронний callback без алокацій. SDK-тег
постійний `volk_core`, модульний тег друкується в тексті, тому кеш ESP-IDF не
зберігає тимчасових адрес черги. `esp_log_level_set("volk_core", ...)` діє
на весь ESP-вихід. Прямі `ESP_LOG*` не проходять через logger.

`log_sender_stm_create()` використовує HAL UART із скінченним тайм-аутом.
`log_sender_uart_create()` ініціалізує окремий порт через `uart_adapter_t`;
передавання/очікування завершення/abort виконуються в задачі логера.
Його `transmit_timeout` — ticks у межах `[1, portMAX_DELAY / 2]`.
Опитування TX віддає процесор на tick лише під час активного передавання.
Не використовуйте цей UART одночасно з консоллю, іншим логером або `uart_t`.
Формат: `[LOG|WARNING|ERROR][tag] text\r\n`.

Окремий RTOS-відправник і factory `*_create_with_config()` видалені:
параметри задачі/черги тепер у `logger_config_t.task`, handle — у
`logger_get_task()`. UART deinit більше не приймає timeout: спочатку завершіть
логер. Власні callbacks реєструйте без RTOS-обгорток; вони повинні спожити
рядки до повернення і не логувати рекурсивно в той самий logger.

Повний приклад двох виходів: [logger_multi](../../../examples/logger_multi/README.md).

## Тести без обладнання

`tests/test_logger.c` перевіряє фільтрацію, теги, реєстрацію виходів та init.
`tests/test_logger_rtos.c` — відкладене виконання в одній задачі, копії рядків,
переповнення, параметри задачі, відмови алокацій, flush/stop, захист від
self-flush/deinit, ESP tag cache та UART busy/timeout/error/recovery.
Mock RTOS детермінований, він не перевіряє реальні між'ядерні перегони.

Тести потребують нативного C-компілятора; команди для самостійного запуску
з кореня VolkCoreEmbedded:

```sh
cmake -S volk_core/system/logger/tests -B build-logger-tests
cmake --build build-logger-tests --config Debug
ctest --test-dir build-logger-tests -C Debug --output-on-failure
```
