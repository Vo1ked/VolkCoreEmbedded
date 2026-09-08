#include <stdbool.h>
#include <stdint.h>

#include <driver/gpio.h>
#include <esp_err.h>
#include <esp_log.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include "volk_core/animation/value_animator.h"
#include "volk_core/input/button_state_machine.h"
#include "volk_core/input/callibration.h"
#include "volk_core/input/ldr.h"
#include "volk_core/math/ease.h"
#include "volk_core/output/blink.h"
#include "volk_core/output/pwm.h"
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
static ease_t ease;
static value_animator_t value_animator;
static callibration_t calibration;
static ldr_t light_dependent_resistor;
static button_state_machine_t button_state_machine;
static adc_oneshot_unit_handle_t adc_unit_handle;

static void on_delay_completed(void *context) {
	(void)context;
	ESP_LOGI(log_tag, "One-shot delay completed");
}

static void on_animation_value_changed(void *context, float value) {
	pwm_t *pulse_width_modulation_instance = context;
	const esp_err_t result =
		pwm_set_level(pulse_width_modulation_instance, (uint32_t)value);

	if (result != ESP_OK) {
		ESP_LOGE(log_tag, "PWM update failed: %s", esp_err_to_name(result));
	}
}

static void on_light_value_changed(void *context, float value) {
	(void)context;
	ESP_LOGI(log_tag, "LDR value: %.0f", (double)value);
}

static void on_calibration_completed(void *context, int value) {
	ldr_t *light_dependent_resistor_instance = context;
	ESP_LOGI(log_tag, "Calibration value: %d", value);

	const value_subscription_t light_subscription = {
		.context = NULL, .callback = on_light_value_changed};

	const esp_err_t result =
		ldr_start(light_dependent_resistor_instance, light_subscription);

	if (result != ESP_OK) {
		ESP_LOGE(log_tag, "LDR start failed: %s", esp_err_to_name(result));
	}
}

static void on_button_event(void *context,
				button_state_machine_t *button_state_machine_instance,
				button_event_id_t event_id) {
	(void)context;
	(void)button_state_machine_instance;
	ESP_LOGI(log_tag, "Button event: %u", (unsigned int)event_id);
}

static bool initialize_logger(void) {
	const logger_config_t logger_configuration = {.log_sender =
													  log_sender_esp_create()};
	if (!logger_init(&logger, &logger_configuration)) {
		ESP_LOGE(log_tag, "Logger initialization failed");
		return false;
	}

	return true;
}

static void run_logger_example(void) {
	logger_log(&logger, log_tag, "Logger initialized");
}

static bool initialize_gpio(void) {
	const gpio_settings_t gpio_settings = {
		.adapter = gpio_esp_create(&generic_gpio_context, GPIO_NUM_12),
		.direction = GPIO_DIRECTION_OUTPUT,
		.pull = GPIO_PULL_NONE};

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
	const async_delay_config_t async_delay_configuration = {
		.time_counter = time_counter_esp_create(),
		.logger = &logger,
		.maximum_subscriptions_count = 16U,
		.enable_logs = true};

	if (!async_delay_init(&async_delay, &async_delay_configuration)) {
		logger_error(&logger, log_tag, "AsyncDelay initialization failed");
		return false;
	}

	return true;
}

static bool run_async_delay_example(void) {
	const subscription_t delay_subscription = {.context = NULL,
											   .callback = on_delay_completed};
	return async_delay_once(&async_delay, 1000U, delay_subscription,
							"Example delay") != 0U;
}

static bool initialize_blink(void) {
	const blink_config_t blink_configuration = {
		.async_delay = &async_delay,
		.gpio_adapter = gpio_esp_create(&blink_gpio_context, GPIO_NUM_2),
		.active_high = true,
		.logger = &logger,
		.enable_logs = true};

	if (!blink_init(&blink, &blink_configuration)) {
		logger_error(&logger, log_tag, "Blink initialization failed");
		return false;
	}

	return true;
}

