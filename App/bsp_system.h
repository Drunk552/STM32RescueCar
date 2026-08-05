/**
 * @file bsp_system.h
 * @brief 应用层公共头文件。
 *
 * 本文件集中包含 App 层常用模块头文件和跨模块共享状态声明。
 * 新增模块时应优先保持接口清晰，避免在这里继续扩散无归属的全局变量。
 */
#ifndef BSP_SYSTEM_H
#define BSP_SYSTEM_H

#include "stdio.h"
#include "stdarg.h"
#include "string.h"
#include "main.h"
#include "spi.h"
#include "math.h"
#include <stdlib.h>
#include "usart.h"

#define APP_DEBUG_ENABLE 0

#include "scheduler.h"
#include "app_motion.h"
#include "app_report.h"
#include "mq2.h"
#include "motor.h"
#include "encoder.h"
#include "SP2.h"
#include "LoRa.h"
#include "Openmv.h"

extern uint32_t DMA_buff[30];
extern float mq2_value;
extern volatile uint8_t found_person_flag;

#endif
