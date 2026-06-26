# STM32RescueCar

基于 STM32F407ZGT6 的救援小车控制工程。项目使用 STM32CubeMX 生成底层初始化代码，使用 Keil MDK-ARM 作为主要编译和下载环境，业务逻辑集中放在 `App/` 目录中。

当前工程实现了四路电机 PWM 控制、四路编码器初始化、PS2 手柄控制、MQ2 传感器 ADC 采样、OpenMV 串口识别结果接收，以及 LoRa 串口上报等功能。

## 项目功能

- PS2 手柄控制小车运动
  - 使用 SPI1 与 PS2 接收器通信
  - 支持摇杆前进、后退、转向控制
  - 数据帧异常或未进入红灯模式时自动停止电机

- 四路电机驱动
  - 使用 TIM8 的 4 路 PWM 输出控制电机速度
  - 使用 GPIOD 的方向控制引脚控制电机正反转
  - 对右侧电机做了方向镜像处理，便于统一上层运动逻辑

- 编码器采集
  - 使用 TIM1、TIM2、TIM3、TIM4 的编码器模式
  - 提供按编号读取编码器计数的接口

- MQ2 烟雾/气体传感器采样
  - 使用 ADC1 + DMA 循环采样
  - 对 DMA 缓冲区数据进行平均并换算为电压值

- OpenMV 识别结果接收
  - 使用 UART4 中断接收
  - 协议格式为 `0xEF + data + 0xFE`
  - `0xAA` 表示发现伤员，`0xBB` 表示解除发现状态

- LoRa 串口上报
  - 使用 USART3 发送文本数据
  - 当前 OpenMV 检测到伤员后，会按周期通过 LoRa 上报示例 GPS 信息

## 硬件与软件环境

### 硬件平台

- MCU：STM32F407ZGT6
- 封装：LQFP144
- 外设：
  - 4 路直流电机及电机驱动模块
  - 4 路编码器
  - PS2 手柄接收器
  - MQ2 传感器
  - OpenMV 模块
  - LoRa 串口通信模块

具体引脚请以 `STM32RescueCar.ioc`、Keil 工程配置和实际硬件连接为准。

### 软件工具

- STM32CubeMX
- Keil MDK-ARM
- Git
- VS Code，可用于代码编辑和 Git 命令管理

## 目录结构

```text
STM32RescueCar/
├── App/                         # 用户业务模块
│   ├── encoder.c/.h             # 编码器接口
│   ├── LoRa.c/.h                # LoRa 串口发送
│   ├── motor.c/.h               # 电机控制
│   ├── mq2.c/.h                 # MQ2 ADC 数据处理
│   ├── Openmv.c/.h              # OpenMV 串口协议解析
│   ├── scheduler.c/.h           # 简易任务调度器
│   ├── SP2.c/.h                 # PS2 手柄控制逻辑
│   └── bsp_system.h             # 应用层公共头文件
├── Core/
│   ├── Inc/                     # CubeMX 生成的头文件
│   └── Src/                     # CubeMX 生成的源文件和 main.c
├── Drivers/                     # STM32 HAL/CMSIS 驱动
├── MDK-ARM/                     # Keil MDK 工程目录
│   ├── STM32RescueCar.uvprojx   # Keil 工程文件
│   ├── STM32RescueCar.uvoptx    # Keil 工程选项文件
│   └── startup_stm32f407xx.s    # 启动文件
├── STM32RescueCar.ioc           # STM32CubeMX 配置文件
├── .mxproject                   # CubeMX 工程辅助文件
├── .gitignore                   # Git 忽略规则
└── README.md
```

## 程序运行流程

系统入口位于 `Core/Src/main.c`。

初始化流程：

1. `HAL_Init()`
2. `SystemClock_Config()`
3. 初始化 GPIO、DMA、USART、ADC、TIM、I2C、SPI 等外设
4. 初始化应用模块：
   - `scheduler_init()`
   - `Motor_Init()`
   - `Encoder_Init()`
   - `OpenMV_Init()`
   - `HAL_ADC_Start_DMA(&hadc1, DMA_buff, 30)`
5. 在 `while (1)` 中循环调用 `scheduler_run()`

调度器任务位于 `App/scheduler.c`，当前周期任务包括：

| 任务 | 周期 | 功能 |
| --- | ---: | --- |
| `mq2_proc` | 50 ms | 处理 MQ2 ADC 采样数据 |
| `PS2_HandleControl` | 20 ms | 读取 PS2 手柄并控制电机 |
| `LoRa_proc` | 80 ms | LoRa 周期发送测试数据 |
| `OpenMV_Process_With_Filter` | 50 ms | OpenMV 识别结果滤波和上报 |

