/**
 * @file encoder.h
 * @brief 四路编码器接口。
 *
 * 本模块负责启动 TIM1/TIM2/TIM3/TIM4 的编码器模式，并提供按编号读取
 * 编码器计数值的接口。
 */
#ifndef __ENCODER_H
#define __ENCODER_H

#include "bsp_system.h"

void Encoder_Init(void);
int32_t Encoder_GetCount(uint8_t id);
void Encoder_proc(void);

#endif
