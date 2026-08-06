/**
 * @file FreeRTOSConfig.h
 * @brief STM32F407 工程的 FreeRTOS 基础配置。
 *
 * 当前 APP_FREERTOS_ENABLE 默认为 0，任务框架只完成创建接口，主循环仍
 * 使用现有裸机调度器。确认 Keil 编译和启动顺序后，再切换到 RTOS 调度。
 */
#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

#include "stm32f4xx.h"

#ifndef APP_FREERTOS_ENABLE
#define APP_FREERTOS_ENABLE 0
#endif

#define configUSE_PREEMPTION                    1
#define configUSE_IDLE_HOOK                    0
#define configUSE_TICK_HOOK                     0
#define configUSE_PASSIVE_IDLE_HOOK             0
#define configCPU_CLOCK_HZ                     ( SystemCoreClock )
#define configSYSTICK_CLOCK_HZ                 ( SystemCoreClock )
#define configTICK_RATE_HZ                     ( ( TickType_t ) 1000U )
#define configMAX_PRIORITIES                    6
#define configMINIMAL_STACK_SIZE                ( ( uint16_t ) 128U )
#define configTOTAL_HEAP_SIZE                   ( ( size_t ) 0U )
#define configMAX_TASK_NAME_LEN                 16
#define configTICK_TYPE_WIDTH_IN_BITS           TICK_TYPE_WIDTH_32_BITS
#define configIDLE_SHOULD_YIELD                 1
#define configUSE_MUTEXES                       0
#define configUSE_RECURSIVE_MUTEXES             0
#define configUSE_COUNTING_SEMAPHORES            0
#define configUSE_QUEUE_SETS                    0
#define configUSE_TIME_SLICING                  1
#define configUSE_TIMERS                        0
#define configUSE_TRACE_FACILITY                0
#define configUSE_STATS_FORMATTING_FUNCTIONS    0

#define configSUPPORT_STATIC_ALLOCATION         1
#define configSUPPORT_DYNAMIC_ALLOCATION        0
#define configAPPLICATION_ALLOCATED_HEAP        0
#define configCHECK_FOR_STACK_OVERFLOW          2
#define configUSE_MALLOC_FAILED_HOOK            0
#define configGENERATE_RUN_TIME_STATS           0

#define configPRIO_BITS                         4
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY 15
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY 5
#define configKERNEL_INTERRUPT_PRIORITY         ( configLIBRARY_LOWEST_INTERRUPT_PRIORITY << ( 8 - configPRIO_BITS ) )
#define configMAX_SYSCALL_INTERRUPT_PRIORITY    ( configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << ( 8 - configPRIO_BITS ) )

#define configASSERT( condition )               do { if ( ( condition ) == 0 ) { taskDISABLE_INTERRUPTS(); for ( ;; ) { } } } while ( 0 )

#define INCLUDE_vTaskDelay                     1
#define INCLUDE_xTaskDelayUntil                1
#define INCLUDE_vTaskDelete                    0
#define INCLUDE_xTaskGetSchedulerState         1
#define INCLUDE_uxTaskPriorityGet               0
#define INCLUDE_vTaskPrioritySet                0
#define INCLUDE_xTaskGetCurrentTaskHandle       0

#if (APP_FREERTOS_ENABLE == 1)
#define vPortSVCHandler                         SVC_Handler
#define xPortPendSVHandler                      PendSV_Handler
#endif

#endif /* FREERTOS_CONFIG_H */
