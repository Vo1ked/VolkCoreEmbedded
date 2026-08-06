#pragma once

#include <stdbool.h>
#include <stdint.h>

#include <driver/gpio.h>
#include <esp_err.h>

#include <Input/ButtonStateMachine/ButtonStateTypes.h>

#ifdef __cplusplus
extern "C"
{
#endif

typedef struct button_state_machine_t button_state_machine_t;

typedef void (*button_event_callback_t)(
    void* context,
    button_state_machine_t* button_state_machine,
    button_event_id_t event_id);

typedef struct button_event_subscription_t
{
    void* context;
    button_event_callback_t callback;
} button_event_subscription_t;

typedef struct button_state_machine_config_t
{
    gpio_num_t gpio_number;
    gpio_pull_mode_t pull_mode;
    uint32_t pressed_level;
    uint64_t debounce_milliseconds;
    uint64_t long_press_milliseconds;
    button_event_subscription_t event_subscription;
    bool enable_long_press;
} button_state_machine_config_t;

typedef struct button_state_machine_methods_t
{
    esp_err_t (*start)(button_state_machine_t* button_state_machine);
    esp_err_t (*stop)(button_state_machine_t* button_state_machine);
    void (*tick)(button_state_machine_t* button_state_machine);
    esp_err_t (*set_state)(
        button_state_machine_t* button_state_machine,
        button_state_id_t state_id);
    esp_err_t (*request_transition)(
        button_state_machine_t* button_state_machine,
        button_event_id_t event_id);
    bool (*is_started)(const button_state_machine_t* button_state_machine);
    bool (*is_pressed)(const button_state_machine_t* button_state_machine);
    button_state_id_t (*get_current_state_id)(
        const button_state_machine_t* button_state_machine);
    button_event_id_t (*get_current_event_id)(
        const button_state_machine_t* button_state_machine);
    const char* (*get_current_state_name)(
        const button_state_machine_t* button_state_machine);
} button_state_machine_methods_t;

struct button_state_machine_t
{
    const button_state_machine_methods_t* methods;
    button_state_machine_config_t configuration;
    void* native_instance;
    esp_err_t last_result;
    bool initialized;
    bool started;
};

button_state_machine_config_t button_state_machine_default_configuration(
    gpio_num_t gpio_number);

esp_err_t button_state_machine_init(
    button_state_machine_t* button_state_machine,
    const button_state_machine_config_t* configuration);

void button_state_machine_deinit(button_state_machine_t* button_state_machine);
esp_err_t button_state_machine_start(button_state_machine_t* button_state_machine);
esp_err_t button_state_machine_stop(button_state_machine_t* button_state_machine);
void button_state_machine_tick(button_state_machine_t* button_state_machine);

esp_err_t button_state_machine_set_state(
    button_state_machine_t* button_state_machine,
    button_state_id_t state_id);

esp_err_t button_state_machine_request_transition(
    button_state_machine_t* button_state_machine,
    button_event_id_t event_id);

bool button_state_machine_is_started(
    const button_state_machine_t* button_state_machine);

bool button_state_machine_is_pressed(
    const button_state_machine_t* button_state_machine);

button_state_id_t button_state_machine_get_current_state_id(
    const button_state_machine_t* button_state_machine);

button_event_id_t button_state_machine_get_current_event_id(
    const button_state_machine_t* button_state_machine);

const char* button_state_machine_get_current_state_name(
    const button_state_machine_t* button_state_machine);

#ifdef __cplusplus
}

#include <memory>

#include <freertos/FreeRTOS.h>

#include <Input/ButtonStateMachine/ButtonLocalData.h>
#include <Subscriptions/Subscriptions.hpp>

class ButtonConfig;
class ButtonState;
class ButtonStateGraph;

class ButtonStateMachine
{
public:
    explicit ButtonStateMachine(
        gpio_num_t gpio_number_arg,
        gpio_pull_mode_t pull_mode_arg = GPIO_PULLDOWN_ONLY,
        uint32_t pressed_level_arg = 1U);

    ~ButtonStateMachine();

    ButtonStateMachine(const ButtonStateMachine&) = delete;
    ButtonStateMachine& operator=(const ButtonStateMachine&) = delete;
    ButtonStateMachine(ButtonStateMachine&&) = delete;
    ButtonStateMachine& operator=(ButtonStateMachine&&) = delete;

    bool begin(const ButtonConfig& configuration);
    void end();
    void tick();

    bool set_state(ButtonStateId state_id);
    bool request_transition(ButtonEventId event_id);

    bool is_started_state_machine() const;
    bool is_pressed() const;
    ButtonStateId get_current_state_id() const;
    ButtonEventId get_current_event_id() const;
    ButtonState* get_current_state();
    const ButtonState* get_current_state() const;
    uint64_t get_current_milliseconds() const;

private:
    friend class ButtonState;

    bool begin_graph(
        ButtonStateGraph&& state_graph_arg,
        ButtonStateId start_state_id,
        ButtonSubscription callback);

    bool configure_gpio();
    bool register_interrupt();
    void unregister_interrupt();
    void capture_pin_change_from_interrupt();
    void process_pending_interrupt();
    bool is_pressed_pin_level(int pin_level) const;
    void apply_pending_state();
    ButtonLocalData& get_local_data();

    static void on_pin_voltage_changed_interrupt(void* context);

    gpio_num_t gpio_number;
    gpio_pull_mode_t pull_mode;
    uint32_t pressed_level;
    ButtonSubscription subscription;

    portMUX_TYPE interrupt_lock = portMUX_INITIALIZER_UNLOCKED;
    volatile bool has_pending_interrupt = false;
    volatile int interrupted_pin_level = 0;
    volatile int64_t last_interrupt_microseconds = 0;

    bool is_started = false;
    bool is_pressed_flag = false;
    bool has_pending_state = false;

    ButtonLocalData data;
    std::unique_ptr<ButtonStateGraph> state_graph;
    ButtonState* current_state = nullptr;
    ButtonStateId current_state_id = invalid_button_state_id;
    ButtonStateId pending_state_id = invalid_button_state_id;
    ButtonEventId current_event_id = BUTTON_EVENT_COMPLETED;
};
#endif
