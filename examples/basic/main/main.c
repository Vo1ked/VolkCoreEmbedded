#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include <driver/gpio.h>
#include <esp_err.h>
#include <esp_log.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include "volk_core/animation/value_animator.h"
#include "volk_core/input/adc_calibration.h"
#include "volk_core/input/button_esp.h"
#include "volk_core/input/button_state_machine.h"
#include "volk_core/input/long_press_button_config.h"
#include "volk_core/math/ease.h"
#include "volk_core/output/blink.h"
#include "volk_core/output/pwm.h"
#include "volk_core/output/pwm_esp.h"
#include "volk_core/subscriptions/subscriptions.h"
#include "volk_core/system/gpio_volk.h"
#include "volk_core/system/gpio_volk_esp.h"
#include "volk_core/system/log_sender_esp.h"
#include "volk_core/system/logger.h"
#include "volk_core/timing/async_delay.h"
#include "volk_core/timing/time_counter_esp.h"

static const char *const log_tag = "volk_core_example";

static async_delay_t async_delay;
static blink_t blink;
static gpio_esp_context_t blink_gpio_context;
static gpio_t generic_gpio;
static gpio_esp_context_t generic_gpio_context;
static logger_t logger;
static pwm_t pulse_width_modulation;
static pwm_esp_context_t pwm_esp_context;
static ease_t ease;
static value_animator_t value_animator;
static adc_calibration_t adc_calibration;
static button_state_machine_t button_state_machine;
static button_esp_context_t button_context;
static button_state_context_t button_state_context;
static adc_oneshot_unit_handle_t adc_unit_handle;

static void on_delay_completed(void *context) {
	(void)context;
	ESP_LOGI(log_tag, "One-shot delay completed");
}

static void on_animation_value_changed(void *context, float value) {
	pwm_t *pulse_width_modulation_instance = context;
	if (!pwm_set_level(pulse_width_modulation_instance, (uint32_t)value)) {
		ESP_LOGE(log_tag, "PWM update failed");
	}
}

static void on_adc_calibration_update(void *context, void *arg) {
	(void)context;
	const adc_calibration_data_t *data = arg;
	if (data != NULL) {
		ESP_LOGI(log_tag, "ADC raw: %d, voltage: %d mV", data->raw_value, data->voltage_millivolts);
	}
}

static void on_button_event(void *context, button_state_machine_t *button_state_machine_instance, button_event_id_t event_id) {
	(void)button_state_machine_instance;
	logger_t *event_logger = context;
	char message[48];
	snprintf(message, sizeof(message), "Application received button event: %u", (unsigned int)event_id);
	logger_log(event_logger, log_tag, message);
}

static bool initialize_logger(void) {
	const logger_config_t logger_configuration = {.log_sender = log_sender_esp_create(), .enable_logs = true, .log_level = LOGGER_LOG_LEVEL_LOG};
	if (!logger_init(&logger, &logger_configuration)) {
		ESP_LOGE(log_tag, "Logger initialization failed");
		return false;
	}

	return logger_add_log_tag(&logger, log_tag) && logger_add_log_tag(&logger, "async_delay") && logger_add_log_tag(&logger, "blink") && logger_add_log_tag(&logger, "button");
}

static void run_logger_example(void) { logger_log(&logger, log_tag, "Logger initialized"); }

static bool initialize_gpio(void) {
	const gpio_settings_t gpio_settings = {.adapter = gpio_esp_create(&generic_gpio_context, GPIO_NUM_12), .direction = GPIO_DIRECTION_OUTPUT, .pull = GPIO_PULL_NONE};

	if (!gpio_init(&generic_gpio, &gpio_settings)) {
		logger_error(&logger, log_tag, "Generic GPIO initialization failed");
		return false;
	}

	return true;
}

static bool run_gpio_example(void) {
	if (!gpio_write(&generic_gpio, false)) {
		logger_error(&logger, log_tag, "Generic GPIO write failed");
		return false;
	}

	logger_log(&logger, log_tag, "Generic GPIO initialized at low level");
	return true;
}

static bool initialize_async_delay(void) {
	const async_delay_config_t async_delay_configuration = {.time_counter = time_counter_esp_create(), .logger = &logger, .maximum_subscriptions_count = 16U, .enable_logs = true};

	if (!async_delay_init(&async_delay, &async_delay_configuration)) {
		logger_error(&logger, log_tag, "Async delay initialization failed");
		return false;
	}

	return true;
}

static bool run_async_delay_example(void) {
	const subscription_t delay_subscription = {.context = NULL, .callback = on_delay_completed};
	return async_delay_once(&async_delay, 1000U, delay_subscription, "Example delay") != 0U;
}

static bool initialize_blink(void) {
	const blink_config_t blink_configuration = {.async_delay = &async_delay, .gpio_adapter = gpio_esp_create(&blink_gpio_context, GPIO_NUM_2), .active_high = true, .logger = &logger, .enable_logs = true};

	if (!blink_init(&blink, &blink_configuration)) {
		logger_error(&logger, log_tag, "Blink initialization failed");
		return false;
	}

	return true;
}

