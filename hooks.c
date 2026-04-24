#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "FreeRTOS.h"
#include "task.h"
#include "timers.h"

void vAssertCalled(const char * const pcFileName, unsigned long ulLine)
{
    printf("FreeRTOS assert failed: %s:%lu\n", pcFileName, ulLine);
    fflush(stdout);
    abort();
}

void vApplicationMallocFailedHook(void)
{
    printf("FreeRTOS malloc failed\n");
    fflush(stdout);
    abort();
}

void vApplicationIdleHook(void)
{
    /* Idle hook intentionally left empty. */
}

void vApplicationTickHook(void)
{
    /* Tick hook intentionally left empty. */
}

void vApplicationDaemonTaskStartupHook(void)
{
    /* Daemon task startup hook intentionally left empty. */
}

static StaticTask_t xIdleTaskTCB;
static StackType_t xIdleStack[configMINIMAL_STACK_SIZE];

void vApplicationGetIdleTaskMemory(StaticTask_t **ppxIdleTaskTCBBuffer,
                                   StackType_t **ppxIdleTaskStackBuffer,
                                   uint32_t *pulIdleTaskStackSize)
{
    *ppxIdleTaskTCBBuffer = &xIdleTaskTCB;
    *ppxIdleTaskStackBuffer = xIdleStack;
    *pulIdleTaskStackSize = configMINIMAL_STACK_SIZE;
}

static StaticTask_t xTimerTaskTCB;
static StackType_t xTimerStack[configTIMER_TASK_STACK_DEPTH];

void vApplicationGetTimerTaskMemory(StaticTask_t **ppxTimerTaskTCBBuffer,
                                    StackType_t **ppxTimerTaskStackBuffer,
                                    uint32_t *pulTimerTaskStackSize)
{
    *ppxTimerTaskTCBBuffer = &xTimerTaskTCB;
    *ppxTimerTaskStackBuffer = xTimerStack;
    *pulTimerTaskStackSize = configTIMER_TASK_STACK_DEPTH;
}
