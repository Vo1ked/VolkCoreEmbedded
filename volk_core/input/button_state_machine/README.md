# Кнопка на C: состояния, контекст и прерывания

`button_state_machine` хранит текущее состояние, выполняет переходы по графу,
пишет логи и отправляет события приложению. Условия перехода определяют состояния.
Машина не проверяет debounce, порог долгого нажатия или комбинации кликов.

`button_input` доставляет уровень и время входа. `button_esp` / `button_stm`
сохраняют фронты GPIO из ISR в очередь. Состояния, события и logger выполняются
из `tick()` в задаче или основном цикле. Общий код не содержит ESP-IDF, HAL или
FreeRTOS; машина и очередь не выделяют динамическую память.

## Разделение ответственности

| Файл / объект | Ответственность |
| --- | --- |
| `button_state_machine.c` | Текущее состояние, отложенные переходы, вызовы enter/tick/exit, логи и события. |
| `button_state_graph.c` | Поиск и проверка описаний состояний и таблицы переходов. |
| `button_input.c` | Запуск/остановка захвата, чтение входа, доставка фронтов в порядке времени. |
| `button_state_context_t` | Вход, общие настройки, изменяемые данные между состояниями, указатель на данные проекта. |
| `states/no_press_state.c` | Обнаружение кандидата на нажатие. |
| `states/start_press_state.c` | Подтверждение нажатия после debounce, время начала и счётчик кликов. |
| `states/hold_state.c` | Ожидание отпускания, выбор события и состояния возврата при дребезге. |
| `states/release_state.c` | Подтверждение отпускания после debounce либо возврат в предыдущее состояние. |
| `states/long_press_state.c` | Проверка порога удержания, выбор короткого/длинного нажатия. |

Описания `button_state_t` и таблицы переходов неизменяемы и могут быть общими
для нескольких кнопок. Каждая кнопка получает свой `button_state_context_t`,
контекст платформенного адаптера и нулевой `button_state_machine_t`.

## Общий контекст

Состояния получают `(button_state_machine_t *button, button_state_context_t *context)`
в каждом `enter`, `tick` и `exit`. Одинаковый указатель передаётся всем состояниям.

| Поле контекста | Назначение |
| --- | --- |
| `input.level`, `input.milliseconds` | Текущий доставленный уровень и время; записывает транспорт, состояния читают. |
| `pressed_level` | Активный уровень: 0 или 1; по умолчанию 1. |
| `debounce_milliseconds` | Время устойчивого уровня; по умолчанию 20 мс. |
| `long_press_milliseconds` | Порог удержания после подтверждённого нажатия; по умолчанию 2000 мс. |
| `local_data` | Подтверждённое нажатие, время фронта/нажатия/отпускания, длительность, счётчик кликов, событие отпускания и состояние возврата. |
| `user_data` | Указатель на собственные параметры и изменяемые данные проекта. |

`button_state_context_default_configuration()` возвращает начальный контекст.
`button_state_context_observe_input()` — общий помощник состояний: обновляет
`raw_pressed` и время изменения уровня. Сам по себе он не подтверждает debounce
и не делает переходов. Подтверждённые значения меняют `Start Press` и `Release`.

При запуске граф вызывает свой `reset_context`. Готовые графы очищают
`local_data`, сохраняя настройки и `user_data`. Кастомный граф может задать свои
`validate_context` и `reset_context`, например для проверки/сброса серии кликов.
Во время работы не меняйте настройки, граф и поля входа из приложения.

## Два готовых графа

Базовый: `default_button_config_create()`.

`No Press → Start Press → Hold → Release → No Press`.
События наружу: `PRESSED` после debounce нажатия, `RELEASED` после debounce отпускания.
Кандидат на нажатие, исчезнувший до debounce, возвращается в `No Press`.

С долгим нажатием: `long_press_button_config_create()`.

`No Press → Start Press → Long Press`. После порога: `LONG_PRESS → Hold`.
При раннем отпускании: `Release → SHORT_PRESS → No Press`.
После долгого удержания: `Release → RELEASED → No Press`.
`PRESSED` выдаётся в обоих случаях после подтверждения нажатия.

