/**
 * @file mq2.h
 * @brief MQ2 传感器数据处理模块接口。
 *
 * MQ2 原始数据由 ADC1 DMA 写入全局缓冲区，本模块负责周期计算平均值、
 * 换算电压并发布传感器状态报告。
 */
#ifndef __MQ2_H_
#define __MQ2_H_

#include "bsp_system.h"

void mq2_proc(void);

#endif
