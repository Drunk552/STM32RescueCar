/**
 * @file LoRa.h
 * @brief LoRa 通信发送模块接口。
 *
 * 本模块只负责通过 USART3 发送数据，不负责业务状态判断。
 * OpenMV、MQ2 等模块应通过 `ReportMessage_t` 发布上报消息。
 */
#ifndef __LORA_H
#define __LORA_H

#include "bsp_system.h"
#include "app_report.h"

void LoRa_SendString(const char* str);
void LoRa_Printf(const char *format, ...);
void LoRa_SendReport(const ReportMessage_t *message);
void LoRa_proc(void);

#endif