`Release` хранит в общем контексте событие отпускания и состояние возврата,
которые подготовили `Hold` или `Long Press`. Если уровень вернулся до debounce,
оно возобновляет сохранённое состояние. Ожидание debounce отпускания не увеличивает
длительность нажатия: используется время начала отпускания.

Числовые ID старых публичных событий сохранены. `COMPLETED` остаётся доступным
для своих графов; готовые графы теперь отправляют только события действий.
Внутренние сигналы `BUTTON_SIGNAL_*` маршрутизируются с `notify_event = false`
и не доходят до приложения. Callback видит исходное состояние перехода.

## ESP32

```c
#include "volk_core/input/button_esp.h"
#include "volk_core/input/long_press_button_config.h"

static button_state_machine_t button;
static button_esp_context_t hardware;
static button_state_context_t state_context;

static void on_button(void *context, button_state_machine_t *instance, button_event_id_t event_id) {
    (void)context;
    (void)instance;
    if (event_id == BUTTON_EVENT_PRESSED) {
        /* Поставить команду UART на отправку. */
    }
}

/* В задаче, после инициализации logger. */
state_context = button_state_context_default_configuration();
state_context.debounce_milliseconds = 30U;
button_state_machine_config_t configuration = button_state_machine_default_configuration(button_esp_create(&hardware, GPIO_NUM_8), &state_context);
hardware.wakeup_task = xTaskGetCurrentTaskHandle();
configuration.pull_mode = GPIO_PULL_DOWN;
configuration.logger = &logger;
configuration.enable_logs = true;
configuration.event_subscription.callback = on_button;
/* По умолчанию выбран базовый граф. Для долгого нажатия: */
// configuration.graph = long_press_button_config_create();

/* Проверить результаты init/start в своём приложении. */
button_result_t result = button_state_machine_init(&button, &configuration);
if (result == BUTTON_RESULT_OK) {
    result = button_state_machine_start(&button);
}
/* Основной цикл: tick(), затем ulTaskNotifyTake(pdTRUE, 1). */
```

В CMake приложения нужны `button_state_machine` и `button_esp`.
Кнопка подключается между GPIO8 и 3,3 В. Для активного нуля:
`state_context.pressed_level = 0`, `configuration.pull_mode = GPIO_PULL_UP`,
кнопка между входом и GND.

Адаптер захватывает оба фронта. Необязательный `wakeup_task` использует уведомление
FreeRTOS с индексом 0: этот индекс должен принадлежать кнопке/основному циклу.
Таймаут ожидания нужен для debounce, long press и других таймеров без новых фронтов.
Прерывание ускоряет пробуждение, но событие нажатия всё равно ждёт debounce.

GPIO ISR service устанавливается с флагами 0. Если сервис уже установлен, он должен
допускать обработчики вне IRAM. Не устанавливайте для этого адаптера сервис с
`ESP_INTR_FLAG_IRAM`. Во время операций flash ISR такого сервиса может задерживаться.
Общий сервис при остановке кнопки не удаляется; снимается только обработчик её вывода.
Используйте постоянный контекст адаптера в внутренней RAM, как static в примере.

Полный пример с долгим нажатием: [examples/basic](../../../examples/basic/README.md).
Кастомный граф: [examples/button_double_click](../../../examples/button_double_click/README.md).

## STM32F4 HAL

Добавьте исходники из `input/button_state_machine`, включая `states`,
`input/button_stm/button_stm.c` и путь `volk_core/include`.
Также нужны уже существующие `gpio_volk`, `gpio_volk_stm`, `time_counter_stm`
и `logger`. Для UART-логов добавляется существующий `log_sender_stm`.
STM-адаптер не входит в ESP-IDF сборку.

```c
static button_state_machine_t button;
static button_stm_context_t hardware;
static button_state_context_t state_context;

/* После HAL_Init() и настройки системного времени. */
__HAL_RCC_GPIOA_CLK_ENABLE();
state_context = button_state_context_default_configuration();
button_state_machine_config_t configuration = button_state_machine_default_configuration(button_stm_create(&hardware, GPIOA, GPIO_PIN_0), &state_context);
/* Настроить callback и logger, проверить init/start. */
HAL_NVIC_SetPriority(EXTI0_IRQn, 5, 0);
HAL_NVIC_EnableIRQ(EXTI0_IRQn);

/* В существующем обработчике EXTI0: */
void EXTI0_IRQHandler(void) { HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_0); }

/* В существующем callback HAL: */
void HAL_GPIO_EXTI_Callback(uint16_t pin) { button_stm_on_exti(&hardware, pin); }

/* В основном цикле: button_state_machine_tick(&button). */
```

