#include <Input/ButtonStateMachine/ButtonStateMachine.h>

#include <new>
#include <string.h>
#include <utility>

#include <esp_timer.h>

#include <Input/ButtonStateMachine/ButtonConfig.h>
#include <Input/ButtonStateMachine/ButtonState.h>
#include <Input/ButtonStateMachine/ButtonStateGraph.h>
#include <Input/ButtonStateMachine/DefaultButtonConfig.h>
#include <Input/ButtonStateMachine/LongPressButtonConfig.h>

namespace
{
ButtonStateMachine* get_native_instance(
    button_state_machine_t* button_state_machine)
{
    return button_state_machine == nullptr
        ? nullptr
        : static_cast<ButtonStateMachine*>(button_state_machine->native_instance);
}

const ButtonStateMachine* get_native_instance(
    const button_state_machine_t* button_state_machine)
{
    return button_state_machine == nullptr
        ? nullptr
        : static_cast<const ButtonStateMachine*>(button_state_machine->native_instance);
}

void forward_button_event(
    void* context,
    ButtonStateMachine& native_state_machine)
{
    button_state_machine_t* button_state_machine =
        static_cast<button_state_machine_t*>(context);

    if (
        button_state_machine == nullptr ||
        button_state_machine->configuration.event_subscription.callback == nullptr)
    {
        return;
    }

    button_state_machine->configuration.event_subscription.callback(
        button_state_machine->configuration.event_subscription.context,
        button_state_machine,
        native_state_machine.get_current_event_id());
}

const button_state_machine_methods_t button_state_machine_methods = {
    button_state_machine_start,
    button_state_machine_stop,
    button_state_machine_tick,
    button_state_machine_set_state,
    button_state_machine_request_transition,
    button_state_machine_is_started,
    button_state_machine_is_pressed,
    button_state_machine_get_current_state_id,
    button_state_machine_get_current_event_id,
    button_state_machine_get_current_state_name
};
}

extern "C" button_state_machine_config_t
button_state_machine_default_configuration(gpio_num_t gpio_number)
{
    button_state_machine_config_t configuration = {};
    configuration.gpio_number = gpio_number;
    configuration.pull_mode = GPIO_PULLDOWN_ONLY;
    configuration.pressed_level = 1U;
    configuration.debounce_milliseconds = 20U;
    configuration.long_press_milliseconds = 2000U;
    configuration.enable_long_press = false;
    return configuration;
}

extern "C" esp_err_t button_state_machine_init(
    button_state_machine_t* button_state_machine,
    const button_state_machine_config_t* configuration)
{
    if (
        button_state_machine == nullptr ||
        configuration == nullptr ||
        !GPIO_IS_VALID_GPIO(configuration->gpio_number) ||
        configuration->pressed_level > 1U ||
        configuration->debounce_milliseconds == 0U ||
        (
            configuration->enable_long_press &&
            configuration->long_press_milliseconds <=
                configuration->debounce_milliseconds))
    {
        return ESP_ERR_INVALID_ARG;
    }

    memset(button_state_machine, 0, sizeof(*button_state_machine));
    button_state_machine->methods = &button_state_machine_methods;
    button_state_machine->configuration = *configuration;
    button_state_machine->last_result = ESP_OK;

    ButtonStateMachine* native_state_machine = new (std::nothrow)
        ButtonStateMachine(
            configuration->gpio_number,
            configuration->pull_mode,
            configuration->pressed_level);

    if (native_state_machine == nullptr)
    {
        button_state_machine->last_result = ESP_ERR_NO_MEM;
        return ESP_ERR_NO_MEM;
    }

    button_state_machine->native_instance = native_state_machine;
    button_state_machine->initialized = true;
    return ESP_OK;
}

extern "C" void button_state_machine_deinit(
    button_state_machine_t* button_state_machine)
{
    if (button_state_machine == nullptr)
    {
        return;
    }

    ButtonStateMachine* native_state_machine =
        get_native_instance(button_state_machine);

    delete native_state_machine;
    memset(button_state_machine, 0, sizeof(*button_state_machine));
}

