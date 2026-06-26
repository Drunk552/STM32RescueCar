#include "LoRa.h"


/**
 * @brief  LoRa 专用打印函数
 * @example LoRa_Printf("Speed: %d, Dir: %d\n", speed, dir);
 */
void LoRa_Printf(const char *format, ...) 
{
    char buf[128];
    va_list arg;
    va_start(arg, format);
    vsprintf(buf, format, arg);
    va_end(arg);
    
    HAL_UART_Transmit(&huart3, (uint8_t*)buf, strlen(buf), 100);
}

void LoRa_proc(void)
{
	LoRa_Printf("hello\r\n");
	
	
}


