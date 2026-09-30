# Кнопка на C

Общий `button_state_machine` обрабатывает состояния кнопки, дребезг и длительность
нажатия. `button_esp` и `button_stm` связывают его с уже существующими адаптерами
`gpio_volk` и `time_counter`. В общем коде нет ESP-IDF, HAL, FreeRTOS, C++ или
динамического выделения памяти. Прерывания GPIO не требуются.

## Файлы

- `input/button_state_machine/button_state_machine.c` — общая логика.
- `include/volk_core/input/button_state_machine.h` — публичный C API.
- `include/volk_core/input/button_state_types.h` — состояния и события.
- `input/button_esp/button_esp.c`, `include/volk_core/input/button_esp.h` — ESP32.
- `input/button_stm/button_stm.c`, `include/volk_core/input/button_stm.h` — STM32F4 HAL.

Все пути указаны относительно `volk_core`. STM-адаптер не является ESP-IDF-компонентом.

## Настройка

Создайте нулевой `button_state_machine_t`, отдельный контекст адаптера для каждой
кнопки и конфигурацию через `button_state_machine_default_configuration(adapter)`.

| Поле конфигурации | Назначение |
| --- | --- |
| `adapter` | GPIO и источник монотонного времени в миллисекундах. |
| `pull_mode` | `GPIO_PULL_NONE`, `GPIO_PULL_UP` или `GPIO_PULL_DOWN`; по умолчанию pull-down. |
| `pressed_level` | Уровень нажатия: `0` или `1`; по умолчанию `1`. |
| `debounce_milliseconds` | Время устойчивого уровня для обоих фронтов; по умолчанию 20 мс, обязательно больше нуля. |
| `enable_long_press` | Включить распознавание короткого/длинного нажатия; по умолчанию выключено. |
| `long_press_milliseconds` | Порог удержания от подтверждённого нажатия; по умолчанию 2000 мс, больше debounce при включённом long press. |
| `event_subscription` | Существующий C callback: контекст, экземпляр кнопки и ID события. |
| `logger`, `enable_logs` | Необязательная диагностика через существующий logger; по умолчанию выключена. |

`button_state_machine_init()` настраивает GPIO как вход. `start()` читает начальный
уровень и запускает обработку; `tick()` регулярно опрашивает вход. Нажатие, удерживаемое
уже при старте, тоже выдаёт `PRESSED`, но только после подтверждения debounce.

Вызывайте `tick()` из одной задачи/основного цикла, например каждые 1–10 мс.
Нажатия короче интервала опроса могут быть пропущены. Частота опроса и время
выполнения обработчиков определяют точность событий; блокирующих задержек внутри нет.
Для двух кнопок нужны два объекта и два контекста; глобального состояния модуля нет.

## События

Числовые значения старых событий сохранены. События вызываются синхронно из
`tick()`, а при ручном управлении — из `set_state()`/`request_transition()`.

| Режим | Последовательность за одно нажатие |
| --- | --- |
| Обычный | `PRESSED → COMPLETED → RELEASED → COMPLETED` |
| Короткое при включённом long press | `PRESSED → COMPLETED → SHORT_PRESS → COMPLETED` |
| Длинное при включённом long press | `PRESSED → COMPLETED → LONG_PRESS → RELEASED → COMPLETED` |

`PRESSED` возникает после устойчивого нажатия, `RELEASED`/`SHORT_PRESS` — после
устойчивого отпускания. `LONG_PRESS` выдаётся один раз за удержание. Отпускание,
начавшееся перед порогом long press, не становится длинным только из-за ожидания
debounce. Если порог уже пройден, но цикл ещё не обработал удержание, при отпускании
будут последовательно доставлены `LONG_PRESS` и `RELEASED`.

`COMPLETED` оставлен для совместимости и обозначает переход из промежуточного
состояния. Для отправки команды по кнопке достаточно реагировать на `PRESSED`.
При включённом long press короткое нажатие выдаёт `SHORT_PRESS` вместо `RELEASED`,
как и прежняя реализация. Обработчик видит исходное состояние перехода.

`is_pressed()` возвращает подтверждённый после debounce уровень, а не мгновенный
GPIO. `get_current_event_id()` возвращает последнее событие, в том числе `COMPLETED`;
в самом callback используйте переданный `event_id`.

Повторные `tick()`, изменение состояния, stop/deinit из callback возвращают
`BUTTON_RESULT_BUSY`. Чтобы остановить кнопку из обработчика, выставьте флаг и
вызовите `stop()` после возврата в основной цикл. Callback должен быть коротким.

## Logger и ошибки

Сначала инициализируйте logger, затем передайте `.logger` и `.enable_logs = true`.
Модуль выводит запуск, остановку, события и ошибки, не пишет сообщения на каждом
опросе. Отключение логов не отключает события или возврат кодов ошибок.
Logger и контексты адаптера должны существовать до `deinit()`; отправитель логов
не должен повторно обращаться к этому экземпляру кнопки.

API возвращает `button_result_t`, где успешное выполнение — `BUTTON_RESULT_OK`.
Ошибка чтения GPIO или движение часов назад останавливают обработку и записываются
в `last_result`; после устранения причины вызывается `start()`. Отдельной новой
подписки на ошибки нет. Проверяйте результат вызовов, особенно если логи выключены.

