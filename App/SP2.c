#include "SP2.h"



static uint8_t PS2_Data[12]; // 稍微加大缓冲区防止溢出
static const uint8_t PS2_Cmd[9] = {0x01, 0x42, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

static void PS2_DelayUs(uint32_t us) {
    uint32_t count = us * 25; 
    while(count--);
}

/**
 * @brief  增强版硬件SPI扫描：自动寻找帧头
 */
static uint8_t PS2_Scan_Robust(void) {
    PS2_CS_L();
    PS2_DelayUs(20);

    // 硬件 SPI 连续交换 9 个字节
    for(int i = 0; i < 9; i++) {
        HAL_SPI_TransmitReceive(&hspi1, (uint8_t *)&PS2_Cmd[i], &PS2_Data[i], 1, 10);
        PS2_DelayUs(40); // 增大字节间隙，给国产接收器更多反应时间
    }
    PS2_CS_H();

    // --- 核心修正：帧同步判断 ---
    // PS2协议规定：第三个字节(index 2) 必须是 0x5A
    // 如果 Data[2] 不是 0x5A，说明数据完全错位，不能使用
    if (PS2_Data[2] != 0x5A) {
        return 0; // 无效数据
    }

    return PS2_Data[1]; // 返回模式 (0x73:红灯, 0x41:绿灯)
}

void PS2_HandleControl(void) {
    uint8_t mode = PS2_Scan_Robust();

    // 如果不是红灯模式 (0x73)，或者帧同步失败，小车必须立刻停机，防止“疯跑”
    if (mode != 0x73) {
        Motor_StopAll();
        return;
    }

    // --- 2. 只有在模式确认为 0x73 (红灯) 时才读取摇杆 ---
    // 此时 Data[2]==0x5A，数据对齐是准确的
    int lx = PS2_Data[7]; // 左摇杆左右
    int ly = PS2_Data[8]; // 左摇杆上下
    int rx = PS2_Data[5]; // 右摇杆左右
    int ry = PS2_Data[6]; // 右摇杆上下

    // --- 3. 计算逻辑 ---
    // 摇杆中位是128。我们先减去128，得到 -128 到 127 的区间
    // 向上推 ly 趋向 0，向下推趋向 255
    int speed_y = -(ly - 128); // 此时：推前为正(128)，拉后为负(-127)
    int steer_x =  (lx - 128); // 此时：推右为正，推左为负

    // --- 4. 动态死区控制 (非常重要！) ---
    // 解决你“不操作时4号电机疯转”的问题：如果偏移量很小，强行归零
    if (abs(speed_y) < 15) speed_y = 0;
    if (abs(steer_x) < 15) steer_x = 0;

    // --- 5. 差速映射 (左1,4  右2,3) ---
    int left_speed  = speed_y + steer_x;
    int right_speed = speed_y - steer_x;

    // 缩放到 0-100 的 PWM 范围
    left_speed = left_speed * 100 / 128;
    right_speed = right_speed * 100 / 128;

    // 限幅
    if (left_speed > 100) left_speed = 100; else if (left_speed < -100) left_speed = -100;
    if (right_speed > 100) right_speed = 100; else if (right_speed < -100) right_speed = -100;

    // --- 6. 最终驱动 ---
    if (left_speed >= 0) {
        Motor_Run(1, MOTOR_FORWARD, left_speed);
        Motor_Run(4, MOTOR_FORWARD, left_speed);
    } else {
        Motor_Run(1, MOTOR_BACKWARD, -left_speed);
        Motor_Run(4, MOTOR_BACKWARD, -left_speed);
    }

    if (right_speed >= 0) {
        Motor_Run(2, MOTOR_FORWARD, right_speed);
        Motor_Run(3, MOTOR_FORWARD, right_speed);
    } else {
        Motor_Run(2, MOTOR_BACKWARD, -right_speed);
        Motor_Run(3, MOTOR_BACKWARD, -right_speed);
    }
}

