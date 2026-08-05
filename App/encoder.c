/**
 * @file encoder.c
 * @brief 四路编码器采集模块。
 *
 * 当前工程使用 TIM2、TIM3、TIM4、TIM1 分别对应 1~4 号编码器。
 * 后续如果加入速度闭环，可在周期任务中读取计数差值并计算轮速。
 */
#include "encoder.h"
#include "tim.h"

static int cnt = 0;

/**
 * @brief 启动四路定时器编码器模式。
 */
void Encoder_Init(void)
{
    HAL_TIM_Encoder_Start(&htim2, TIM_CHANNEL_ALL);
    HAL_TIM_Encoder_Start(&htim3, TIM_CHANNEL_ALL);
    HAL_TIM_Encoder_Start(&htim4, TIM_CHANNEL_ALL);
    HAL_TIM_Encoder_Start(&htim1, TIM_CHANNEL_ALL);
}

/**
 * @brief 读取指定编号编码器的当前计数值。
 * @param id 编码器编号，范围 1~4。
 * @return 当前定时器计数值，编号无效时返回 0。
 */
int32_t Encoder_GetCount(uint8_t id)
{
    switch(id) {
        case 1: return __HAL_TIM_GET_COUNTER(&htim2);
        case 2: return __HAL_TIM_GET_COUNTER(&htim3);
        case 3: return __HAL_TIM_GET_COUNTER(&htim4);
        case 4: return __HAL_TIM_GET_COUNTER(&htim1);
        default: return 0;
    }
}

/**
 * @brief 编码器调试处理函数。
 *
 * 当前仅用于读取 1 号编码器并可选打印。调试输出默认关闭，
 * 避免周期任务中的 printf 影响实时性。
 */
void Encoder_proc(void)
{
    cnt = Encoder_GetCount(1U);

#if APP_DEBUG_ENABLE
    printf("ENC1:%d\r\n", cnt);
#endif
}
