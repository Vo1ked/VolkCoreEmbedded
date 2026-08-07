#include <stdbool.h>
#include <stdint.h>

#include <driver/gpio.h>
#include <esp_adc/adc_oneshot.h>
#include <esp_err.h>
#include <esp_log.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include <Animation/ValueAnimator.h>
#include <Input/ButtonStateMachine/ButtonStateMachine.h>
#include <Input/Callibration.h>
#include <Input/LDR.h>
#include <Math/Ease.h>
#include <Output/Blink.h>
#include <Output/PWM.h>
#include <Subscriptions/Subscriptions.h>
#include <Timing/AsyncDelay.h>
#include <Timing/EspTimerCounter.h>

static const char* const log_tag = "volk_core_example";

static async_delay_t async_delay;
static blink_t blink;
static pwm_t pulse_width_modulation;
static ease_t ease;
static value_animator_t value_animator;
static callibration_t calibration;
static ldr_t light_dependent_resistor;
static button_state_machine_t button_state_machine;
static adc_oneshot_unit_handle_t adc_unit_handle;

static void on_delay_completed(void* context)
{
    (void)context;
    ESP_LOGI(log_tag, "One-shot delay completed");
}

static void on_animation_value_changed(void* context, float value)
{
    pwm_t* pulse_width_modulation_instance = context;
    const esp_err_t result = pwm_set_level(
        pulse_width_modulation_instance,
        (uint32_t)value);

    if (result != ESP_OK)
    {
        ESP_LOGE(log_tag, "PWM update failed: %s", esp_err_to_name(result));
    }
}

static void on_light_value_changed(void* context, float value)
{
    (void)context;
    ESP_LOGI(log_tag, "LDR value: %.0f", (double)value);
}

static void on_calibration_completed(void* context, int value)
{
    ldr_t* light_dependent_resistor_instance = context;
    ESP_LOGI(log_tag, "Calibration value: %d", value);

    const value_subscription_t light_subscription = {
        .context = NULL,
        .callback = on_light_value_changed
    };

    const esp_err_t result = ldr_start(
        light_dependent_resistor_instance,
        light_subscription);

    if (result != ESP_OK)
    {
        ESP_LOGE(log_tag, "LDR start failed: %s", esp_err_to_name(result));
    }
}

static void on_button_event(
    void* context,
    button_state_machine_t* button_state_machine_instance,
    button_event_id_t event_id)
{
    (void)context;
    (void)button_state_machine_instance;
    ESP_LOGI(log_tag, "Button event: %u", (unsigned int)event_id);
}

void app_main(void)
{
    async_delay_config_t async_delay_configuration = {0};
    async_delay_configuration.time_counter = esp_timer_counter_create();
    async_delay_configuration.maximum_subscriptions_count = 16U;

    if (!async_delay_init(&async_delay, &async_delay_configuration))
    {
        ESP_LOGE(log_tag, "AsyncDelay initialization failed");
        return;
    }

    const subscription_t delay_subscription = {
        .context = NULL,
        .callback = on_delay_completed
    };
    async_delay_once(&async_delay, 1000U, delay_subscription, "Example delay");

    const blink_config_t blink_configuration = {
        .async_delay = &async_delay,
        .gpio_number = GPIO_NUM_2,
        .active_level = 1U
    };
    ESP_ERROR_CHECK(blink_init(&blink, &blink_configuration));
    ESP_ERROR_CHECK(blink_repeat(&blink, 3U, 200U, 200U));

    pwm_config_t pulse_width_modulation_configuration =
        pwm_default_configuration(GPIO_NUM_11);
    ESP_ERROR_CHECK(pwm_init(
        &pulse_width_modulation,
        &pulse_width_modulation_configuration));

    if (!ease_init(&ease))
    {
        ESP_LOGE(log_tag, "Ease initialization failed");
        return;
    }

    ESP_LOGI(
        log_tag,
        "Quadratic ease at 0.5: %.2f",
        ease_get_value(&ease, 0.5, EASE_QUADRATIC_IN_OUT));

    const value_animator_config_t value_animator_configuration = {
        .async_delay = &async_delay,
        .update_interval_milliseconds = 16U
    };

    if (!value_animator_init(&value_animator, &value_animator_configuration))
    {
        ESP_LOGE(log_tag, "ValueAnimator initialization failed");
        return;
    }

    const value_subscription_t animation_subscription = {
        .context = &pulse_width_modulation,
        .callback = on_animation_value_changed
    };
    value_animator_animate(
        &value_animator,
        0.0F,
        255.0F,
        2000U,
        EASE_SINE_IN_OUT,
        animation_subscription);

    const adc_oneshot_unit_init_cfg_t adc_unit_configuration = {
        .unit_id = ADC_UNIT_1,
        .ulp_mode = ADC_ULP_MODE_DISABLE
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(
        &adc_unit_configuration,
        &adc_unit_handle));

    callibration_config_t calibration_configuration =
        callibration_default_configuration(
            &async_delay,
            adc_unit_handle,
            ADC_CHANNEL_9);
    ESP_ERROR_CHECK(callibration_init(
        &calibration,
        &calibration_configuration));

    ldr_config_t light_dependent_resistor_configuration =
        ldr_default_configuration(
            &async_delay,
            adc_unit_handle,
            ADC_CHANNEL_9);
    ESP_ERROR_CHECK(ldr_init(
        &light_dependent_resistor,
        &light_dependent_resistor_configuration));

    const integer_subscription_t calibration_subscription = {
        .context = &light_dependent_resistor,
        .callback = on_calibration_completed
    };
    ESP_ERROR_CHECK(callibration_calibrate(
        &calibration,
        calibration_subscription));

    button_state_machine_config_t button_configuration =
        button_state_machine_default_configuration(GPIO_NUM_4);
    button_configuration.enable_long_press = true;
    button_configuration.event_subscription.context = NULL;
    button_configuration.event_subscription.callback = on_button_event;

    ESP_ERROR_CHECK(button_state_machine_init(
        &button_state_machine,
        &button_configuration));
    ESP_ERROR_CHECK(button_state_machine_start(&button_state_machine));

    while (true)
    {
        async_delay_tick(&async_delay);
        button_state_machine_tick(&button_state_machine);
        vTaskDelay(pdMS_TO_TICKS(1U));
    }
}