`stop()` сбрасывает незавершённое нажатие без событий, после него можно вызвать
`start()` снова. `deinit()` обнуляет объект. Эти операции оставляют GPIO входом с
настроенной подтяжкой; отключение порта/его тактирования принадлежит приложению.
Перед повторной инициализацией вызовите `deinit()`.

## ESP32

```c
#include "volk_core/input/button_esp.h"

static button_state_machine_t button;
static button_esp_context_t button_hardware;

static void on_button(void *context, button_state_machine_t *instance, button_event_id_t event_id) {
    (void)context;
    (void)instance;
    if (event_id == BUTTON_EVENT_PRESSED) {
        // Поставить команду UART на отправку.
    }
}

// После инициализации logger:
button_state_machine_config_t configuration = button_state_machine_default_configuration(button_esp_create(&button_hardware, GPIO_NUM_8));
configuration.pull_mode = GPIO_PULL_DOWN;
configuration.pressed_level = 1U;
configuration.debounce_milliseconds = 30U;
configuration.logger = &logger;
configuration.enable_logs = true;
configuration.event_subscription.callback = on_button;
if (button_state_machine_init(&button, &configuration) == BUTTON_RESULT_OK) {
    button_state_machine_start(&button); // В приложении также проверить результат.
}
// В основном цикле: button_state_machine_tick(&button);
```

В CMake приложения добавьте `button_state_machine` и `button_esp` в `REQUIRES`.
Адаптер подключит существующие `gpio_volk_esp` и `time_counter`.
Кнопка соединяется между GPIO8 и 3,3 В. Для активного нуля используйте
`pressed_level = 0` и `GPIO_PULL_UP`, кнопку соедините с GND.

Полный пример — [examples/basic](../../../examples/basic/README.md).

## STM32F4

Подключите в STM-проект следующие исходники из `volk_core` и путь `volk_core/include`:

```text
input/button_state_machine/button_state_machine.c
input/button_stm/button_stm.c
system/gpio_volk/gpio_volk.c
system/gpio_volk_stm/gpio_volk_stm.c
timing/time_counter/time_counter_stm.c
system/logger/logger.c
```

Для вывода логов через UART также нужен существующий `system/log_sender_stm/log_sender_stm.c`.
Если эти файлы уже подключены, второй раз их добавлять не нужно.

```c
#include "volk_core/input/button_stm.h"

static button_state_machine_t button;
static button_stm_context_t button_hardware;

// После HAL_Init(), настройки системного времени и тактирования GPIO:
__HAL_RCC_GPIOA_CLK_ENABLE();
button_state_machine_config_t configuration = button_state_machine_default_configuration(button_stm_create(&button_hardware, GPIOA, GPIO_PIN_0));
configuration.pull_mode = GPIO_PULL_DOWN;
configuration.pressed_level = 1U;
configuration.event_subscription.callback = on_button;
// Необязательно: configuration.logger = &logger; configuration.enable_logs = true;
if (button_state_machine_init(&button, &configuration) == BUTTON_RESULT_OK) {
    button_state_machine_start(&button); // Проверить результат в своём приложении.
}
// В while (1): button_state_machine_tick(&button);
```

GPIOA/PA0 здесь только пример: выберите вывод своей платы. Передавайте маску одного
вывода `GPIO_PIN_x`, а не номер или комбинацию выводов. HAL и готовые адаптеры GPIO/
времени сейчас рассчитаны на STM32F4; для другого семейства нужны совместимые адаптеры.
Вместо готовых платформенных фабрик можно передать собственные `gpio_adapter_t`
и `time_counter_t` в `button_adapter_t`, не меняя общую логику.

STM использует существующий `time_counter_stm`, который расширяет 32-битный
`HAL_GetTick()` до 64 бит. Нужно вызывать его чаще одного полного оборота счётчика
(примерно 49,7 дня); обычный регулярный `tick()` выполняет это условие. Во время
работы источник времени должен продолжать отсчёт. EXTI и FreeRTOS не требуются.

## Переход со старой реализации

- Удалены C++-классы, `native_instance`, `new`, `unique_ptr` и динамический граф состояний.
  Сейчас доступны встроенные обычный и long-press режимы на C.
- `default_configuration()` принимает адаптер, а не номер ESP GPIO.
- Вместо `esp_err_t`/`ESP_OK` используются `button_result_t`/`BUTTON_RESULT_OK`;
  `tick()` и `deinit()` теперь тоже возвращают результат.
- `pull_mode` использует `gpio_pull_t` из общего GPIO-интерфейса.
- Имена функций, C-подписка и таблица `methods` сохранены. Ручные переходы работают
  со встроенным автоматом; `START_PRESS` и `RELEASE` завершаются в том же вызове.
- ID состояний теперь фиксированы для обоих режимов: используйте `BUTTON_STATE_*`
  вместо старых числовых значений. C++-конструкторов графа больше нет.
- Фильтрация дребезга полностью находится в модуле; дополнительный таймер в
  приложении не нужен. C++-проект может вызывать C API через `extern "C"`.
