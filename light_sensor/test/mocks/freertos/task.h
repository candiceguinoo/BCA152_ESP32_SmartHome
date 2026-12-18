#ifndef MOCK_TASK_H
#define MOCK_TASK_H

#include "FreeRTOS.h"

typedef void (*TaskFunction_t)(void *);

int xTaskCreate(
    TaskFunction_t task,
    const char *name,
    unsigned int stack_depth,
    void *parameters,
    UBaseType_t priority,
    TaskHandle_t *task_handle
);

void vTaskDelay(unsigned int ticks);

#endif