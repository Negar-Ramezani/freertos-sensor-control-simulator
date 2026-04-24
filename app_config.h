#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* Task periods */
#define SENSOR_TASK_PERIOD_MS             500
#define LOGGER_TASK_PERIOD_MS             1000
#define EVENT_TASK_PERIOD_MS              7000
#define CONTROL_TASK_WAIT_MS              1000
#define HEALTH_TASK_PERIOD_MS             2000

/* Queue configuration */
#define SENSOR_QUEUE_LENGTH               8
#define SENSOR_QUEUE_SEND_TIMEOUT_MS      100

/* Signal thresholds */
#define WARNING_THRESHOLD                 30
#define ALERT_THRESHOLD                   36

/* Software timer period */
#define DIAGNOSTIC_TIMER_PERIOD_MS        2000

#endif /* APP_CONFIG_H */
