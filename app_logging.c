#include <stdio.h>
#include <stdarg.h>

#include "FreeRTOS.h"
#include "semphr.h"

#include "app_logging.h"

static SemaphoreHandle_t log_mutex = NULL;

void app_logging_init(void)
{
    log_mutex = xSemaphoreCreateMutex();
    configASSERT(log_mutex != NULL);
}

void app_log(const char *format, ...)
{
    va_list args;

    configASSERT(log_mutex != NULL);

    if (xSemaphoreTake(log_mutex, portMAX_DELAY) == pdTRUE)
    {
        va_start(args, format);
        vprintf(format, args);
        va_end(args);

        fflush(stdout);

        xSemaphoreGive(log_mutex);
    }
}
