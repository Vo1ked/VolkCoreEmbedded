#pragma once
#include "FreeRTOS.h"
typedef void (*TaskFunction_t)(void *);
typedef struct fake_task_t {
	TaskFunction_t function;
	void *argument;
	UBaseType_t priority;
	configSTACK_DEPTH_TYPE stack_depth;
} *TaskHandle_t;
BaseType_t xTaskCreate(TaskFunction_t function, const char *name,
	configSTACK_DEPTH_TYPE depth, void *argument, UBaseType_t priority, TaskHandle_t *handle);
void vTaskDelete(TaskHandle_t task);
void vTaskDelay(TickType_t ticks);
TickType_t xTaskGetTickCount(void);
TaskHandle_t xTaskGetCurrentTaskHandle(void);
