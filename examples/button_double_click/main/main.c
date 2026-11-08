#include "double_click_config.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "volk_core/input/button_esp.h"
#include "volk_core/system/log_sender_esp.h"

static logger_t logger;
static button_state_machine_t button;
static button_esp_context_t hardware;
static button_state_context_t state_context;
static double_click_context_t clicks = {.click_window_milliseconds = 350U};

static void on_button(void *context, button_state_machine_t *instance, button_event_id_t event_id) {
	(void)instance;
	logger_t *event_logger = context;
	if (event_id == BUTTON_EVENT_SINGLE_CLICK) {
		logger_log(event_logger, "double_click", "Single click");
	} else if (event_id == BUTTON_EVENT_DOUBLE_CLICK) {
		logger_log(event_logger, "double_click", "Double click");
	}
}

void app_main(void) {
	const logger_config_t logging = {.log_sender = log_sender_esp_create(), .enable_logs = true, .log_level = LOGGER_LOG_LEVEL_LOG};
	if (!logger_init(&logger, &logging) || !logger_add_log_tag(&logger, "double_click") || !logger_add_log_tag(&logger, "button")) {
		return;
	}
	state_context = button_state_context_default_configuration();
	state_context.debounce_milliseconds = 30U;
	state_context.user_data = &clicks;
	button_state_machine_config_t configuration = button_state_machine_default_configuration(button_esp_create(&hardware, GPIO_NUM_8), &state_context);
	hardware.wakeup_task = xTaskGetCurrentTaskHandle();
	configuration.graph = double_click_config_create();
	configuration.logger = &logger;
	configuration.enable_logs = true;
	configuration.event_subscription = (button_event_subscription_t){.context = &logger, .callback = on_button};
	button_result_t result = button_state_machine_init(&button, &configuration);
	if (result == BUTTON_RESULT_OK) {
		result = button_state_machine_start(&button);
	}
	if (result != BUTTON_RESULT_OK) {
		logger_error(&logger, "double_click", "Button initialization/start failed");
		button_state_machine_deinit(&button);
		return;
	}
	while (true) {
		if (button_state_machine_tick(&button) != BUTTON_RESULT_OK) {
			logger_error(&logger, "double_click", "Button stopped after an input/state error");
			button_state_machine_deinit(&button);
			return;
		}
		ulTaskNotifyTake(pdTRUE, 1);
	}
}
