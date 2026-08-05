/**
 * @file scheduler.h
 * @brief 裸机周期调度器接口。
 *
 * 当前工程使用 `HAL_GetTick()` 实现简单周期调度。
 * 后续 FreeRTOS 化后，该模块可被任务调度替代。
 */
#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "bsp_system.h"

void scheduler_init(void);
void scheduler_run(void);

#endif
