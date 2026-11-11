#pragma once
#include "task.h"

/* Deterministic harness: workers run only when explicitly pumped. A pump stops
 * at an empty receive queue or self-deletion. This is not a scheduler/SMP test. */
void fake_rtos_run(TaskHandle_t task);
void fake_rtos_fail_allocation(unsigned nth_allocation);
size_t fake_rtos_live_allocations(void);
unsigned fake_rtos_waiting_sends(void);
