/**
 * @file freertos_app.h
 * @brief FreeRTOS 任务框架接口。
 */
#ifndef FREERTOS_APP_H
#define FREERTOS_APP_H

#include "FreeRTOS.h"
#include "task.h"

BaseType_t RTOS_AppInit(void);
void RTOS_AppStart(void);

#endif
