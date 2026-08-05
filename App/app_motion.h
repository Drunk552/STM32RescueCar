/**
 * @file app_motion.h
 * @brief 运动控制命令公共类型定义。
 *
 * 本文件只定义控制链路中的公共数据结构，不依赖具体外设。
 * PS2 模块负责生成运动命令，电机模块负责执行运动命令。
 * 后续迁移到 FreeRTOS 时，该结构体可以直接作为队列消息使用。
 */
#ifndef APP_MOTION_H
#define APP_MOTION_H

#include <stdint.h>

/**
 * @brief 小车运动控制命令。
 */
typedef struct {
    int16_t speed;      /**< 前后速度，范围 -100~100，正值表示前进。 */
    int16_t steer;      /**< 左右转向，范围 -100~100，正值表示右转。 */
    uint8_t valid;      /**< 命令是否有效，0 表示无效命令。 */
    uint32_t timestamp; /**< 命令生成时刻，用于电机超时停机判断。 */
} MotionCommand_t;

#endif
