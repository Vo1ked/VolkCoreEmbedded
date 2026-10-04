#include "volk_core/input/button_stm.h"

static uint32_t lock_interrupts(void) {
	const uint32_t previous = __get_PRIMASK();
	__disable_irq();
	return previous;
}

static void unlock_interrupts(uint32_t previous) { __set_PRIMASK(previous); }

static button_sample_t current_sample(button_stm_context_t *context) { return (button_sample_t){.milliseconds = HAL_GetTick(), .level = HAL_GPIO_ReadPin(context->gpio.port, context->gpio.pin) == GPIO_PIN_SET}; }

static uint32_t native_pull(gpio_pull_t pull) { return pull == GPIO_PULL_UP ? GPIO_PULLUP : pull == GPIO_PULL_DOWN ? GPIO_PULLDOWN : GPIO_NOPULL; }

static button_result_t start_interrupts(void *argument, gpio_pull_t pull, button_sample_t *initial) {
	button_stm_context_t *context = argument;
	if (context->active) {
		return BUTTON_RESULT_INVALID_STATE;
	}
	if (context->edges.storage == NULL || context->edges.capacity == 0U) {
		return BUTTON_RESULT_INVALID_ARGUMENT;
	}
	const uint32_t previous = lock_interrupts();
	context->pull = pull;
	button_edge_queue_reset(&context->edges);
	GPIO_InitTypeDef settings = {.Pin = context->gpio.pin, .Mode = GPIO_MODE_IT_RISING_FALLING, .Pull = native_pull(pull), .Speed = GPIO_SPEED_FREQ_LOW};
	HAL_GPIO_Init(context->gpio.port, &settings);
	__HAL_GPIO_EXTI_CLEAR_IT(context->gpio.pin);
	*initial = current_sample(context);
	context->active = true;
	unlock_interrupts(previous);
	return BUTTON_RESULT_OK;
}

static button_result_t stop_interrupts(void *argument) {
	button_stm_context_t *context = argument;
	const uint32_t previous = lock_interrupts();
	context->active = false;
	/* GPIO_MODE_INPUT alone does not mask an EXTI line on STM32F4. */
	EXTI->IMR &= ~(uint32_t)context->gpio.pin;
	__HAL_GPIO_EXTI_CLEAR_IT(context->gpio.pin);
	GPIO_InitTypeDef settings = {.Pin = context->gpio.pin, .Mode = GPIO_MODE_INPUT, .Pull = native_pull(context->pull), .Speed = GPIO_SPEED_FREQ_LOW};
	HAL_GPIO_Init(context->gpio.port, &settings);
	unlock_interrupts(previous);
	return BUTTON_RESULT_OK;
}

static button_result_t read_sample(void *argument, button_sample_t *sample, bool *is_edge) {
	button_stm_context_t *context = argument;
	button_result_t result = BUTTON_RESULT_OK;
	const uint32_t previous = lock_interrupts();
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
	unlock_interrupts(previous);
	return result;
}

void button_stm_on_exti(button_stm_context_t *context, uint16_t pin) {
	if (context == NULL || pin != context->gpio.pin) {
		return;
	}
	const uint32_t previous = lock_interrupts();
	if (context->active) {
		/* Use HAL_GetTick directly here; the extending clock is task-owned. */
		button_edge_queue_push(&context->edges, current_sample(context));
	}
	unlock_interrupts(previous);
}

button_adapter_t button_stm_create(button_stm_context_t *context, GPIO_TypeDef *port, uint16_t pin) {
	if (context == NULL || port == NULL || pin == 0U || (pin & (pin - 1U)) != 0U) {
		return (button_adapter_t){0};
	}
	*context = (button_stm_context_t){0};
	context->edges.storage = context->default_edges;
	context->edges.capacity = sizeof(context->default_edges) / sizeof(context->default_edges[0]);
	return (button_adapter_t){.gpio = gpio_stm_create(&context->gpio, port, pin), .time_counter = time_counter_stm_create(&context->time_counter), .interrupt_context = context, .start_interrupts = start_interrupts, .stop_interrupts = stop_interrupts, .read_sample = read_sample};
}
