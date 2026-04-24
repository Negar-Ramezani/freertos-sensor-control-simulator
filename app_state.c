#include "FreeRTOS.h"
#include "task.h"

#include "app_state.h"

static volatile system_state_t current_system_state = SYSTEM_NORMAL;

const char *app_state_to_string(system_state_t state)
{
    switch (state)
    {
        case SYSTEM_NORMAL:
            return "NORMAL";

        case SYSTEM_WARNING:
            return "WARNING";

        case SYSTEM_ALERT:
            return "ALERT";

        case SYSTEM_FAULT:
            return "FAULT";

        default:
            return "UNKNOWN";
    }
}

void app_state_set(system_state_t new_state)
{
    taskENTER_CRITICAL();
    current_system_state = new_state;
    taskEXIT_CRITICAL();
}

system_state_t app_state_get(void)
{
    system_state_t state;

    taskENTER_CRITICAL();
    state = current_system_state;
    taskEXIT_CRITICAL();

    return state;
}