## 主要模块说明

### 电机控制

文件：

- `App/motor.c`
- `App/motor.h`

核心接口：

```c
void Motor_Init(void);
void Motor_Run(uint8_t id, Motor_Dir_t dir, uint8_t speed);
void Motor_StopAll(void);
```

说明：

- `speed` 范围为 `0~100`
- PWM 输出使用 TIM8 的 4 个通道
- 方向控制使用 GPIOD 的 `PIN0~PIN3`
- 2 号和 3 号电机在软件中做了镜像处理，便于左右两侧统一控制

### PS2 手柄控制

文件：

- `App/SP2.c`
- `App/SP2.h`

核心接口：

```c
void PS2_HandleControl(void);
```

说明：

- 使用硬件 SPI 与 PS2 接收器通信
- 通过判断 `PS2_Data[2] == 0x5A` 确认数据帧同步
- 仅在红灯模式 `0x73` 下允许控制小车
- 摇杆死区为 `15`
- 左侧电机编号：1、4
- 右侧电机编号：2、3

### 编码器

文件：

- `App/encoder.c`
- `App/encoder.h`

核心接口：

```c
void Encoder_Init(void);
int32_t Encoder_GetCount(uint8_t id);
```

编码器与定时器对应关系：

| 编码器编号 | 定时器 |
| --- | --- |
| 1 | TIM2 |
| 2 | TIM3 |
| 3 | TIM4 |
| 4 | TIM1 |

### MQ2 传感器

文件：

- `App/mq2.c`
- `App/mq2.h`

核心变量：

```c
uint32_t DMA_buff[30];
float mq2_value;
```

说明：

- ADC1 使用 DMA 循环采样
- `mq2_proc()` 对 30 个采样值求平均，并换算为电压

### OpenMV

文件：

- `App/Openmv.c`
- `App/Openmv.h`

核心接口：

```c
void OpenMV_Init(void);
void OpenMV_Process_With_Filter(void);
```

串口协议：

```text
0xEF 0xAA 0xFE    表示发现伤员
0xEF 0xBB 0xFE    表示解除发现状态
```

说明：

- 使用 UART4 中断接收单字节数据
- 使用状态机解析帧头、数据和帧尾
- 检测到伤员后，当前会通过 LoRa 周期上报示例位置信息

### LoRa

文件：

- `App/LoRa.c`
- `App/LoRa.h`

核心接口：

```c
void LoRa_Printf(const char *format, ...);
```

说明：

- 使用 USART3 发送字符串
- `LoRa_Printf()` 提供类似 `printf` 的格式化发送能力

## 编译与下载

### 使用 Keil MDK-ARM

1. 打开 Keil uVision。
2. 选择 `Project -> Open Project...`。
3. 打开：

```text
MDK-ARM/STM32RescueCar.uvprojx
```

4. 确认芯片型号为 STM32F407ZGT6。
5. 编译工程。
6. 连接调试器，例如 ST-LINK。
7. 下载程序到开发板。

### 使用 STM32CubeMX

如果需要修改外设配置：

1. 打开 `STM32RescueCar.ioc`。
2. 修改外设、时钟或引脚配置。
3. 重新生成代码。
4. 检查用户代码是否仍位于 `USER CODE BEGIN/END` 区域内。
5. 回到 Keil 重新编译。

注意：CubeMX 重新生成代码可能覆盖部分自动生成文件，请将自定义代码尽量放在 `App/` 目录或 `USER CODE` 区域中。

## Git 管理说明

本仓库提交源码、工程配置和 CubeMX 配置，不提交 Keil 编译产物。

已通过 `.gitignore` 忽略：

- Keil 编译输出目录：`MDK-ARM/STM32RescueCar/`
- 编译中间文件：`*.o`、`*.d`、`*.crf`
- 固件/映像产物：`*.axf`、`*.hex`、`*.map`
- Keil 用户界面配置：`*.uvguix.*`
- VS Code 本地配置：`.vscode/`

常用 Git 命令：

```powershell
git status
git add .
git commit -m "Update project"
git push
```

## 后续计划

- 补充真实硬件接线表
- 完善 OpenMV 上报数据格式
- 将示例 GPS 坐标替换为真实定位模块数据
- 为电机控制增加速度闭环
- 优化 MQ2 数据滤波与报警阈值
- 整理串口调试输出，避免周期任务中过多打印影响实时性

