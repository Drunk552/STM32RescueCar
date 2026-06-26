#ifndef __MOTOR_H
#define __MOTOR_H

#include "bsp_system.h"


typedef enum {
    MOTOR_FORWARD = 0,
    MOTOR_BACKWARD
} Motor_Dir_t;

void Motor_Init(void);
void Motor_Run(uint8_t id, Motor_Dir_t dir, uint8_t speed);
void Motor_StopAll(void);
void motor_proc(void);
#endif


