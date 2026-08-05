/**
 * @file motor.c
 * @brief 四路电机 PWM 控制模块。
 *
 * 本模块负责将上层运动命令转换为 4 路电机 PWM 和方向控制信号。
 * TIM8 CH1~CH4 用于 PWM 输出，GPIOD PIN0~PIN3 用于方向控制。
 * 右侧 2/3 号电机因安装方向相反，在本模块内做软件镜像处理。
 */
#include "motor.h"
#include "tim.h"

static uint32_t motor_last_command_tick = 0U;

/* 将速度值限制到电机 PWM 百分比范围，避免上层输入越界。 */
static int16_t Motor_ClampPercent(int16_t value)
{
    if (value > 100) {
        return 100;
    }

    if (value < -100) {
        return -100;
    }

    return value;
}

/* 根据带符号速度自动选择前进或后退方向。 */
static void Motor_RunSigned(uint8_t id, int16_t speed)
{
    speed = Motor_ClampPercent(speed);

    if (speed >= 0) {
        Motor_Run(id, MOTOR_FORWARD, (uint8_t)speed);
    } else {
        Motor_Run(id, MOTOR_BACKWARD, (uint8_t)(-speed));
    }
}

/* 设置单个电机方向引脚。 */
static void Motor_SetDir(uint8_t id, Motor_Dir_t dir)
{
    GPIO_PinState state = (dir == MOTOR_FORWARD) ? GPIO_PIN_RESET : GPIO_PIN_SET;

    switch(id) {
        case 1: HAL_GPIO_WritePin(GPIOD, GPIO_PIN_0, state); break;
        case 2: HAL_GPIO_WritePin(GPIOD, GPIO_PIN_1, state); break;
        case 3: HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, state); break;
        case 4: HAL_GPIO_WritePin(GPIOD, GPIO_PIN_3, state); break;
        default: break;
    }
}

/* 设置单个电机 PWM 比较值，当前工程按 0~100 百分比使用。 */
static void Motor_SetPWM(uint8_t id, uint8_t pwm)
{
    if (pwm > 100U) {
        pwm = 100U;
    }

    switch(id) {
        case 1: __HAL_TIM_SET_COMPARE(&htim8, TIM_CHANNEL_1, pwm); break;
        case 2: __HAL_TIM_SET_COMPARE(&htim8, TIM_CHANNEL_2, pwm); break;
        case 3: __HAL_TIM_SET_COMPARE(&htim8, TIM_CHANNEL_3, pwm); break;
        case 4: __HAL_TIM_SET_COMPARE(&htim8, TIM_CHANNEL_4, pwm); break;
        default: break;
    }
}

/**
 * @brief 控制单个电机运行。
 * @param id 电机编号，范围 1~4。
 * @param dir 逻辑运动方向。
 * @param speed PWM 百分比，范围 0~100。
 *
 * 右侧 2/3 号电机安装方向与左侧相反，因此在这里统一做软件镜像，
 * 上层控制逻辑只需要关心“逻辑前进/后退”。
 */
void Motor_Run(uint8_t id, Motor_Dir_t dir, uint8_t speed)
{
    Motor_Dir_t real_dir = dir;

    /* 右侧电机物理方向相反，统一在驱动层修正。 */
    if ((id == 2U) || (id == 3U)) {
        real_dir = (dir == MOTOR_FORWARD) ? MOTOR_BACKWARD : MOTOR_FORWARD;
    }

    Motor_SetDir(id, real_dir);
    Motor_SetPWM(id, speed);
}

/**
 * @brief 根据运动命令执行四路电机输出。
 * @param command PS2 或后续控制任务生成的运动命令。
 *
 * 无效命令会被视为安全停机请求。左右轮差速计算在本函数中完成，
 * 左侧电机为 1/4，右侧电机为 2/3。
 */
void Motor_ApplyCommand(const MotionCommand_t *command)
{
    int16_t left_speed;
    int16_t right_speed;

    if ((command == 0) || (command->valid == 0U)) {
        Motor_StopAll();
        return;
    }

    left_speed = Motor_ClampPercent(command->speed + command->steer);
    right_speed = Motor_ClampPercent(command->speed - command->steer);

    Motor_RunSigned(1U, left_speed);
    Motor_RunSigned(4U, left_speed);
    Motor_RunSigned(2U, right_speed);
    Motor_RunSigned(3U, right_speed);

    motor_last_command_tick = command->timestamp;
}

/**
 * @brief 检查电机控制命令是否超时。
 * @param timeout_ms 允许距离上一条有效命令的最大时间，单位 ms。
 *
 * 如果 PS2 或后续控制任务长时间没有产生有效命令，电机必须进入安全停机，
 * 避免小车一直保持上一条 PWM 输出。
 */
void Motor_SafetyCheck(uint32_t timeout_ms)
{
    uint32_t now_tick = HAL_GetTick();

    if ((motor_last_command_tick != 0U) && ((now_tick - motor_last_command_tick) > timeout_ms)) {
        Motor_StopAll();
        motor_last_command_tick = 0U;
    }
}

/**
 * @brief 立即停止所有电机。
 *
 * 该函数用于上电初始化、PS2 数据异常、控制超时等安全路径。
 * 停机时清零全部 PWM，并将方向引脚复位到默认状态。
 */
void Motor_StopAll(void)
{
    __HAL_TIM_SET_COMPARE(&htim8, TIM_CHANNEL_1, 0);
    __HAL_TIM_SET_COMPARE(&htim8, TIM_CHANNEL_2, 0);
    __HAL_TIM_SET_COMPARE(&htim8, TIM_CHANNEL_3, 0);
    __HAL_TIM_SET_COMPARE(&htim8, TIM_CHANNEL_4, 0);
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3, GPIO_PIN_RESET);
}

/**
 * @brief 初始化四路电机 PWM 输出。
 *
 * 初始化时先停止所有电机，再启动 TIM8 的 4 路 PWM 通道，
 * 避免上电后因为旧比较值或方向状态导致电机误动作。
 */
void Motor_Init(void)
{
    Motor_StopAll();
    HAL_TIM_PWM_Start(&htim8, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&htim8, TIM_CHANNEL_2);
    HAL_TIM_PWM_Start(&htim8, TIM_CHANNEL_3);
    HAL_TIM_PWM_Start(&htim8, TIM_CHANNEL_4);
}

/**
 * @brief 电机周期处理函数。
 *
 * 当前只负责控制命令超时检查。后续加入速度闭环时，
 * 可在这里调度编码器反馈和 PID 计算。
 */
void motor_proc(void)
{
    Motor_SafetyCheck(100U);
}
