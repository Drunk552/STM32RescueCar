#include "Openmv.h"


uint8_t rx_byte = 0;
uint8_t rx_state = STATE_IDLE;
uint8_t temp_data = 0;
uint8_t found_person_flag = 0; 

// 初始化：启动 UART4 中断接收
void OpenMV_Init(void) {
    HAL_UART_Receive_IT(&huart4, &rx_byte, 1);
}

/**
 * @brief 串口中断回调函数 (由 HAL 库在收到数据时自动调用)
 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
    if (huart->Instance == UART4) {
        // --- 状态机解析协议 ---
        switch (rx_state) {
            case STATE_IDLE:
                if (rx_byte == 0xEF) rx_state = STATE_DATA; // 抓到头了
                break;

            case STATE_DATA:
                temp_data = rx_byte; // 存下中间的数据内容
                rx_state = STATE_TAIL;
                break;

            case STATE_TAIL:
                if (rx_byte == 0xFE) { // 确认尾部无误
                    if (temp_data == 0xAA) found_person_flag = 1;      // 发现伤员
                    else if (temp_data == 0xBB) found_person_flag = 0; // 伤员解除
                }
                rx_state = STATE_IDLE; // 回到初始状态，等待下一包
                break;

            default:
                rx_state = STATE_IDLE;
                break;
        }
        // 重新开启中断，迎接下一个字节
        HAL_UART_Receive_IT(&huart4, &rx_byte, 1);
    }
}

/**
 * @brief 1秒滤波上报逻辑
 * @note  放在 main.c 的 while(1) 中执行
 */
void OpenMV_Process_With_Filter(void) {
    static uint32_t last_report_tick = 0;
    
    if (found_person_flag == 1) {
        uint32_t current_tick = HAL_GetTick();
        
        // 间隔 1000ms 且标志位为 1 时才发送
        if (current_tick - last_report_tick >= 1000) {
            // 这里以后对接 GPS 坐标
            LoRa_Printf("Report: [发现伤员] | GPS: Lat:30.123, Lon:114.456\r\n");
            
            last_report_tick = current_tick;
        }
    }
}


