#include "volk_core/input/button_esp.h"

#include "esp_err.h"
#include "esp_timer.h"
#include "volk_core/timing/time_counter_esp.h"

static button_sample_t current_sample(button_esp_context_t *context) { return (button_sample_t){.milliseconds = (uint32_t)(esp_timer_get_time() / 1000), .level = gpio_get_level(context->gpio.pin) != 0}; }

static void on_gpio_interrupt(void *argument) {
	button_esp_context_t *context = argument;
	BaseType_t wakeup = pdFALSE;
	portENTER_CRITICAL_ISR(&context->lock);
	if (context->active) {
		button_edge_queue_push(&context->edges, current_sample(context));
		if (context->wakeup_task != NULL) {
			vTaskNotifyGiveFromISR(context->wakeup_task, &wakeup);
		}
	}
	portEXIT_CRITICAL_ISR(&context->lock);
	if (wakeup == pdTRUE) {
		portYIELD_FROM_ISR();
	}
}

static button_result_t start_interrupts(void *argument, gpio_pull_t pull, button_sample_t *initial) {
	button_esp_context_t *context = argument;
	(void)pull;
	if (context->active || context->handler_added) {
		return BUTTON_RESULT_INVALID_STATE;
	}
	if (context->edges.storage == NULL || context->edges.capacity == 0U) {
		return BUTTON_RESULT_INVALID_ARGUMENT;
	}
	const esp_err_t service_result = gpio_install_isr_service(0);
	if (service_result != ESP_OK && service_result != ESP_ERR_INVALID_STATE) {
		return BUTTON_RESULT_IO_ERROR;
	}
	if (gpio_set_intr_type(context->gpio.pin, GPIO_INTR_ANYEDGE) != ESP_OK) {
		return BUTTON_RESULT_IO_ERROR;
	}
	if (gpio_isr_handler_add(context->gpio.pin, on_gpio_interrupt, context) != ESP_OK) {
		gpio_set_intr_type(context->gpio.pin, GPIO_INTR_DISABLE);
		return BUTTON_RESULT_IO_ERROR;
	}
	context->handler_added = true;
	portENTER_CRITICAL(&context->lock);
	button_edge_queue_reset(&context->edges);
	*initial = current_sample(context);
	context->active = true;
	portEXIT_CRITICAL(&context->lock);
	return BUTTON_RESULT_OK;
}

static button_result_t stop_interrupts(void *argument) {
	button_esp_context_t *context = argument;
	portENTER_CRITICAL(&context->lock);
	context->active = false;
	portEXIT_CRITICAL(&context->lock);
	const esp_err_t disable_result = gpio_intr_disable(context->gpio.pin);
	if (context->handler_added) {
		if (gpio_isr_handler_remove(context->gpio.pin) != ESP_OK) {
			return BUTTON_RESULT_IO_ERROR;
		}
		context->handler_added = false;
	}
	return disable_result == ESP_OK ? BUTTON_RESULT_OK : BUTTON_RESULT_IO_ERROR;
}

static button_result_t read_sample(void *argument, button_sample_t *sample, bool *is_edge) {
	button_esp_context_t *context = argument;
	button_result_t result = BUTTON_RESULT_OK;
	portENTER_CRITICAL(&context->lock);
	if (!context->active) {
		result = BUTTON_RESULT_INVALID_STATE;
	} else if (context->edges.overflow) {
		result = BUTTON_RESULT_EDGE_OVERFLOW;
	} else {
		*is_edge = button_edge_queue_pop(&context->edges, sample);
		if (!*is_edge) {
			*sample = current_sample(context);
		}
	}
	portEXIT_CRITICAL(&context->lock);
	return result;
}

button_adapter_t button_esp_create(button_esp_context_t *context, gpio_num_t pin) {
	if (context == NULL || !GPIO_IS_VALID_GPIO(pin)) {
		return (button_adapter_t){0};
	}
	*context = (button_esp_context_t){.lock = portMUX_INITIALIZER_UNLOCKED};
	context->edges.storage = context->default_edges;
	context->edges.capacity = sizeof(context->default_edges) / sizeof(context->default_edges[0]);
	return (button_adapter_t){.gpio = gpio_esp_create(&context->gpio, pin), .time_counter = time_counter_esp_create(), .interrupt_context = context, .start_interrupts = start_interrupts, .stop_interrupts = stop_interrupts, .read_sample = read_sample};
}