static bool run_blink_example(void) { return blink_repeat(&blink, 3U, 200U, 200U); }

static bool initialize_pwm(void) {
	const pwm_config_t pulse_width_modulation_configuration = pwm_default_configuration(pwm_esp_create(&pwm_esp_context, GPIO_NUM_11));
	if (!pwm_init(&pulse_width_modulation, &pulse_width_modulation_configuration)) {
		logger_error(&logger, log_tag, "PWM initialization failed");
		return false;
	}

	return true;
}

static bool initialize_ease(void) {
	if (!ease_init(&ease)) {
		logger_error(&logger, log_tag, "Ease initialization failed");
		return false;
	}

	return true;
}

static void run_ease_example(void) { ESP_LOGI(log_tag, "Quadratic ease at 0.5: %.2f", ease_get_value(&ease, 0.5, EASE_QUADRATIC_IN_OUT)); }

static bool initialize_value_animator(void) {
	const value_animator_config_t value_animator_configuration = {.async_delay = &async_delay, .update_interval_milliseconds = 16U};

	if (!value_animator_init(&value_animator, &value_animator_configuration)) {
		logger_error(&logger, log_tag, "ValueAnimator initialization failed");
		return false;
	}

	return true;
}

static void run_value_animator_example(void) {
	const value_subscription_t animation_subscription = {.context = &pulse_width_modulation, .callback = on_animation_value_changed};
	value_animator_animate(&value_animator, 0.0F, 255.0F, 2000U, EASE_SINE_IN_OUT, animation_subscription);
}

static bool initialize_adc(void) {
	const adc_oneshot_unit_init_cfg_t adc_unit_configuration = {.unit_id = ADC_UNIT_1, .ulp_mode = ADC_ULP_MODE_DISABLE};
	if (adc_oneshot_new_unit(&adc_unit_configuration, &adc_unit_handle) != ESP_OK) {
		logger_error(&logger, log_tag, "ADC initialization failed");
		return false;
	}

	return true;
}

static bool initialize_adc_calibration(void) {
	const adc_calibration_config_t configuration = {.async_delay = &async_delay, .read_delay_milliseconds = 10U, .calibration_configuration = {.unit_id = ADC_UNIT_1, .chan = ADC_CHANNEL_9, .atten = ADC_ATTEN_DB_12, .bitwidth = ADC_BITWIDTH_DEFAULT}, .adc_handle = adc_unit_handle};

	if (adc_calibration_init(&adc_calibration, &configuration) != ESP_OK) {
		logger_error(&logger, log_tag, "ADC calibration initialization failed");
		return false;
	}

	return true;
}

static bool run_adc_calibration_example(void) {
	const arg_subscription_t update_subscription = {.context = NULL, .arg = NULL, .callback = on_adc_calibration_update};
	return adc_calibration_start(&adc_calibration, update_subscription) == ESP_OK;
}

static bool initialize_button(void) {
	button_state_context = button_state_context_default_configuration();
	button_state_machine_config_t button_configuration = button_state_machine_default_configuration(button_esp_create(&button_context, GPIO_NUM_4), &button_state_context);
	button_configuration.graph = long_press_button_config_create();
	button_context.wakeup_task = xTaskGetCurrentTaskHandle();
	button_configuration.logger = &logger;
	button_configuration.enable_logs = true;
	button_configuration.event_subscription.context = &logger;
	button_configuration.event_subscription.callback = on_button_event;

	if (button_state_machine_init(&button_state_machine, &button_configuration) != BUTTON_RESULT_OK) {
		logger_error(&logger, log_tag, "Button initialization failed");
		return false;
	}

	return true;
}

static bool run_button_example(void) { return button_state_machine_start(&button_state_machine) == BUTTON_RESULT_OK; }

static void run_event_loop(void) {
	while (true) {
		async_delay_tick(&async_delay);
		button_state_machine_tick(&button_state_machine);
		ulTaskNotifyTake(pdTRUE, 1);
	}
}

void app_main(void) {
	if (!initialize_logger()) {
		return;
	}
	run_logger_example();

	if (!initialize_gpio() || !run_gpio_example()) {
		return;
	}

	if (!initialize_async_delay() || !run_async_delay_example()) {
		return;
	}

	if (!initialize_blink() || !run_blink_example()) {
		return;
	}

	if (!initialize_pwm()) {
		return;
	}

	if (!initialize_ease()) {
		return;
	}
	run_ease_example();

	if (!initialize_value_animator()) {
		return;
	}
	run_value_animator_example();

	if (!initialize_adc() || !initialize_adc_calibration() || !run_adc_calibration_example()) {
		return;
	}

	if (!initialize_button() || !run_button_example()) {
		return;
	}

	run_event_loop();
}