extern "C" esp_err_t button_state_machine_start(
    button_state_machine_t* button_state_machine)
{
    ButtonStateMachine* native_state_machine =
        get_native_instance(button_state_machine);

    if (
        native_state_machine == nullptr ||
        !button_state_machine->initialized)
    {
        return ESP_ERR_INVALID_ARG;
    }

    if (button_state_machine->started)
    {
        return ESP_ERR_INVALID_STATE;
    }

    const ButtonSubscription subscription = {
        button_state_machine,
        forward_button_event
    };

    bool start_result = false;

    if (button_state_machine->configuration.enable_long_press)
    {
        LongPressButtonConfig configuration(subscription);
        configuration.debounce_milliseconds =
            button_state_machine->configuration.debounce_milliseconds;
        configuration.long_press_duration =
            button_state_machine->configuration.long_press_milliseconds;
        start_result = native_state_machine->begin(configuration);
    }
    else
    {
        DefaultButtonConfig configuration(subscription);
        configuration.debounce_milliseconds =
            button_state_machine->configuration.debounce_milliseconds;
        start_result = native_state_machine->begin(configuration);
    }

    button_state_machine->last_result = start_result ? ESP_OK : ESP_FAIL;
    button_state_machine->started = start_result;
    return button_state_machine->last_result;
}

extern "C" esp_err_t button_state_machine_stop(
    button_state_machine_t* button_state_machine)
{
    ButtonStateMachine* native_state_machine =
        get_native_instance(button_state_machine);

    if (
        native_state_machine == nullptr ||
        !button_state_machine->initialized)
    {
        return ESP_ERR_INVALID_ARG;
    }

    native_state_machine->end();
    button_state_machine->started = false;
    button_state_machine->last_result = ESP_OK;
    return ESP_OK;
}

extern "C" void button_state_machine_tick(
    button_state_machine_t* button_state_machine)
{
    ButtonStateMachine* native_state_machine =
        get_native_instance(button_state_machine);

    if (
        native_state_machine != nullptr &&
        button_state_machine->initialized &&
        button_state_machine->started)
    {
        native_state_machine->tick();
    }
}

extern "C" esp_err_t button_state_machine_set_state(
    button_state_machine_t* button_state_machine,
    button_state_id_t state_id)
{
    ButtonStateMachine* native_state_machine =
        get_native_instance(button_state_machine);

    if (
        native_state_machine == nullptr ||
        !button_state_machine->initialized ||
        !button_state_machine->started)
    {
        return ESP_ERR_INVALID_STATE;
    }

    const bool result = native_state_machine->set_state(state_id);
    button_state_machine->last_result = result ? ESP_OK : ESP_ERR_NOT_FOUND;
    return button_state_machine->last_result;
}

extern "C" esp_err_t button_state_machine_request_transition(
    button_state_machine_t* button_state_machine,
    button_event_id_t event_id)
{
    ButtonStateMachine* native_state_machine =
        get_native_instance(button_state_machine);

    if (
        native_state_machine == nullptr ||
        !button_state_machine->initialized ||
        !button_state_machine->started)
    {
        return ESP_ERR_INVALID_STATE;
    }

    const bool result = native_state_machine->request_transition(event_id);
    button_state_machine->last_result = result ? ESP_OK : ESP_ERR_NOT_FOUND;
    return button_state_machine->last_result;
}

extern "C" bool button_state_machine_is_started(
    const button_state_machine_t* button_state_machine)
{
    const ButtonStateMachine* native_state_machine =
        get_native_instance(button_state_machine);

    return native_state_machine != nullptr &&
        button_state_machine->initialized &&
        button_state_machine->started &&
        native_state_machine->is_started_state_machine();
}

extern "C" bool button_state_machine_is_pressed(
    const button_state_machine_t* button_state_machine)
{
    const ButtonStateMachine* native_state_machine =
        get_native_instance(button_state_machine);

    return native_state_machine != nullptr &&
        button_state_machine->started &&
        native_state_machine->is_pressed();
}

extern "C" button_state_id_t button_state_machine_get_current_state_id(
    const button_state_machine_t* button_state_machine)
{
    const ButtonStateMachine* native_state_machine =
        get_native_instance(button_state_machine);

    return native_state_machine == nullptr
        ? BUTTON_STATE_ID_INVALID
        : native_state_machine->get_current_state_id();
}

