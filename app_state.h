#ifndef APP_STATE_H
#define APP_STATE_H

typedef enum
{
    SYSTEM_NORMAL = 0,
    SYSTEM_WARNING,
    SYSTEM_ALERT,
    SYSTEM_FAULT
} system_state_t;

const char *app_state_to_string(system_state_t state);
void app_state_set(system_state_t new_state);
system_state_t app_state_get(void);

#endif /* APP_STATE_H */