static bool run_blink_example(void) {
	return blink_repeat(&blink, 3U, 200U, 200U);
}

static bool initialize_pwm(void) {
	const pwm_config_t pulse_width_modulation_configuration = pwm_default_configuration(GPIO_NUM_11);
	if (pwm_init(&pulse_width_modulation,&pulse_width_modulation_configuration) != ESP_OK) {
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

static void run_ease_example(void) {
	ESP_LOGI(log_tag, "Quadratic ease at 0.5: %.2f", ease_get_value(&ease, 0.5, EASE_QUADRATIC_IN_OUT));
}

static bool initialize_value_animator(void) {
	const value_animator_config_t value_animator_configuration = {
		.async_delay = &async_delay, .update_interval_milliseconds = 16U};

	if (!value_animator_init(&value_animator, &value_animator_configuration)) {
		logger_error(&logger, log_tag, "ValueAnimator initialization failed");
		return false;
	}

	return true;
}

static void run_value_animator_example(void) {
	const value_subscription_t animation_subscription = {
		.context = &pulse_width_modulation,
		.callback = on_animation_value_changed};
	value_animator_animate(&value_animator, 0.0F, 255.0F, 2000U,
						   EASE_SINE_IN_OUT, animation_subscription);
}

static bool initialize_adc(void) {
	const adc_oneshot_unit_init_cfg_t adc_unit_configuration = {
		.unit_id = ADC_UNIT_1, .ulp_mode = ADC_ULP_MODE_DISABLE};
	if (adc_oneshot_new_unit(&adc_unit_configuration, &adc_unit_handle) !=
		ESP_OK) {
		logger_error(&logger, log_tag, "ADC initialization failed");
		return false;
	}

	return true;
}

static bool initialize_calibration(void) {
	const callibration_config_t calibration_configuration =
		callibration_default_configuration(&async_delay, adc_unit_handle,
										   ADC_CHANNEL_9);
	if (callibration_init(&calibration, &calibration_configuration) != ESP_OK) {
		logger_error(&logger, log_tag, "Calibration initialization failed");
		return false;
	}

	return true;
}

static bool initialize_ldr(void) {
	const ldr_config_t light_dependent_resistor_configuration =
		ldr_default_configuration(&async_delay, adc_unit_handle, ADC_CHANNEL_9);
	if (ldr_init(&light_dependent_resistor,
			 &light_dependent_resistor_configuration) != ESP_OK) {
		logger_error(&logger, log_tag, "LDR initialization failed");
		return false;
	}

	return true;
}

static bool run_calibration_example(void) {
	const integer_subscription_t calibration_subscription = {
		.context = &light_dependent_resistor,
		.callback = on_calibration_completed};
	return callibration_calibrate(&calibration, calibration_subscription) ==
		   ESP_OK;
}

static bool initialize_button(void) {
	button_state_machine_config_t button_configuration =
		button_state_machine_default_configuration(GPIO_NUM_4);
	button_configuration.enable_long_press = true;
	button_configuration.event_subscription.context = NULL;
	button_configuration.event_subscription.callback = on_button_event;

	if (button_state_machine_init(&button_state_machine, &button_configuration) !=
		ESP_OK) {
		logger_error(&logger, log_tag, "Button initialization failed");
		return false;
	}

	return true;
}

static bool run_button_example(void) {
	return button_state_machine_start(&button_state_machine) == ESP_OK;
}

static void run_event_loop(void) {
	while (true) {
		async_delay_tick(&async_delay);
		button_state_machine_tick(&button_state_machine);
		vTaskDelay(pdMS_TO_TICKS(1U));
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

	if (!initialize_adc() || !initialize_calibration() || !initialize_ldr() ||
		!run_calibration_example()) {
		return;
	}

	if (!initialize_button() || !run_button_example()) {
		return;
	}

	run_event_loop();
}
