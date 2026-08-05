/**
 * @file Openmv.c
 * @brief OpenMV 串口协议解析模块。
 *
 * 当前 OpenMV 协议为 3 字节短帧：`0xEF + data + 0xFE`。
 * `0xAA` 表示发现伤员，`0xBB` 表示解除发现状态。
 * UART4 中断中只维护轻量状态机，周期处理函数负责生成上报消息。
 */
#include "Openmv.h"

#define OPENMV_FRAME_HEAD       0xEFU
#define OPENMV_FRAME_TAIL       0xFEU
#define OPENMV_FOUND_PERSON     0xAAU
#define OPENMV_PERSON_CLEARED   0xBBU
#define OPENMV_REPORT_PERIOD_MS 1000U

static uint8_t rx_byte = 0U;
static uint8_t rx_state = STATE_IDLE;
static uint8_t temp_data = 0U;
volatile uint8_t found_person_flag = 0U;

/**
 * @brief 初始化 OpenMV 串口接收。
 *
 * 当前使用 UART4 单字节中断接收。后续如果协议变长，建议改为
 * UART DMA + IDLE，并将完整协议解析移动到视觉处理任务中。
 */
void OpenMV_Init(void)
{
    HAL_UART_Receive_IT(&huart4, &rx_byte, 1);
}

/**
 * @brief UART 接收完成回调，用于解析 OpenMV 短帧协议。
 * @param huart 触发回调的 UART 句柄。
 *
 * 当前协议只有 3 字节，因此回调中只维护轻量状态机并更新标志位。
 * 中断中不直接发送 LoRa，避免通信阻塞影响接收链路。
 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == UART4) {
        switch (rx_state) {
            case STATE_IDLE:
                if (rx_byte == OPENMV_FRAME_HEAD) {
                    rx_state = STATE_DATA;
                }
                break;

            case STATE_DATA:
                temp_data = rx_byte;
                rx_state = STATE_TAIL;
                break;

            case STATE_TAIL:
                if (rx_byte == OPENMV_FRAME_TAIL) {
                    if (temp_data == OPENMV_FOUND_PERSON) {
                        found_person_flag = 1U;
                    } else if (temp_data == OPENMV_PERSON_CLEARED) {
                        found_person_flag = 0U;
                    }
                }
                rx_state = STATE_IDLE;
                break;

            default:
                rx_state = STATE_IDLE;
                break;
        }

        HAL_UART_Receive_IT(&huart4, &rx_byte, 1);
    }
}

/**
 * @brief 周期处理 OpenMV 识别状态并发布上报消息。
 *
 * 发现伤员后按 1 秒周期发布报告，避免每次调度都触发 LoRa 发送。
 * 该函数只发布结构化消息，不直接处理通信细节。
 */
void OpenMV_Process_With_Filter(void)
{
    static uint32_t last_report_tick = 0U;
    ReportMessage_t report;
    uint32_t current_tick = HAL_GetTick();

    if ((found_person_flag == 1U) && ((current_tick - last_report_tick) >= OPENMV_REPORT_PERIOD_MS)) {
        report.type = REPORT_VICTIM_FOUND;
        report.timestamp = current_tick;
        report.mq2_voltage = mq2_value;
        report.victim_found = found_person_flag;
        AppReport_Publish(&report);

        last_report_tick = current_tick;
    }
}
