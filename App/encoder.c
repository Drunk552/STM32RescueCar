#include "encoder.h"
#include "tim.h"

int cnt=0;
void Encoder_Init(void)
{
    HAL_TIM_Encoder_Start(&htim2, TIM_CHANNEL_ALL);
    HAL_TIM_Encoder_Start(&htim3, TIM_CHANNEL_ALL);
    HAL_TIM_Encoder_Start(&htim4, TIM_CHANNEL_ALL);
    HAL_TIM_Encoder_Start(&htim1, TIM_CHANNEL_ALL);
}

// 获取编码器计数
int32_t Encoder_GetCount(uint8_t id)
{
    switch(id)
    {
        case 1: return __HAL_TIM_GET_COUNTER(&htim2);
        case 2: return __HAL_TIM_GET_COUNTER(&htim3);
        case 3: return __HAL_TIM_GET_COUNTER(&htim4);
        case 4: return __HAL_TIM_GET_COUNTER(&htim1);
    }
    return 0;
}

void Encoder_proc(void)
{
	
	cnt=Encoder_GetCount(1);
	printf("ENC1:%d\n",cnt);
	
}


