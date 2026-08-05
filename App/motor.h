/**
 * @file motor.h
 * @brief 四路电机控制模块接口。
 *
 * 本模块对外提供电机初始化、单电机控制、运动命令执行和安全停机接口。
 * 上层控制模块不直接操作 PWM 和方向引脚，而是通过 `MotionCommand_t`
 * 将控制意图交给电机模块执行。
 */
#ifndef __MOTOR_H
#define __MOTOR_H

#include "bsp_system.h"
#include "app_motion.h"

/**
 * @brief 电机方向定义。
 */
typedef enum {
    MOTOR_FORWARD = 0, /**< 逻辑前进方向。 */
    MOTOR_BACKWARD     /**< 逻辑后退方向。 */
} Motor_Dir_t;

void Motor_Init(void);
void Motor_Run(uint8_t id, Motor_Dir_t dir, uint8_t speed);
void Motor_ApplyCommand(const MotionCommand_t *command);
void Motor_SafetyCheck(uint32_t timeout_ms);
void Motor_StopAll(void);
void motor_proc(void);

#endif