extern "C" button_event_id_t button_state_machine_get_current_event_id(
    const button_state_machine_t* button_state_machine)
{
    const ButtonStateMachine* native_state_machine =
        get_native_instance(button_state_machine);

    return native_state_machine == nullptr
        ? static_cast<button_event_id_t>(BUTTON_EVENT_COMPLETED)
        : native_state_machine->get_current_event_id();
}

extern "C" const char* button_state_machine_get_current_state_name(
    const button_state_machine_t* button_state_machine)
{
    const ButtonStateMachine* native_state_machine =
        get_native_instance(button_state_machine);

    if (native_state_machine == nullptr)
    {
        return nullptr;
    }

    const ButtonState* current_state =
        native_state_machine->get_current_state();

    return current_state == nullptr ? nullptr : current_state->get_name();
}

ButtonStateMachine::ButtonStateMachine(
    gpio_num_t gpio_number_arg,
    gpio_pull_mode_t pull_mode_arg,
    uint32_t pressed_level_arg)
    : gpio_number(gpio_number_arg),
      pull_mode(pull_mode_arg),
      pressed_level(pressed_level_arg)
{
}

ButtonStateMachine::~ButtonStateMachine()
{
    end();
}

bool ButtonStateMachine::begin(const ButtonConfig& configuration)
{
    ButtonStateGraph state_graph_value =
        configuration.create_state_graph(*this);

    return begin_graph(
        std::move(state_graph_value),
        configuration.get_start_state_id(),
        configuration.get_subscription());
}

bool ButtonStateMachine::begin_graph(
    ButtonStateGraph&& state_graph_arg,
    ButtonStateId start_state_id,
    ButtonSubscription callback)
{
    if (
        is_started ||
        !state_graph_arg.belongs_to(*this) ||
        !state_graph_arg.contains_state(start_state_id) ||
        !configure_gpio())
    {
        return false;
    }

    state_graph = std::make_unique<ButtonStateGraph>(
        std::move(state_graph_arg));
    subscription = callback;
    is_pressed_flag = is_pressed_pin_level(gpio_get_level(gpio_number));
    has_pending_interrupt = false;
    has_pending_state = false;
    current_state = nullptr;
    current_state_id = invalid_button_state_id;
    pending_state_id = invalid_button_state_id;

    if (!register_interrupt())
    {
        state_graph.reset();
        subscription = ButtonSubscription();
        return false;
    }

    is_started = true;
    set_state(start_state_id);
    apply_pending_state();
    return true;
}

void ButtonStateMachine::end()
{
    if (!is_started)
    {
        return;
    }

    unregister_interrupt();

    is_started = false;
    has_pending_interrupt = false;
    has_pending_state = false;
    current_state = nullptr;
    current_state_id = invalid_button_state_id;
    pending_state_id = invalid_button_state_id;
    subscription = ButtonSubscription();
    state_graph.reset();
}

void ButtonStateMachine::tick()
{
    if (!is_started)
    {
        return;
    }

    process_pending_interrupt();

    if (current_state != nullptr)
    {
        current_state->tick(get_current_milliseconds());
    }

    apply_pending_state();
}

bool ButtonStateMachine::set_state(ButtonStateId state_id)
{
    if (state_graph == nullptr || !state_graph->contains_state(state_id))
    {
        return false;
    }

    pending_state_id = state_id;
    has_pending_state = true;
    return true;
}

bool ButtonStateMachine::request_transition(ButtonEventId event_id)
{
    if (
        state_graph == nullptr ||
        current_state_id == invalid_button_state_id)
    {
        return false;
    }

    ButtonStateId target_state_id = invalid_button_state_id;

    if (
        !state_graph->try_get_target_state_id(
            current_state_id,
            event_id,
            target_state_id))
    {
        return false;
    }

    current_event_id = event_id;

    if (subscription.callback != nullptr)
    {
        subscription.callback(subscription.context, *this);
    }

    return set_state(target_state_id);
}

bool ButtonStateMachine::is_started_state_machine() const
{
    return is_started;
}

bool ButtonStateMachine::is_pressed() const
{
    return is_pressed_flag;
}

ButtonStateId ButtonStateMachine::get_current_state_id() const
{
    return current_state_id;
}

ButtonEventId ButtonStateMachine::get_current_event_id() const
{
    return current_event_id;
}

ButtonState* ButtonStateMachine::get_current_state()
{
    return current_state;
}

const ButtonState* ButtonStateMachine::get_current_state() const
{
    return current_state;
}

