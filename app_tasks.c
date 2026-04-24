#include <stdio.h>

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "timers.h"

#include "app_config.h"
#include "app_logging.h"
#include "app_state.h"

static void sensor_task(void *pvParameters);
static void process_task(void *pvParameters);
static void logger_task(void *pvParameters);
static void control_task(void *pvParameters);
static void event_task(void *pvParameters);
static void health_task(void *pvParameters);

static void diagnostic_timer_callback(TimerHandle_t xTimer);

typedef struct
{
    int raw_value;
    int filtered_value;
    system_state_t state;
} sensor_data_t;

static int fake_sensor_value = 20;

/* RTOS objects */
static QueueHandle_t sensor_queue = NULL;
static SemaphoreHandle_t event_semaphore = NULL;
static TimerHandle_t diagnostic_timer = NULL;

/* Heartbeats used by health monitor */
static volatile unsigned long sensor_heartbeat = 0;
static volatile unsigned long process_heartbeat = 0;
static volatile unsigned long logger_heartbeat = 0;
static volatile unsigned long control_heartbeat = 0;
static volatile unsigned long timer_heartbeat = 0;

static void diagnostic_timer_callback(TimerHandle_t xTimer)
{
    (void) xTimer;

    taskENTER_CRITICAL();
    timer_heartbeat++;
    taskEXIT_CRITICAL();
}

void app_create_tasks(void)
{
    BaseType_t status;

    sensor_queue = xQueueCreate(SENSOR_QUEUE_LENGTH, sizeof(sensor_data_t));
    configASSERT(sensor_queue != NULL);

    app_logging_init();

    event_semaphore = xSemaphoreCreateBinary();
    configASSERT(event_semaphore != NULL);

    diagnostic_timer = xTimerCreate(
        "DiagTimer",
        pdMS_TO_TICKS(DIAGNOSTIC_TIMER_PERIOD_MS),
        pdTRUE,
        NULL,
        diagnostic_timer_callback
    );
    configASSERT(diagnostic_timer != NULL);

    status = xTimerStart(diagnostic_timer, 0);
    configASSERT(status == pdPASS);

    status = xTaskCreate(sensor_task, "SensorTask", configMINIMAL_STACK_SIZE, NULL, tskIDLE_PRIORITY + 3, NULL);
    configASSERT(status == pdPASS);

    status = xTaskCreate(process_task, "ProcessTask", configMINIMAL_STACK_SIZE, NULL, tskIDLE_PRIORITY + 3, NULL);
    configASSERT(status == pdPASS);

    status = xTaskCreate(control_task, "ControlTask", configMINIMAL_STACK_SIZE, NULL, tskIDLE_PRIORITY + 2, NULL);
    configASSERT(status == pdPASS);

    status = xTaskCreate(logger_task, "LoggerTask", configMINIMAL_STACK_SIZE, NULL, tskIDLE_PRIORITY + 1, NULL);
    configASSERT(status == pdPASS);

    status = xTaskCreate(event_task, "EventTask", configMINIMAL_STACK_SIZE, NULL, tskIDLE_PRIORITY + 1, NULL);
    configASSERT(status == pdPASS);

    status = xTaskCreate(health_task, "HealthTask", configMINIMAL_STACK_SIZE, NULL, tskIDLE_PRIORITY + 2, NULL);
    configASSERT(status == pdPASS);
}

static void sensor_task(void *pvParameters)
{
    sensor_data_t message_to_send;

    (void) pvParameters;

    for (;;)
    {
        fake_sensor_value++;

        if (fake_sensor_value > 40)
        {
            fake_sensor_value = 20;
        }

        message_to_send.raw_value = fake_sensor_value;
        message_to_send.filtered_value = 0;
        message_to_send.state = SYSTEM_NORMAL;

        if (xQueueSend(sensor_queue,
                       &message_to_send,
                       pdMS_TO_TICKS(SENSOR_QUEUE_SEND_TIMEOUT_MS)) == pdPASS)
        {
            app_log("[SensorTask] sent raw value = %d\n", message_to_send.raw_value);
        }
        else
        {
            app_log("[SensorTask] queue send failed\n");
        }

        taskENTER_CRITICAL();
        sensor_heartbeat++;
        taskEXIT_CRITICAL();

        vTaskDelay(pdMS_TO_TICKS(SENSOR_TASK_PERIOD_MS));
    }
}

static void process_task(void *pvParameters)
{
    sensor_data_t received_message;
    int previous_value = 20;
    system_state_t calculated_state;

    (void) pvParameters;

    for (;;)
    {
        if (xQueueReceive(sensor_queue, &received_message, portMAX_DELAY) == pdPASS)
        {
            received_message.filtered_value =
                (previous_value + received_message.raw_value) / 2;

            if (app_state_get() == SYSTEM_FAULT)
            {
                received_message.state = SYSTEM_FAULT;
            }
            else
            {
                if (received_message.filtered_value < WARNING_THRESHOLD)
                {
                    calculated_state = SYSTEM_NORMAL;
                }
                else if (received_message.filtered_value < ALERT_THRESHOLD)
                {
                    calculated_state = SYSTEM_WARNING;
                }
                else
                {
                    calculated_state = SYSTEM_ALERT;
                }

                received_message.state = calculated_state;
                app_state_set(calculated_state);
            }

            app_log("[ProcessTask] raw = %d, filtered = %d, state = %s\n",
                    received_message.raw_value,
                    received_message.filtered_value,
                    app_state_to_string(received_message.state));

            previous_value = received_message.raw_value;

            taskENTER_CRITICAL();
            process_heartbeat++;
            taskEXIT_CRITICAL();
        }
    }
}