Не дублируйте уже сгенерированный IRQ handler / HAL callback: добавьте вызовы в них.
GPIOA/PA0 — пример; приложение выбирает вывод и его NVIC-вектор. Передавайте маску
одного `GPIO_PIN_x`. Адаптер включает EXTI на оба фронта при start, а при stop
маскирует только свою линию и оставляет GPIO входом с настроенной подтяжкой.
Общий NVIC-вектор не отключается. Одну EXTI-линию нельзя одновременно отдать
нескольким портам/владельцам.

В ISR используется `HAL_GetTick()`, без вызова расширяющего счётчика времени.
Системная отметка должна продолжать идти; её остановка остановит и сроки состояний.
Поддержка относится к STM32F4, как у существующего GPIO-адаптера.

## Кастомные состояния

Опишите свои `button_state_t` и статическую таблицу `button_state_transition_t`.
Каждый переход содержит исходное состояние, сигнал/событие, цель и `notify_event`.
ID 0–255 зарезервированы библиотекой; свои ID начинайте с `BUTTON_CUSTOM_ID_START`.

В обработчиках используйте общий контекст, проверяйте свои условия, меняйте
`local_data` / данные по `user_data`, затем вызывайте `request_transition()`.
`set_state()` позволяет перейти напрямую без события, `emit_event()` — отправить
событие без перехода. Общая машина не требует списка известных жестов.

Переход выполняется после возврата из `enter` / `tick`; новое состояние может
обработать тот же вход сразу. За один callback разрешён один запрос перехода.
Из `exit` или подписки событий нельзя менять машину: возвращается `BUSY`.
Повторные lifecycle-вызовы и рекурсивный `tick()` во время обработки также дают `BUSY`.
Callback приложения должен быть коротким; для остановки выставьте флаг и вызовите
`stop()` после возврата в основной цикл.

## Очередь, время и ошибки

По умолчанию аппаратный контекст содержит очередь на 32 фронта. После фабрики
адаптера и до start можно заменить `edges.storage` и `edges.capacity` своим
статическим буфером. Не меняйте их, пока захват работает.

Транспорт сначала доставляет истекшее время с предыдущим уровнем, затем новый
уровень. Поэтому состояния подтверждают старый кандидат до следующего фронта,
даже если задача обрабатывает несколько накопленных фронтов за один tick.
Проверки условий могут вызываться несколько раз с одинаковым временем — состояния
должны корректно это переносить.

`maximum_edges_per_tick` ограничивает работу с очередью (по умолчанию 32),
`maximum_transitions_per_tick` ограничивает цепочки переходов (256).
Незавершённый хвост очереди остаётся для следующего tick. При переполнении теряется
достоверность жеста: модуль логирует ошибку `EDGE_OVERFLOW` и останавливает кнопку.
После устранения причины приложение явно запускает её снова. Ошибка чтения или
неверный порядок времени также останавливают обработку. Циклический граф остановится
с `TRANSITION_LIMIT`; отдельная подписка ошибок не создаётся.
Если обработчик состояния запросил отсутствующий переход или состояние, ошибка
также останавливает машину, даже если callback не проверил возвращённый результат.

Время — миллисекунды modulo 2^32. Переполнение счётчика поддерживается, но интервал
между выборками должен быть меньше 2^31 мс (около 24,8 суток); сроки жестов тоже
должны укладываться в этот диапазон. В IRQ и обычном чтении используется один
источник времени.

`use_interrupts = false` оставляет режим опроса. Тогда полнота захвата ограничена
частотой tick; короткие изменения между опросами могут быть пропущены.

Logger необязателен: передайте `logger` и `enable_logs = true`.
Контексты, граф и logger должны оставаться действительными до успешного deinit;
аппаратный ESP-контекст в примерах имеет постоянное время жизни. Если снятие ISR
вернуло ошибку, повторите stop и сохраняйте контекст. Logger не должен повторно
обращаться к этой же машине.
