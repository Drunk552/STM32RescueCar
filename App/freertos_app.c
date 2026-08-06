/**
 * @file freertos_app.c
 * @brief 控制、驱动、采集、视觉、通信和监控任务的空框架。
 *
 * 任务只保留周期和优先级边界，现有业务仍由裸机 scheduler 执行。后续迁移
 * 时应逐个替换任务体，并通过 Queue/TaskNotify 连接模块，避免一次改变全部控制链路。
 */
#include "freertos_app.h"

#define RTOS_CONTROL_STACK_WORDS 256U
#define RTOS_MOTOR_STACK_WORDS   256U
#define RTOS_SENSOR_STACK_WORDS  192U
#define RTOS_VISION_STACK_WORDS  192U
#define RTOS_COMM_STACK_WORDS    256U
#define RTOS_MONITOR_STACK_WORDS 192U

static StaticTask_t control_tcb;
static StaticTask_t motor_tcb;
static StaticTask_t sensor_tcb;
static StaticTask_t vision_tcb;
static StaticTask_t comm_tcb;
static StaticTask_t monitor_tcb;
static StackType_t control_stack[RTOS_CONTROL_STACK_WORDS];
static StackType_t motor_stack[RTOS_MOTOR_STACK_WORDS];
static StackType_t sensor_stack[RTOS_SENSOR_STACK_WORDS];
static StackType_t vision_stack[RTOS_VISION_STACK_WORDS];
static StackType_t comm_stack[RTOS_COMM_STACK_WORDS];
static StackType_t monitor_stack[RTOS_MONITOR_STACK_WORDS];
static StaticTask_t idle_tcb;
static StackType_t idle_stack[configMINIMAL_STACK_SIZE];
static const TickType_t control_period = pdMS_TO_TICKS(20U);
static const TickType_t motor_period = pdMS_TO_TICKS(10U);
static const TickType_t sensor_period = pdMS_TO_TICKS(50U);
static const TickType_t vision_period = pdMS_TO_TICKS(50U);
static const TickType_t comm_period = pdMS_TO_TICKS(80U);
static const TickType_t monitor_period = pdMS_TO_TICKS(100U);

static void ControlTask(void *argument);
static void MotorTask(void *argument);
static void SensorTask(void *argument);
static void VisionTask(void *argument);
static void CommTask(void *argument);
static void MonitorTask(void *argument);

static void rtos_task_delay_until(TickType_t *last_wake, TickType_t period_ticks)
{
    vTaskDelayUntil(last_wake, period_ticks);
}

BaseType_t RTOS_AppInit(void)
{
    if ( xTaskCreateStatic(ControlTask, "ControlTask", RTOS_CONTROL_STACK_WORDS, ( void * ) &control_period,
                           5U, control_stack, &control_tcb) == NULL ) return pdFAIL;
    if ( xTaskCreateStatic(MotorTask, "MotorTask", RTOS_MOTOR_STACK_WORDS, ( void * ) &motor_period,
                           5U, motor_stack, &motor_tcb) == NULL ) return pdFAIL;
    if ( xTaskCreateStatic(SensorTask, "SensorTask", RTOS_SENSOR_STACK_WORDS, ( void * ) &sensor_period,
                           3U, sensor_stack, &sensor_tcb) == NULL ) return pdFAIL;
    if ( xTaskCreateStatic(VisionTask, "VisionTask", RTOS_VISION_STACK_WORDS, ( void * ) &vision_period,
                           3U, vision_stack, &vision_tcb) == NULL ) return pdFAIL;
    if ( xTaskCreateStatic(CommTask, "CommTask", RTOS_COMM_STACK_WORDS, ( void * ) &comm_period,
                           2U, comm_stack, &comm_tcb) == NULL ) return pdFAIL;
    if ( xTaskCreateStatic(MonitorTask, "MonitorTask", RTOS_MONITOR_STACK_WORDS, ( void * ) &monitor_period,
                           2U, monitor_stack, &monitor_tcb) == NULL ) return pdFAIL;
    return pdPASS;
}

void RTOS_AppStart(void)
{
    vTaskStartScheduler();
}

static void ControlTask(void *argument)
{
    TickType_t last_wake = xTaskGetTickCount();
    const TickType_t period = *( ( const TickType_t * ) argument );
    for ( ;; ) rtos_task_delay_until(&last_wake, period);
}

static void MotorTask(void *argument)
{
    TickType_t last_wake = xTaskGetTickCount();
    const TickType_t period = *( ( const TickType_t * ) argument );
    for ( ;; ) rtos_task_delay_until(&last_wake, period);
}

static void SensorTask(void *argument)
{
    TickType_t last_wake = xTaskGetTickCount();
    const TickType_t period = *( ( const TickType_t * ) argument );
    for ( ;; ) rtos_task_delay_until(&last_wake, period);
}

static void VisionTask(void *argument)
{
    TickType_t last_wake = xTaskGetTickCount();
    const TickType_t period = *( ( const TickType_t * ) argument );
    for ( ;; ) rtos_task_delay_until(&last_wake, period);
}

static void CommTask(void *argument)
{
    TickType_t last_wake = xTaskGetTickCount();
    const TickType_t period = *( ( const TickType_t * ) argument );
    for ( ;; ) rtos_task_delay_until(&last_wake, period);
}

static void MonitorTask(void *argument)
{
    TickType_t last_wake = xTaskGetTickCount();
    const TickType_t period = *( ( const TickType_t * ) argument );
    for ( ;; ) rtos_task_delay_until(&last_wake, period);
}

void vApplicationGetIdleTaskMemory( StaticTask_t **idle_tcb_out,
                                    StackType_t **idle_stack_out,
                                    configSTACK_DEPTH_TYPE *idle_stack_size_out )
{
    *idle_tcb_out = &idle_tcb;
    *idle_stack_out = idle_stack;
    *idle_stack_size_out = configMINIMAL_STACK_SIZE;
}

void vApplicationStackOverflowHook(TaskHandle_t task, char *task_name)
{
    (void) task;
    (void) task_name;
    taskDISABLE_INTERRUPTS();
    for ( ;; ) {
    }
}
