/**
 * @file app_report.h
 * @brief 应用层上报消息公共类型与接口。
 *
 * 本模块用于解耦业务模块和通信模块。OpenMV、MQ2 等模块只发布
 * 结构化报告消息，LoRa 模块统一消费并发送，避免业务逻辑直接依赖
 * 具体通信实现。
 */
#ifndef APP_REPORT_H
#define APP_REPORT_H

#include <stdint.h>

/**
 * @brief 上报消息类型。
 */
typedef enum {
    REPORT_NONE = 0,          /**< 空消息。 */
    REPORT_VICTIM_FOUND,      /**< OpenMV 检测到伤员。 */
    REPORT_SENSOR_STATUS,     /**< 传感器状态周期上报。 */
    REPORT_SYSTEM_HEARTBEAT   /**< 系统心跳上报。 */
} ReportType_t;

/**
 * @brief 应用层上报消息。
 *
 * 当前字段覆盖 OpenMV 伤员识别和 MQ2 电压上报需求。
 * 后续接入 GPS、编码器或系统状态时，可以在此结构中扩展字段。
 */
typedef struct {
    ReportType_t type;   /**< 上报消息类型。 */
    uint32_t timestamp;  /**< 消息产生时间，单位 ms。 */
    float mq2_voltage;   /**< MQ2 当前换算电压。 */
    uint8_t victim_found;/**< 是否发现伤员，1 表示发现。 */
} ReportMessage_t;

void AppReport_Init(void);
uint8_t AppReport_Publish(const ReportMessage_t *message);
uint8_t AppReport_Fetch(ReportMessage_t *message);
void AppReport_Process(void);

#endif
