#ifndef __OPENMV_H
#define __OPENMV_H

#include "bsp_system.h"



// 状态定义
#define STATE_IDLE   0  // 寻找包头 0xEF
#define STATE_DATA   1  // 读取数据位 (0xAA/0xBB)
#define STATE_TAIL   2  // 确认包尾 0xFE



// 函数声明
void OpenMV_Init(void);
void OpenMV_Process_With_Filter(void); // 放在 main 循环里

#endif



