#include "volk_core/output/blink.h"

#include <stddef.h>
#include <string.h>

static const char *const log_tag = "blink";

static void send_log(blink_t *blink, log_message_type_t message_type,
					 const char *message) {
	if (blink == NULL || !blink->configuration.enable_logs ||
		blink->configuration.logger == NULL) {
		return;
	}

	switch (message_type) {
	case LOG_MESSAGE_TYPE_LOG:
		logger_log(blink->configuration.logger, log_tag, message);
		break;
	case LOG_MESSAGE_TYPE_WARNING:
		logger_warning(blink->configuration.logger, log_tag, message);
		break;
	case LOG_MESSAGE_TYPE_ERROR:
		logger_error(blink->configuration.logger, log_tag, message);
		break;
	default:
		break;
	}
}

static bool schedule_once(blink_t *blink, uint64_t delay_milliseconds,
						  async_delay_callback_t callback, const char *name) {
	const subscription_t subscription = {.context = blink,
										 .callback = callback};
	blink->delay_subscription_id =
		async_delay_once(blink->configuration.async_delay, delay_milliseconds,
						 subscription, name);

	if (blink->delay_subscription_id == 0U) {
		blink_set_state(blink, DISABLED);
		send_log(blink, LOG_MESSAGE_TYPE_ERROR,
				 "Failed to schedule state change");
		return false;
	}

	return true;
}

static void finish_once(void *context) {
	blink_t *blink = (blink_t *)context;
	blink->delay_subscription_id = 0U;
	blink_set_state(blink, DISABLED);
}

static void finish_loop_state(void *context) {
	blink_t *blink = (blink_t *)context;
	blink->delay_subscription_id = 0U;

	const blink_state_t next_state =
		blink->current_state == ENABLED ? DISABLED : ENABLED;
	if (!blink_set_state(blink, next_state)) {
		return;
	}

	const uint64_t next_delay = next_state == ENABLED ? blink->on_milliseconds
													  : blink->off_milliseconds;
	schedule_once(blink, next_delay, finish_loop_state,
				  next_state == ENABLED ? "Loop Blink On" : "Loop Blink Off");
}

static void finish_repeat_state(void *context) {
	blink_t *blink = (blink_t *)context;
	blink->delay_subscription_id = 0U;

	if (blink->current_state == ENABLED) {
		if (!blink_set_state(blink, DISABLED)) {
			return;
		}

		blink->completed_blink_count++;

		if (blink->completed_blink_count >= blink->target_blink_count) {
			send_log(blink, LOG_MESSAGE_TYPE_LOG, "Repeat completed");
			return;
		}

		schedule_once(blink, blink->off_milliseconds, finish_repeat_state,
					  "Repeat Blink Off");
		return;
	}

	if (!blink_set_state(blink, ENABLED)) {
		return;
	}

	schedule_once(blink, blink->on_milliseconds, finish_repeat_state,
				  "Repeat Blink On");
}

bool blink_init(blink_t *blink, const blink_config_t *configuration) {
	if (blink == NULL || configuration == NULL ||
		configuration->async_delay == NULL) {
		return false;
	}

	memset(blink, 0, sizeof(*blink));
	blink->configuration = *configuration;
	blink->current_state = DISABLED;

	const gpio_settings_t gpio_settings = {.adapter =
											   configuration->gpio_adapter,
										   .direction = GPIO_DIRECTION_OUTPUT,
										   .pull = GPIO_PULL_NONE};
	if (!gpio_init(&blink->gpio, &gpio_settings)) {
		send_log(blink, LOG_MESSAGE_TYPE_ERROR, "GPIO initialization failed");
		return false;
	}

	blink->initialized = true;
	if (!blink_set_state(blink, DISABLED)) {
		blink->initialized = false;
		return false;
	}

	send_log(blink, LOG_MESSAGE_TYPE_LOG, "Initialized");
	return true;
}

bool blink_once(blink_t *blink, uint64_t on_milliseconds) {
	if (blink == NULL || !blink->initialized || on_milliseconds == 0U) {
		return false;
	}

	if (!blink_stop(blink) || !blink_set_state(blink, ENABLED)) {
		return false;
	}

	if (!schedule_once(blink, on_milliseconds, finish_once, "Blink Once")) {
		return false;
	}

	send_log(blink, LOG_MESSAGE_TYPE_LOG, "One-shot started");
	return true;
}

bool blink_repeat(blink_t *blink, uint32_t repeat_count,
				  uint64_t on_milliseconds, uint64_t off_milliseconds) {
	if (blink == NULL || !blink->initialized || repeat_count == 0U ||
		on_milliseconds == 0U || off_milliseconds == 0U) {
		return false;
	}

	if (!blink_stop(blink)) {
		return false;
	}

	blink->on_milliseconds = on_milliseconds;
	blink->off_milliseconds = off_milliseconds;
	blink->target_blink_count = repeat_count;
	blink->completed_blink_count = 0U;

	if (!blink_set_state(blink, ENABLED) ||
		!schedule_once(blink, on_milliseconds, finish_repeat_state,
					   "Repeat Blink On")) {
		return false;
	}

	send_log(blink, LOG_MESSAGE_TYPE_LOG, "Repeat started");
	return true;
}

bool blink_loop(blink_t *blink, uint64_t on_milliseconds,
				uint64_t off_milliseconds) {
	if (blink == NULL || !blink->initialized || on_milliseconds == 0U ||
		off_milliseconds == 0U) {
		return false;
	}

	if (!blink_stop(blink)) {
		return false;
	}

	blink->on_milliseconds = on_milliseconds;
	blink->off_milliseconds = off_milliseconds;

	if (!blink_set_state(blink, ENABLED) ||
		!schedule_once(blink, on_milliseconds, finish_loop_state,
					   "Loop Blink On")) {
		return false;
	}

	send_log(blink, LOG_MESSAGE_TYPE_LOG, "Loop started");
	return true;
}

bool blink_stop(blink_t *blink) {
	if (blink == NULL || !blink->initialized) {
		return false;
	}

	const bool was_running = blink->delay_subscription_id != 0U;
	if (was_running) {
		if (!async_delay_unsubscribe(blink->configuration.async_delay,
									 blink->delay_subscription_id)) {
			send_log(blink, LOG_MESSAGE_TYPE_WARNING,
					 "Delay subscription was not found while stopping");
		}

		blink->delay_subscription_id = 0U;
	}

	blink->completed_blink_count = 0U;
	blink->target_blink_count = 0U;

	const bool state_updated = blink_set_state(blink, DISABLED);
	if (was_running && state_updated) {
		send_log(blink, LOG_MESSAGE_TYPE_LOG, "Stopped");
	}

	return state_updated;
}

bool blink_set_state(blink_t *blink, blink_state_t state) {
	if (blink == NULL || !blink->initialized ||
		(state != DISABLED && state != ENABLED)) {
		return false;
	}

	const bool output_level = state == ENABLED
								  ? blink->configuration.active_high
								  : !blink->configuration.active_high;
	if (!gpio_write(&blink->gpio, output_level)) {
		send_log(blink, LOG_MESSAGE_TYPE_ERROR, "Failed to update GPIO state");
		return false;
	}

	blink->current_state = state;
	return true;
}

blink_state_t blink_get_state(const blink_t *blink) {
	return blink == NULL ? DISABLED : blink->current_state;
}

bool blink_is_running(const blink_t *blink) {
	return blink != NULL && blink->delay_subscription_id != 0U;
}
