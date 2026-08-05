/**
 * @file mq2.c
 * @brief MQ2 传感器 ADC 数据处理模块。
 *
 * ADC1 通过 DMA 将采样值写入 `DMA_buff`。本模块在周期任务中对缓冲区
 * 求平均并换算为电压值，然后通过上报队列发布传感器状态。
 */
#include "mq2.h"

uint32_t DMA_buff[30] = {0};
float mq2_value = 0.0f;

/**
 * @brief 周期处理 MQ2 ADC 采样数据。
 *
 * 每次计算前必须清零 `mq2_value`，否则会把历史结果累加到本次采样中。
 * 电压换算公式为：平均 ADC 值 * 参考电压 / 12 位 ADC 最大值。
 */
void mq2_proc(void)
{
    static uint32_t last_report_tick = 0U;
    uint32_t current_tick;
    ReportMessage_t report;

    mq2_value = 0.0f;

    for(int i = 0; i < 30; i++) {
        mq2_value += DMA_buff[i];
    }

    mq2_value = mq2_value / 30.0f * 5.0f / 4096.0f;

#if APP_DEBUG_ENABLE
    /* 调试输出默认关闭，避免周期任务中的 printf 影响实时性。 */
    printf("mq2_adc=%.2f\r\n", mq2_value);
#endif

    current_tick = HAL_GetTick();
    if ((current_tick - last_report_tick) >= 1000U) {
        report.type = REPORT_SENSOR_STATUS;
        report.timestamp = current_tick;
        report.mq2_voltage = mq2_value;
        report.victim_found = found_person_flag;
        AppReport_Publish(&report);
        last_report_tick = current_tick;
    }
}
