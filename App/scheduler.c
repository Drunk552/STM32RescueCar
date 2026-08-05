/**
 * @file scheduler.c
 * @brief 裸机周期任务调度器。
 *
 * 本模块通过任务表维护各业务函数的运行周期，适合作为当前裸机阶段的
 * 轻量调度方案。后续迁移到 FreeRTOS 时，任务表中的函数可以分别迁移到
 * 控制、传感器、视觉和通信任务中。
 */
#include "scheduler.h"

static uint8_t task_num;

/**
 * @brief 裸机调度任务项。
 */
typedef struct {
    void (*task_func)(void); /**< 任务函数指针。 */
    uint32_t rate_ms;        /**< 任务运行周期，单位 ms。 */
    uint32_t last_run;       /**< 上次运行时间，单位 ms。 */
} task_t;

static task_t scheduler_task[] =
{
    {mq2_proc, 50U, 0U},
    {motor_proc, 10U, 0U},
    {PS2_HandleControl, 20U, 0U},
    {LoRa_proc, 80U, 0U},
    {OpenMV_Process_With_Filter, 50U, 0U}
};

/**
 * @brief 初始化调度器任务数量。
 */
void scheduler_init(void)
{
    task_num = sizeof(scheduler_task) / sizeof(task_t);
}

/**
 * @brief 运行裸机周期调度器。
 *
 * 每次主循环调用时遍历任务表，达到周期的任务立即执行。
 * 当前调度器不支持优先级和阻塞隔离，因此通信等耗时操作需要尽量短。
 */
void scheduler_run(void)
{
    for (uint8_t i = 0; i < task_num; i++) {
        uint32_t now_time = HAL_GetTick();

        if (now_time >= scheduler_task[i].rate_ms + scheduler_task[i].last_run) {
            scheduler_task[i].last_run = now_time;
            scheduler_task[i].task_func();
        }
    }
}