uint64_t ButtonStateMachine::get_current_milliseconds() const
{
    return static_cast<uint64_t>(esp_timer_get_time() / 1000LL);
}

bool ButtonStateMachine::configure_gpio()
{
    if (!GPIO_IS_VALID_GPIO(gpio_number) || pressed_level > 1U)
    {
        return false;
    }

    gpio_config_t gpio_configuration = {};
    gpio_configuration.pin_bit_mask =
        1ULL << static_cast<uint32_t>(gpio_number);
    gpio_configuration.mode = GPIO_MODE_INPUT;
    gpio_configuration.pull_up_en =
        pull_mode == GPIO_PULLUP_ONLY ||
        pull_mode == GPIO_PULLUP_PULLDOWN
        ? GPIO_PULLUP_ENABLE
        : GPIO_PULLUP_DISABLE;
    gpio_configuration.pull_down_en =
        pull_mode == GPIO_PULLDOWN_ONLY ||
        pull_mode == GPIO_PULLUP_PULLDOWN
        ? GPIO_PULLDOWN_ENABLE
        : GPIO_PULLDOWN_DISABLE;
    gpio_configuration.intr_type = GPIO_INTR_ANYEDGE;

    return gpio_config(&gpio_configuration) == ESP_OK;
}

bool ButtonStateMachine::register_interrupt()
{
    const esp_err_t install_result = gpio_install_isr_service(0);

    if (
        install_result != ESP_OK &&
        install_result != ESP_ERR_INVALID_STATE)
    {
        return false;
    }

    return gpio_isr_handler_add(
        gpio_number,
        on_pin_voltage_changed_interrupt,
        this) == ESP_OK;
}

void ButtonStateMachine::unregister_interrupt()
{
    gpio_isr_handler_remove(gpio_number);
}

void ButtonStateMachine::on_pin_voltage_changed_interrupt(void* context)
{
    ButtonStateMachine* button_state_machine =
        static_cast<ButtonStateMachine*>(context);

    if (button_state_machine != nullptr)
    {
        button_state_machine->capture_pin_change_from_interrupt();
    }
}

void ButtonStateMachine::capture_pin_change_from_interrupt()
{
    portENTER_CRITICAL_ISR(&interrupt_lock);
    interrupted_pin_level = gpio_get_level(gpio_number);
    last_interrupt_microseconds = esp_timer_get_time();
    has_pending_interrupt = true;
    portEXIT_CRITICAL_ISR(&interrupt_lock);
}

void ButtonStateMachine::process_pending_interrupt()
{
    if (!has_pending_interrupt)
    {
        return;
    }

    portENTER_CRITICAL(&interrupt_lock);
    const int64_t interrupt_microseconds = last_interrupt_microseconds;
    const int interrupted_pin_level_value = interrupted_pin_level;
    portEXIT_CRITICAL(&interrupt_lock);

    const int stable_pin_level = gpio_get_level(gpio_number);

    if (stable_pin_level != interrupted_pin_level_value)
    {
        return;
    }

    portENTER_CRITICAL(&interrupt_lock);

    if (last_interrupt_microseconds == interrupt_microseconds)
    {
        has_pending_interrupt = false;
    }

    portEXIT_CRITICAL(&interrupt_lock);
    is_pressed_flag = is_pressed_pin_level(stable_pin_level);
}

bool ButtonStateMachine::is_pressed_pin_level(int pin_level) const
{
    return static_cast<uint32_t>(pin_level) == pressed_level;
}

void ButtonStateMachine::apply_pending_state()
{
    if (!has_pending_state || state_graph == nullptr)
    {
        return;
    }

    ButtonState* next_state = state_graph->find_state(pending_state_id);

    if (next_state == nullptr)
    {
        has_pending_state = false;
        pending_state_id = invalid_button_state_id;
        return;
    }

    if (current_state != nullptr)
    {
        current_state->exit();

        if (!current_state->can_be_disposed())
        {
            return;
        }
    }

    const ButtonStateId next_state_id = pending_state_id;
    has_pending_state = false;
    pending_state_id = invalid_button_state_id;
    current_state = next_state;
    current_state_id = next_state_id;

    current_state->prepare_for_enter();
    current_state->enter();
}

ButtonLocalData& ButtonStateMachine::get_local_data()
{
    return data;
}
