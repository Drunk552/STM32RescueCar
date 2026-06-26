#ifndef __PS2_H
#define __PS2_H

#include "bsp_system.h"

// 引脚宏定义
#define PS2_CS_L()  HAL_GPIO_WritePin(GPIOG, GPIO_PIN_10, GPIO_PIN_RESET)
#define PS2_CS_H()  HAL_GPIO_WritePin(GPIOG, GPIO_PIN_10, GPIO_PIN_SET)

// 暴露给外部的唯一控制接口
void PS2_HandleControl(void);

#endif



