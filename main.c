#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"

void app_create_tasks(void);

int main(void)
{
    printf("Starting FreeRTOS sensor/control simulator\n");

    app_create_tasks();

    vTaskStartScheduler();

    printf("Scheduler exited unexpectedly\n");

    for (;;)
    {
    }

    return 0;
}
