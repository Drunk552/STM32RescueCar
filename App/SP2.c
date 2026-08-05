/**
 * @file SP2.c
 * @brief PS2 手柄输入解析模块。
 *
 * 本模块通过 SPI1 与 PS2 接收器交换数据，校验帧同步字和工作模式，
 * 再将左摇杆输入转换为 `MotionCommand_t`。电机控制不在本模块内部展开，
 * 而是交给 motor 模块执行，便于后续迁移到 FreeRTOS 队列。
 */
#include "SP2.h"

#define PS2_MODE_RED_LIGHT 0x73U
#define PS2_FRAME_SYNC     0x5AU
#define PS2_DEAD_ZONE      15

static uint8_t PS2_Data[12];
static const uint8_t PS2_Cmd[9] = {0x01, 0x42, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

/* 给 PS2 接收器预留字节间隔，兼容响应较慢的接收模块。 */
static void PS2_DelayUs(uint32_t us)
{
    uint32_t count = us * 25U;
    while(count--);
}

/**
 * @brief 扫描 PS2 接收器并校验基础帧同步。
 * @retval 0 数据帧无效。
 * @retval 其他值 PS2 当前工作模式。
 *
 * PS2 协议中第 3 个字节应为 `0x5A`，如果不同步，后续摇杆数据
 * 不能用于控制电机。
 */
static uint8_t PS2_Scan_Robust(void)
{
    PS2_CS_L();
    PS2_DelayUs(20U);

    for(int i = 0; i < 9; i++) {
        HAL_SPI_TransmitReceive(&hspi1, (uint8_t *)&PS2_Cmd[i], &PS2_Data[i], 1, 10);
        PS2_DelayUs(40U);
    }
    PS2_CS_H();

    /* 帧同步失败时直接返回无效，避免使用错位摇杆数据。 */
    if (PS2_Data[2] != PS2_FRAME_SYNC) {
        return 0U;
    }

    return PS2_Data[1];
}

/* 将 -128~127 附近的摇杆偏移量缩放到 -100~100。 */
static int16_t PS2_ScalePercent(int value)
{
    value = value * 100 / 128;

    if (value > 100) {
        return 100;
    }

    if (value < -100) {
        return -100;
    }

    return (int16_t)value;
}

/**
 * @brief 读取 PS2 手柄并生成运动命令。
 * @param command 用于保存解析后的运动命令。
 * @retval 1 成功生成有效命令。
 * @retval 0 参数为空、数据帧无效或模式不正确。
 *
 * 只有 PS2 处于红灯模式 `0x73` 时才允许控制小车。
 * 摇杆中位附近设置死区，避免机械抖动导致电机误动作。
 */
uint8_t PS2_ReadMotionCommand(MotionCommand_t *command)
{
    uint8_t mode = PS2_Scan_Robust();
    int lx;
    int ly;
    int speed_y;
    int steer_x;

    if (command == 0) {
        return 0U;
    }

    command->speed = 0;
    command->steer = 0;
    command->valid = 0U;
    command->timestamp = HAL_GetTick();

    if (mode != PS2_MODE_RED_LIGHT) {
        return 0U;
    }

    lx = PS2_Data[7];
    ly = PS2_Data[8];

    speed_y = -(ly - 128);
    steer_x = (lx - 128);

    /* 摇杆死区用于抑制中位抖动，避免小车静止时轻微误动。 */
    if (abs(speed_y) < PS2_DEAD_ZONE) {
        speed_y = 0;
    }

    if (abs(steer_x) < PS2_DEAD_ZONE) {
        steer_x = 0;
    }

    command->speed = PS2_ScalePercent(speed_y);
    command->steer = PS2_ScalePercent(steer_x);
    command->valid = 1U;
    command->timestamp = HAL_GetTick();

    return 1U;
}

/**
 * @brief PS2 控制周期处理函数。
 *
 * 该函数由裸机调度器周期调用。无效手柄数据会立即触发电机停机，
 * 避免小车继续执行上一条有效命令。
 */
void PS2_HandleControl(void)
{
    MotionCommand_t command;

    if (PS2_ReadMotionCommand(&command) == 0U) {
        Motor_StopAll();
        return;
    }

    Motor_ApplyCommand(&command);
}
