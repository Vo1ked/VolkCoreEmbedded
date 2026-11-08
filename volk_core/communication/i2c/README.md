# I2C

Переносимий синхронний I2C Master з окремим адаптером ESP32. Загальний модуль
`i2c` не включає ESP-IDF; `i2c_esp` працює через `driver/i2c_master.h`.

## Конфігурація

`i2c_setup_t` зберігає поточну платформу, адаптер, тайм-аут і ваш наявний
`logger_t`. `platform` має збігатися з `adapter.platform`; зараз реалізовано
тільки `I2C_PLATFORM_ESP32`. `i2c_default_configuration(adapter)` заповнює
платформу з адаптера, встановлює тайм-аут 100 мс і вмикає логування.
Після цього передайте `setup.logger = &logger`; у самому логері увімкніть
логи та дозвольте тег `i2c` через `logger_add_log_tag()`.

| Поле | Призначення |
| --- | --- |
| `platform` | Поточна платформа: `I2C_PLATFORM_ESP32`. |
| `adapter` | Платформена реалізація, створена `i2c_esp_create()`. |
| `timeout_ms` | Додатний тайм-аут синхронної операції у мілісекундах. |
| `logger` | Вказівник на вже ініціалізований `logger_t`; `NULL` вимикає виведення. |
| `enable_logs` | Дозволяє вимкнути всі логи I2C без зміни логера. |

Піни SDA/SCL і апаратний порт задаються в `i2c_esp_create()`. До `i2c_init()`
можна змінити `hardware.enable_internal_pullup` (типово `false`) і
`hardware.glitch_ignore_count` (типово `7`). Зовнішні підтягувальні резистори
мають бути встановлені на SDA та SCL, коли внутрішнє підтягування вимкнено.

## Використання ESP32

Підключіть компоненти:

```cmake
idf_component_register(SRCS "main.c" INCLUDE_DIRS "." REQUIRES i2c i2c_esp logger log_sender_esp)
```

```c
#include "volk_core/communication/i2c_esp.h"
#include "volk_core/system/log_sender_esp.h"

static i2c_t bus;
static i2c_esp_context_t hardware;
static i2c_device_t rtc;
static logger_t logger;

void example(void) {
    const logger_config_t logger_configuration = {
        .log_sender = log_sender_esp_create(),
        .enable_logs = true,
        .log_level = LOGGER_LOG_LEVEL_LOG,
    };
    if (!logger_init(&logger, &logger_configuration) || !logger_add_log_tag(&logger, "i2c")) {
        return;
    }

    const i2c_setup_t configuration = {
        .platform = I2C_PLATFORM_ESP32,
        .adapter = i2c_esp_create(&hardware, I2C_NUM_0, 8, 9),
        .timeout_ms = 100,
        .logger = &logger,
        .enable_logs = true,
    };
    if (i2c_init(&bus, &configuration) != I2C_RESULT_OK) {
        return;
    }

    const i2c_device_setup_t rtc_configuration = {.address = 0x68, .clock_speed_hz = 100000};
    if (i2c_add_device(&bus, &rtc, &rtc_configuration) == I2C_RESULT_OK) {
        const uint8_t register_address = 0x00;
        uint8_t time_registers[3];
        const i2c_result_t result = i2c_send_receive(&rtc, &register_address, sizeof(register_address), time_registers, sizeof(time_registers));
        if (result == I2C_RESULT_OK) {
            // time_registers містить сирі BCD-регістри секунд, хвилин і годин.
        }
        if (i2c_remove_device(&rtc) != I2C_RESULT_OK) {
            return;
        }
    }
    i2c_deinit(&bus);
}
```

Піни 8/9 наведено як приклад для ESP32-S3; оберіть піни своєї плати.
Окремий проєкт, який можна зібрати, розташований у
[examples/i2c_master](../../../examples/i2c_master/README.md).

## Обмін і життєвий цикл

- `i2c_add_device()` додає пристрій з його 7-бітною адресою та частотою SCL.
  Підтримується діапазон адрес `0x08..0x77` і частот до 400 кГц включно.
  Частоту обирають за можливостями конкретного пристрою; для DS1307 — 100 кГц.
  Реєстрація створює дескриптор і не перевіряє присутність пристрою на шині.
- `i2c_probe()` перевіряє ACK за адресою без реєстрації пристрою; це можна
  використати для сканера. Відсутня адреса повертає `I2C_RESULT_NOT_FOUND`
  без повідомлення про помилку в логері.
- `i2c_send()` надсилає непорожній буфер; `i2c_receive()` читає запитану
  ненульову кількість байтів.
- `i2c_send_receive()` виконує запис + repeated START + читання однією
  транзакцією. Обидва буфери мають бути непорожніми й не перекриватися.
- На одну шину можна додати кілька окремих `i2c_device_t` з різними адресами
  та частотами. Перед `i2c_deinit()` видаліть усі пристрої через
  `i2c_remove_device()`, інакше повернеться `I2C_RESULT_BUSY`.

Об'єкти шини, пристроїв і ESP-контекст спочатку мають бути нульовими. Їх не
можна копіювати або змінювати вручну після ініціалізації. Логер і контекст
адаптера мають існувати до успішного завершення шини. Конфігурації копіюються;
для зміни налаштувань завершіть роботу об'єкта та ініціалізуйте його знову.
`i2c_esp_create()` не слід викликати для активного контексту.

Усі виклики однієї шини та її пристроїв виконує одна задача. Операції чекають
на результат драйвера; час виведення логів додається до часу виклику.
Викликати модуль із переривань не можна. Прапорець `busy` захищає тільки від
повторного входу, зокрема з логера, і не замінює синхронізацію між задачами.
Апаратний порт належить цьому адаптеру; не змішуйте прямі виклики драйвера,
асинхронні callbacks або старий драйвер I2C із цим модулем.

Буфери використовуються тільки до повернення функції. На успіху доступні
всі запитані байти. На помилці RX може бути частково змінений; його вміст
не можна вважати достовірним. Автоматичних повторів немає.

## Логи та результати

Після успішного обміну логер отримує напрямок, адресу, загальну кількість
байтів, зміщення та всі байти у HEX, порціями до 16 байтів на рядок:

```text
TX addr=0x68 bytes=1 offset=0: 00
RX addr=0x68 bytes=3 offset=0: 25 14 09
```

Комбінована транзакція створює повідомлення TX та RX лише після повного
успіху. Невдалий обмін логується через `logger_error()` з адресою, довжинами
TX/RX та причиною. Передавання з помилкою не оголошується успішним, навіть
якщо частина байтів уже могла пройти шиною. Запуск і завершення також
логуються. Вимкнення логів не змінює результатів операцій.

`I2C_RESULT_NACK` означає відмову ACK під час обміну,
`I2C_RESULT_TIMEOUT` — тайм-аут драйвера, `I2C_RESULT_NO_MEMORY` — нестачу
пам'яті драйвера. Інші результати: `INVALID_ARGUMENT`, `NOT_INITIALIZED`,
`BUSY`, `IO_ERROR`. `i2c_result_text()` повертає текст причини.
Загальний модуль не виділяє динамічної пам'яті; ESP-IDF виділяє ресурси
під час створення шини й пристроїв.

Для наступної платформи додайте значення до `i2c_platform_t`, реалізацію
`i2c_adapter_t` і дозвольте нову платформу в перевірці `i2c_init()`.
