# Web

Платформонезалежний асинхронний HTTP-клієнт C для GET та POST. Модулі
застосунку залежать від `web.h`; конкретна реалізація передається через
`web_adapter_t`, як у модулі UART. Спільний модуль не використовує ESP-IDF
і не виділяє динамічної пам'яті.

## Структура та залежності

- `communication/web`: запити, результати, доставка callback, необов'язковий logger.
- `communication/web_esp`: HTTP(S) через ESP-IDF, фонова задача та підключення Wi-Fi.
- `include/volk_core/communication/web.h`: публічний переносимий контракт.
- `include/volk_core/communication/web_esp.h`: конфігурація ESP-адаптера.

У головному `CMakeLists.txt` підключіть `volk_core.cmake` перед `project.cmake`
та задайте `set(COMPONENTS main)`, як в інших прикладах бібліотеки.
У компоненті застосунку достатньо `REQUIRES web web_esp`. Модулю, який лише
надсилає запити через отриманий `web_t *`, потрібен тільки `REQUIRES web`.

## Використання

```c
#include "volk_core/communication/web.h"
#include "volk_core/communication/web_esp.h"

static web_t web;
static web_esp_context_t esp_context;
static uint8_t rx[2048];

static void on_response(void *context, void *arg) {
    const web_response_t *response = arg;
    /* response->result: результат обміну; status_code: HTTP-код.
       response->body має рівно body_size байтів, без завершального '\0'.
       Для збереження після callback потрібно скопіювати дані. */
    (void)context;
    (void)response;
}

/* Фрагмент ініціалізації: перевіряйте результат кожної операції. */
static web_result_t start_web(void) {
    web_esp_config_t network = web_esp_default_configuration();
    network.connection_type = WEB_ESP_CONNECTION_WIFI_STA;
    network.wifi_ssid = "my-network";
    network.wifi_password = "my-password";

    web_setup_t setup = web_default_configuration(web_esp_create(&esp_context, &network));
    setup.rx_buffer = rx;
    setup.rx_buffer_capacity = sizeof(rx);
    web_result_t result = web_init(&web, &setup);
    if (result != WEB_RESULT_OK) {
        return result;
    }
    const web_request_t request = {
        .url = "https://example.com/",
        .on_complete = on_response,
    };
    return web_get(&web, &request);
}

/* У головному циклі: web_process(&web); */
```

Для POST використовується та сама `web_request_t` із `body` та `body_size`.
Тіло може бути бінарним. Типово ESP-адаптер задає `application/octet-stream`;
для JSON передайте заголовок `{"Content-Type", "application/json"}` через
`headers` та `header_count`. `username` і `password` запиту задають HTTP Basic
авторизацію; це окремі дані від SSID та пароля Wi-Fi. Передавайте їх через HTTPS.

`web_get()`/`web_post()` повертають `OK`, коли запит прийнято. Це ще не відповідь
сервера. На кожний прийнятий запит припадає рівно один `on_complete`, якщо він
заданий. Негайна відмова, наприклад `BUSY`, callback не створює. `on_complete`
можна не задавати: результат буде доступний із `web_process()` та
`web_get_last_error()`, тіло відповіді доставляється тільки через callback.

Один екземпляр обробляє один запит. Інші запити отримують `BUSY`; черги та
автоматичних повторних POST немає. Можна створити кілька незалежних `web_t`;
для спільного Wi-Fi лише один адаптер володіє мережею, інші використовують
`WEB_ESP_CONNECTION_EXISTING`.

## Пам'ять, задача власника та завершення

Нуль-ініціалізуйте `web_t` і контекст адаптера. Усі публічні функції викликає
одна задача. `web_process()` виконує одну неблокувальну перевірку завершення;
callback працює тільки в цій задачі, не в мережевій задачі чи перериванні.
Logger і callback додають свій час до виклику. Повторний `web_process()`, нові
запити, скасування та deinit з callback повертають `BUSY`. Для наступного
запиту встановіть прапорець і надішліть його після повернення з callback.

Структури setup та request копіюються. **Вміст за вказівниками не копіюється**:
URL, масив заголовків та їхні рядки, тіло POST, HTTP-облікові дані й контекст
callback мають існувати та не змінюватися до callback включно. RX-буфер і
контекст адаптера існують до успішного deinit. RX не повинен перекривати
об'єкти модуля, рядки або тіло запиту. Налаштування мережі та CA-сертифікат
також мають залишатися чинними до deinit. Не копіюйте працюючі екземпляри.

`web_cancel()` лише запитує скасування. Продовжуйте `web_process()`, доки
`web_is_busy()` стане false: callback отримає `WEB_RESULT_CANCELLED`.
Навіть якщо відповідь уже готова, прийняте до її доставки скасування перемагає.
До цього моменту пам'ять усе ще використовується. `web_deinit()` під час
запиту повертає `BUSY`. Після завершення викличте deinit; при невдачі teardown
його можна повторити. Саме скасування не гарантує, що сервер не виконав POST.

