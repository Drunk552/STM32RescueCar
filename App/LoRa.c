/**
 * @file LoRa.c
 * @brief LoRa 串口上报模块。
 *
 * 本模块通过 USART3 发送文本上报数据。业务模块不直接拼接和发送 LoRa 数据，
 * 而是发布 `ReportMessage_t`，由本模块统一转换为串口文本。
 */
#include "LoRa.h"

/**
 * @brief 通过 LoRa 串口发送字符串。
 * @param str 待发送的以 `\0` 结尾的字符串。
 */
void LoRa_SendString(const char* str)
{
    HAL_UART_Transmit(&huart3, (uint8_t*)str, strlen(str), 100);
}

/**
 * @brief LoRa 格式化发送接口。
 * @param format printf 风格格式字符串。
 *
 * 使用 `vsnprintf` 限制缓冲区长度，避免格式化字符串过长导致栈缓冲区溢出。
 */
void LoRa_Printf(const char *format, ...)
{
    char buf[128];
    va_list arg;
    va_start(arg, format);
    vsnprintf(buf, sizeof(buf), format, arg);
    va_end(arg);

    LoRa_SendString(buf);
}

/**
 * @brief 将结构化上报消息转换为 LoRa 文本并发送。
 * @param message 待发送的上报消息。
 *
 * 本函数只负责消息格式化，不判断业务状态。后续如果改为 JSON 或二进制协议，
 * 只需要集中修改这里。
 */
void LoRa_SendReport(const ReportMessage_t *message)
{
    if (message == 0) {
        return;
    }

    switch (message->type) {
        case REPORT_VICTIM_FOUND:
            LoRa_Printf("Report: victim_found=%d,mq2=%.2f,tick=%lu\r\n",
                        message->victim_found,
                        message->mq2_voltage,
                        message->timestamp);
            break;

        case REPORT_SENSOR_STATUS:
            LoRa_Printf("Sensor: mq2=%.2f,tick=%lu\r\n",
                        message->mq2_voltage,
                        message->timestamp);
            break;

        case REPORT_SYSTEM_HEARTBEAT:
            LoRa_Printf("Heartbeat: tick=%lu\r\n", message->timestamp);
            break;

        default:
            break;
    }
}

/**
 * @brief LoRa 周期处理函数。
 *
 * 当前由裸机调度器周期调用，用于消费上报队列。
 * 后续 FreeRTOS 化后，该函数逻辑可迁移到低优先级通信任务中。
 */
void LoRa_proc(void)
{
    AppReport_Process();
}
