#include "motor.h"
#include "tim.h"

// 内部函数：设置方向脚
// 我们规定：电平 RESET 为物理前进，SET 为物理后退
static void Motor_SetDir(uint8_t id, Motor_Dir_t dir) {
    GPIO_PinState state = (dir == MOTOR_FORWARD) ? GPIO_PIN_RESET : GPIO_PIN_SET;

    switch(id) {
        case 1: HAL_GPIO_WritePin(GPIOD, GPIO_PIN_0, state); break;
        case 2: HAL_GPIO_WritePin(GPIOD, GPIO_PIN_1, state); break;
        case 3: HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, state); break;
        case 4: HAL_GPIO_WritePin(GPIOD, GPIO_PIN_3, state); break; 
    }
}

// 内部函数：设置PWM
// 删除了那个会导致“自动旋转”的 100-pwm 逻辑，回归最简单的 PWM 控制
static void Motor_SetPWM(uint8_t id, uint8_t pwm) {
    if (pwm > 100) pwm = 100;
    
    switch(id) {
        case 1: __HAL_TIM_SET_COMPARE(&htim8, TIM_CHANNEL_1, pwm); break;
        case 2: __HAL_TIM_SET_COMPARE(&htim8, TIM_CHANNEL_2, pwm); break;
        case 3: __HAL_TIM_SET_COMPARE(&htim8, TIM_CHANNEL_3, pwm); break;
        case 4: __HAL_TIM_SET_COMPARE(&htim8, TIM_CHANNEL_4, pwm); break;
    }
}

/**
 * @brief  电机运行核心函数
 * @note   在这里处理左右侧电机的镜像逻辑
 */
void Motor_Run(uint8_t id, Motor_Dir_t dir, uint8_t speed) {
    Motor_Dir_t real_dir = dir;

    // --- 核心修正：镜像处理 ---
    // 如果是右侧电机 (2号和3号)，它们的物理方向和左侧是反的
    // 当我们要它“前进”时，实际上要给电机驱动器发“后退”指令
    if (id == 2 || id == 3) {
        real_dir = (dir == MOTOR_FORWARD) ? MOTOR_BACKWARD : MOTOR_FORWARD;
    }

    Motor_SetDir(id, real_dir);
    Motor_SetPWM(id, speed);
}

void Motor_StopAll(void) {
    // 停止所有 PWM
    __HAL_TIM_SET_COMPARE(&htim8, TIM_CHANNEL_1, 0);
    __HAL_TIM_SET_COMPARE(&htim8, TIM_CHANNEL_2, 0);
    __HAL_TIM_SET_COMPARE(&htim8, TIM_CHANNEL_3, 0);
    __HAL_TIM_SET_COMPARE(&htim8, TIM_CHANNEL_4, 0);
    // 方向引脚复位
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3, GPIO_PIN_RESET);
}

void Motor_Init(void) {
    Motor_StopAll();
    HAL_TIM_PWM_Start(&htim8, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&htim8, TIM_CHANNEL_2);
    HAL_TIM_PWM_Start(&htim8, TIM_CHANNEL_3);
    HAL_TIM_PWM_Start(&htim8, TIM_CHANNEL_4);
}

void motor_proc(void)
{
	Motor_Run(3,MOTOR_FORWARD,50);
	Motor_Run(4,MOTOR_FORWARD,50);
	
	
}