`web_response_t.result` описує транспортний результат. Повністю отримані
HTTP 404/500 повертаються як `OK` з відповідним `status_code`. Редиректи
автоматично не виконуються: застосунок отримує 3xx. Заголовки відповіді поки
не експортуються. При переповненні RX результат `BUFFER_TOO_SMALL`, а тіло
містить доступний префікс; усічений документ не видається за повний.
При мережевій помилці також може бути часткове тіло. При невідомому статусі
`status_code` дорівнює 0. Тіло не є рядком і не завершується нулем.

## ESP-адаптер

Перший режим — `WEB_ESP_CONNECTION_WIFI_STA`: адаптер володіє драйвером Wi-Fi
і типовим STA-інтерфейсом. Він відхиляє ініціалізацію, якщо Wi-Fi вже зайнятий.
SSID має 1–32 байти; пароль — до 64 байтів, `NULL`/порожній рядок означає
відкриту мережу. Це персональна мережа; WPA-Enterprise поки не реалізовано.
Застосунок заздалегідь ініціалізує NVS (`nvs_flash_init()`). Адаптер використовує
RAM для Wi-Fi конфігурації, не записує пароль у NVS і не стирає NVS при помилці.

Ініціалізація налаштовує та запускає драйвер без очікування IP. Події Wi-Fi
запускають підключення й перепідключення; запит у фоновій задачі очікує IPv4
до `connect_timeout_ms`. Deinit зупиняє власний Wi-Fi, прибирає обробники та
інтерфейс. Спільні TCP/IP та default event loop залишаються працювати.

Другий режим — `WEB_ESP_CONNECTION_EXISTING` (типовий): застосунок сам
налаштовує Wi-Fi, Ethernet або PPP. Адаптер не створює і не вимикає мережу,
а одразу намагається виконати HTTP-запит. Це також спосіб підключити Ethernet
без включення апаратно-залежної конфігурації PHY до загального `web`.

На кожний прийнятий запит створюється одна FreeRTOS-задача (типово 6144 байти
стека; мінімум 4096). HTTP-клієнт та його динамічна пам'ять належать цій задачі.
Після закриття клієнта результат передається через чергу; задача видаляє себе.
Немає примусового видалення задачі з відкритим сокетом.

`timeout_ms` — бюджет HTTP I/O після очікування Wi-Fi. Перед кожним викликом
open/write/fetch/read адаптер перевіряє час і передає залишок SDK. Це **не
жорсткий дедлайн**: DNS та внутрішні цикли SDK можуть затримати повернення.
Скасування перевіряється між цими викликами; під час очікування Wi-Fi воно
пробуджує задачу. `web_process()` і `web_cancel()` не очікують завершення мережі.

HTTPS використовує `ca_cert_pem` або ESP certificate bundle, якщо
`use_crt_bundle=true` і ввімкнено `CONFIG_MBEDTLS_CERTIFICATE_BUNDLE`.
Без кореня довіри HTTPS відхиляється як `NOT_SUPPORTED`; перевірка сервера не
вимикається. Для сертифікатів із перевіркою дати застосунок має налаштувати
коректний системний час. Для HTTP Basic увімкніть
`CONFIG_ESP_HTTP_CLIENT_ENABLE_BASIC_AUTH` (у ESP-IDF 6.1 типово вимкнено).
Якщо ця можливість вимкнена, запит з `username`/`password` отримає
`NOT_SUPPORTED` до запуску фонової задачі.

## Власний адаптер і перевірки

Реалізуйте `initialize`, `shutdown`, `start`, `poll`, `cancel` із контрактом
`web_adapter_t`. Платформні коди помилок перетворюйте у `web_result_t`.
`poll` повертає `OK` і `complete=false`, поки запит триває. При завершенні
він звільняє позичені дані та повертає `complete=true` з результатом обміну.
Помилка самого `poll`, окрім `BUSY`, теж повинна звільнити позичені дані.
`BUSY` означає, що запит ще триває. Не викликайте
користувацький callback з адаптера.

Переносимі тести із фальшивим адаптером лежать у `tests`:

```sh
cmake -S volk_core/communication/web/tests -B build/web-tests
cmake --build build/web-tests
ctest --test-dir build/web-tests --output-on-failure
```

Потрібен host C-компілятор. Тести не звертаються до мережі. Готовий ESP-IDF
проєкт GET/POST: [examples/web_client](../../../examples/web_client/README.md).

SDK API: [ESP HTTP Client](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/protocols/esp_http_client.html),
[Wi-Fi](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/network/esp_wifi.html).
