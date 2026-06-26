#include "mq2.h"



uint32_t DMA_buff[30]={0};
float mq2_value=0;

void mq2_proc(void)
{
	for(int i=0;i<30;i++)
	{
		mq2_value+=DMA_buff[i];
	}
	mq2_value=mq2_value /30 *5.0f /4096;
	
	printf("mq2_adc=%.2f",mq2_value);
}

