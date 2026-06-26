#ifndef BSP_SYSTEM_H
#define BSP_SYSTEM_H

#include "stdio.h"
#include "stdarg.h"
#include "string.h"


#include "main.h"
#include "spi.h"
#include "math.h"
#include <stdlib.h>  // 包含标准库，解决 abs 函数警告
#include "usart.h"



#include "scheduler.h"
#include "mq2.h"
#include "motor.h"
#include "encoder.h"
#include "SP2.h"
#include "LoRa.h"
#include "Openmv.h"



extern uint32_t DMA_buff[30];
extern float mq2_value;
extern uint8_t found_person_flag; 












#endif


