/**
 * @file SP2.h
 * @brief PS2 手柄控制模块接口。
 *
 * 本模块通过 SPI1 读取 PS2 接收器数据，并将摇杆输入转换为
 * `MotionCommand_t`。文件名沿用原工程中的 `SP2`，实际含义为 PS2 控制。
 */
#ifndef __PS2_H
#define __PS2_H

#include "bsp_system.h"
#include "app_motion.h"

#define PS2_CS_L()  HAL_GPIO_WritePin(GPIOG, GPIO_PIN_10, GPIO_PIN_RESET)
#define PS2_CS_H()  HAL_GPIO_WritePin(GPIOG, GPIO_PIN_10, GPIO_PIN_SET)

uint8_t PS2_ReadMotionCommand(MotionCommand_t *command);
void PS2_HandleControl(void);

#endif