static void control_task(void *pvParameters)
{
    BaseType_t event_received;
    system_state_t state_snapshot;

    (void) pvParameters;

    for (;;)
    {
        event_received = xSemaphoreTake(event_semaphore,
                                        pdMS_TO_TICKS(CONTROL_TASK_WAIT_MS));

        if (event_received == pdTRUE)
        {
            state_snapshot = app_state_get();

            app_log("[ControlTask] external event received, current state = %s\n",
                    app_state_to_string(state_snapshot));

            if (state_snapshot == SYSTEM_ALERT)
            {
                app_log("[ControlTask] alert acknowledged by simulated external event\n");
            }
            else if (state_snapshot == SYSTEM_FAULT)
            {
                app_log("[ControlTask] event received but system is in FAULT state\n");
            }
        }

        taskENTER_CRITICAL();
        control_heartbeat++;
        taskEXIT_CRITICAL();
    }
}

static void logger_task(void *pvParameters)
{
    TickType_t last_wake_time;
    system_state_t state_snapshot;
    unsigned long timer_snapshot;

    (void) pvParameters;

    last_wake_time = xTaskGetTickCount();

    for (;;)
    {
        state_snapshot = app_state_get();

        taskENTER_CRITICAL();
        timer_snapshot = timer_heartbeat;
        logger_heartbeat++;
        taskEXIT_CRITICAL();

        app_log("[LoggerTask] system alive, tick = %lu, state = %s, timer_count = %lu\n",
                (unsigned long) xTaskGetTickCount(),
                app_state_to_string(state_snapshot),
                timer_snapshot);

        vTaskDelayUntil(&last_wake_time, pdMS_TO_TICKS(LOGGER_TASK_PERIOD_MS));
    }
}

static void event_task(void *pvParameters)
{
    TickType_t last_wake_time;

    (void) pvParameters;

    last_wake_time = xTaskGetTickCount();

    for (;;)
    {
        vTaskDelayUntil(&last_wake_time, pdMS_TO_TICKS(EVENT_TASK_PERIOD_MS));

        app_log("[EventTask] simulated external event generated\n");

        xSemaphoreGive(event_semaphore);
    }
}

static void health_task(void *pvParameters)
{
    TickType_t last_wake_time;

    unsigned long last_sensor_heartbeat = 0;
    unsigned long last_process_heartbeat = 0;
    unsigned long last_logger_heartbeat = 0;
    unsigned long last_control_heartbeat = 0;
    unsigned long last_timer_heartbeat = 0;

    unsigned long current_sensor_heartbeat;
    unsigned long current_process_heartbeat;
    unsigned long current_logger_heartbeat;
    unsigned long current_control_heartbeat;
    unsigned long current_timer_heartbeat;

    BaseType_t fault_detected;

    (void) pvParameters;

    last_wake_time = xTaskGetTickCount();

    for (;;)
    {
        vTaskDelayUntil(&last_wake_time, pdMS_TO_TICKS(HEALTH_TASK_PERIOD_MS));

        taskENTER_CRITICAL();
        current_sensor_heartbeat = sensor_heartbeat;
        current_process_heartbeat = process_heartbeat;
        current_logger_heartbeat = logger_heartbeat;
        current_control_heartbeat = control_heartbeat;
        current_timer_heartbeat = timer_heartbeat;
        taskEXIT_CRITICAL();

        fault_detected = pdFALSE;

        if (current_sensor_heartbeat == last_sensor_heartbeat)
        {
            fault_detected = pdTRUE;
            app_log("[HealthTask] fault: SensorTask heartbeat did not change\n");
        }

        if (current_process_heartbeat == last_process_heartbeat)
        {
            fault_detected = pdTRUE;
            app_log("[HealthTask] fault: ProcessTask heartbeat did not change\n");
        }

        if (current_logger_heartbeat == last_logger_heartbeat)
        {
            fault_detected = pdTRUE;
            app_log("[HealthTask] fault: LoggerTask heartbeat did not change\n");
        }

        if (current_control_heartbeat == last_control_heartbeat)
        {
            fault_detected = pdTRUE;
            app_log("[HealthTask] fault: ControlTask heartbeat did not change\n");
        }

        if (current_timer_heartbeat == last_timer_heartbeat)
        {
            fault_detected = pdTRUE;
            app_log("[HealthTask] fault: diagnostic timer heartbeat did not change\n");
        }

        if (fault_detected == pdTRUE)
        {
            if (app_state_get() != SYSTEM_FAULT)
            {
                app_state_set(SYSTEM_FAULT);
                app_log("[HealthTask] system state changed to FAULT\n");
            }
        }
        else
        {
            app_log("[HealthTask] all monitored tasks are alive\n");
        }

        last_sensor_heartbeat = current_sensor_heartbeat;
        last_process_heartbeat = current_process_heartbeat;
        last_logger_heartbeat = current_logger_heartbeat;
        last_control_heartbeat = current_control_heartbeat;
        last_timer_heartbeat = current_timer_heartbeat;
    }
}
