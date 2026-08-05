/**
 * @file app_report.c
 * @brief 应用层上报消息队列。
 *
 * 当前工程仍是裸机调度，因此这里使用一个轻量环形队列缓存上报消息。
 * 该模块的职责是隔离 OpenMV/MQ2 等业务模块和 LoRa 通信模块，
 * 后续 FreeRTOS 化时可以平滑替换为 Queue。
 */
#include "app_report.h"
#include "LoRa.h"
#include "string.h"

#define APP_REPORT_QUEUE_SIZE 4U

static ReportMessage_t report_queue[APP_REPORT_QUEUE_SIZE];
static uint8_t report_head = 0U;
static uint8_t report_tail = 0U;
static uint8_t report_count = 0U;

/**
 * @brief 初始化上报消息队列。
 */
void AppReport_Init(void)
{
    report_head = 0U;
    report_tail = 0U;
    report_count = 0U;
    memset(report_queue, 0, sizeof(report_queue));
}

/**
 * @brief 发布一条上报消息。
 * @param message 待发布的上报消息。
 * @retval 1 发布成功。
 * @retval 0 参数为空或队列已满。
 *
 * 队列满时直接丢弃本次报告，避免通信拥塞反向阻塞电机控制链路。
 */
uint8_t AppReport_Publish(const ReportMessage_t *message)
{
    if (message == 0) {
        return 0U;
    }

    /* 队列满时丢弃新消息，后续 RTOS 化可增加丢包计数。 */
    if (report_count >= APP_REPORT_QUEUE_SIZE) {
        return 0U;
    }

    report_queue[report_tail] = *message;
    report_tail = (uint8_t)((report_tail + 1U) % APP_REPORT_QUEUE_SIZE);
    report_count++;
    return 1U;
}

/**
 * @brief 取出一条待发送的上报消息。
 * @param message 用于保存取出的消息。
 * @retval 1 成功取出消息。
 * @retval 0 参数为空或队列为空。
 */
uint8_t AppReport_Fetch(ReportMessage_t *message)
{
    if ((message == 0) || (report_count == 0U)) {
        return 0U;
    }

    *message = report_queue[report_head];
    report_head = (uint8_t)((report_head + 1U) % APP_REPORT_QUEUE_SIZE);
    report_count--;
    return 1U;
}

/**
 * @brief 处理队列中的所有待发送报告。
 *
 * 该函数由裸机调度器周期调用。当前直接调用 LoRa 发送接口，
 * 后续迁移到 FreeRTOS 后应放入低优先级通信任务中执行。
 */
void AppReport_Process(void)
{
    ReportMessage_t message;

    while (AppReport_Fetch(&message) != 0U) {
        LoRa_SendReport(&message);
    }
}
