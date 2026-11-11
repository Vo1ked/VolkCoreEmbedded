# VolkCoreEmbedded

Повторно використовувані компоненти ESP-IDF із публічними інтерфейсами,
сумісними з C, та необов'язковими обгортками C++.

## Структура репозиторію

```text
volk_core/
├── include/
│   └── volk_core/
│       ├── animation/
│       ├── communication/
│       ├── devices/
│       ├── input/
│       ├── math/
│       ├── output/
│       ├── subscriptions/
│       └── timing/
├── animation/
│   └── value_animator/
├── communication/
│   ├── i2c/
│   ├── i2c_esp/
│   ├── spi/
│   ├── spi_esp/
│   ├── uart/
│   ├── uart_esp/
│   ├── uart_stm/
│   ├── web/
│   └── web_esp/
├── devices/
│   ├── climate_bme280/
│   ├── memory_at24c32e/
│   ├── oled_SSD1306/
│   └── rts_ds1307/
├── input/
│   ├── button_esp/
│   ├── button_stm/
│   ├── button_state_machine/
│   └── potentiometer/
├── math/
│   ├── clamp/
│   ├── ease/
│   └── map/
├── output/
│   ├── blink/
│   ├── pwm/
│   └── pwm_esp/
├── subscriptions/
│   └── subscriptions/
└── timing/
    ├── async_delay/
    └── time_counter/
```

Кінцеві каталоги, сумісні з ESP, є окремими компонентами ESP-IDF із власними
`CMakeLists.txt`. Адаптери лише для STM додаються безпосередньо до проєкту STM
і не входять до збирання ESP-IDF. Усі публічні заголовки мають спільний корінь
`include` та простір шляхів `volk_core/<category>/<header>`.

## Додавання до іншого проєкту ESP-IDF

Додайте цей репозиторій як підмодуль Git:

```bash
git submodule add git@github.com:Vo1ked/VolkCoreEmbedded.git external/VolkCoreEmbedded
```

Підключіть набір компонентів та обмежте початковий список перед
`project.cmake` ESP-IDF:

```cmake
cmake_minimum_required(VERSION 3.16)

include(
    "${CMAKE_CURRENT_LIST_DIR}/VolkCoreEmbedded/volk_core.cmake"
)

set(COMPONENTS main)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)

project(my_esp_idf_project)
```

Оголосіть лише компоненти, потрібні застосунку:

```cmake
idf_component_register(
    SRCS
        "main.c"
    INCLUDE_DIRS
        "."
    REQUIRES
        async_delay
        potentiometer
)
```

ESP-IDF додасть ці компоненти та їхні залежності до збирання. Інші знайдені
компоненти VolkCore не компілюватимуться.

Платформонезалежні компоненти отримують доступ до обладнання через адаптери.
Наприклад, `pwm` містить переносиму логіку C, а `pwm_esp` реалізує адаптер
за допомогою драйвера LEDC з ESP-IDF.

Підключайте публічні заголовки через їхній простір шляхів:

```c
#include "volk_core/input/potentiometer.h"
#include "volk_core/timing/async_delay.h"
```

Оголошення компонентів і прості приклади C наведено в [examples/basic](examples/basic/README.md).

[Logger](volk_core/system/logger/README.md) підтримує увімкнення/вимкнення,
рівні `LOG`, `WARNING`, `ERROR`, `NONE` та список дозволених тегів модулів.
Фільтрація виконується до виклику платформеного відправника. Підтримуються
кілька виходів одночасно, незалежні FreeRTOS-задачі/черги з власними
пріоритетами та UART-відправник через переносимий адаптер. Приклад —
[examples/logger_multi](examples/logger_multi/README.md).

В [examples/uart_counter](examples/uart_counter/README.md) є окремий приклад обміну
лічильником через UART на ESP32-S3 з обробниками приймання й передавання та логуванням.

UART розташований у `communication`. Розміри пакетів, обробники, платформені
адаптери й необов'язкове логування через наявний `logger` описано в
[документації UART](volk_core/communication/uart/README.md).

Web надає асинхронні GET/POST через змінний адаптер, callback на кожний запит
та обробку результатів у `web_process()`. ESP-адаптер підтримує власне Wi-Fi
підключення або наявну мережу та HTTP(S). Деталі — у
[документації Web](volk_core/communication/web/README.md), готовий приклад —
у [examples/web_client](examples/web_client/README.md).

I2C має спільний інтерфейс, конфігурацію поточної платформи й логера та
адаптер ESP32 на новому драйвері ESP-IDF. Підтримує кілька пристроїв,
запис, читання, repeated START і перевірку адрес. Деталі наведено в
[документації I2C](volk_core/communication/i2c/README.md), а готовий проєкт —
у [examples/i2c_master](examples/i2c_master/README.md).

SPI має платформонезалежний синхронний інтерфейс і адаптер ESP32. Кілька
пристроїв можуть використовувати спільну шину з окремими CS, частотами,
режимами 0–3 та порядком бітів. Драйвери пристроїв працюють через `spi.h`.
Деталі — у [документації SPI](volk_core/communication/spi/README.md),
приклад перевірки петлею — у [examples/spi_master](examples/spi_master/README.md).

[Машина станів кнопки](volk_core/input/button_state_machine/README.md) написана
на переносимому C та має адаптери для ESP32 і STM32F4. Переривання GPIO
захоплюють фронти, а обробники станів виконують фільтрацію брязкоту та
розпізнавання жестів у `tick()`, використовуючи спільний змінюваний контекст.
Базовий граф і граф довгого натискання постачаються окремо. Машина та черга
фронтів використовують статичну пам'ять. У
[прикладі подвійного кліку](examples/button_double_click/README.md) показано
власні стани й параметри проєкту, передані через `state_context.user_data`.
