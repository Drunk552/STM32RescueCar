/**
 * @file Openmv.h
 * @brief OpenMV 视觉识别结果接收模块接口。
 *
 * 本模块通过 UART4 接收 OpenMV 发送的短协议帧，并维护是否发现伤员的状态。
 * 视觉结果会被转换为上报消息，由通信模块统一发送。
 */
#ifndef __OPENMV_H
#define __OPENMV_H

#include "bsp_system.h"

#define STATE_IDLE   0U
#define STATE_DATA   1U
#define STATE_TAIL   2U

void OpenMV_Init(void);
void OpenMV_Process_With_Filter(void);

#endif
