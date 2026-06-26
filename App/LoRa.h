#ifndef __LORA_H
#define __LORA_H

#include "bsp_system.h"





// 发送字符串
void LoRa_SendString(char* str);

// 发送格式化数据（类似printf）
void LoRa_Printf(const char *format, ...);


void LoRa_proc(void);
#endif

