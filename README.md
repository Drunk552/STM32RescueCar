# STM32F407 智能小车控制系统分析与可靠性改造

本项目基于 STM32F407ZGT6，面向智能救援小车场景，集成 PS2 手柄控制、电机 PWM 驱动、编码器采集、MQ2 传感器采样、OpenMV 视觉识别结果接收与 LoRa 上报等功能。

项目重点不只是完成基础小车控制功能，还围绕裸机轮询架构下的实时性、可靠性和可维护性问题进行了工程化整理：梳理 HAL 初始化与主循环调度流程，将 PS2 控制、电机执行、传感器采集、视觉识别和通信上报逐步解耦，并为后续 FreeRTOS 任务化、DMA 双缓冲和消息队列改造预留接口。

## 项目背景

当前嵌入式智能小车同时包含控制、采集、视觉和通信链路。如果所有业务都直接堆在裸机主循环中，容易出现以下问题：

- 手柄控制、传感器处理、视觉解析和 LoRa 上报互相影响
- 通信发送或调试打印可能占用主循环时间，影响电机响应
- 串口接收、传感器采样和业务处理耦合，后续扩展困难
- 缺少统一的运动命令、上报消息和安全超时机制

因此，本工程在保留 Keil/CubeMX 工程可用性的基础上，对应用层做了结构化改造。

## 已实现功能

- PS2 手柄控制

  - SPI1 读取 PS2 接收器数据
  - 判断帧同步字 `0x5A` 和红灯模式 `0x73`
  - 将摇杆数据转换为结构化运动命令 `MotionCommand_t`
- 四路电机控制

  - TIM8 CH1~CH4 输出 PWM
  - GPIOD PIN0~PIN3 控制方向
  - 支持左右轮差速控制
  - 对右侧 2/3 号电机做方向镜像处理
  - 增加控制超时安全停机检查
- MQ2 传感器采样

  - ADC1 + DMA 采样
  - 对 DMA 缓冲区求均值并换算电压
  - 修复历史值累加问题
  - 周期发布结构化传感器报告
- OpenMV 识别结果接收

  - UART4 单字节中断接收
  - 状态机解析 `0xEF + data + 0xFE` 协议
  - `0xAA` 表示发现伤员，`0xBB` 表示解除发现状态
  - 识别结果通过报告队列发布，不直接耦合 LoRa 发送
- LoRa 上报

  - USART3 发送上报文本
  - 使用 `ReportMessage_t` 统一承接 OpenMV/MQ2 上报数据
  - 移除周期性 `hello` 测试发送
  - 使用 `vsnprintf` 降低格式化发送缓冲区溢出风险

## 当前软件架构

系统入口位于 `Core/Src/main.c`，主流程如下：

```text
HAL_Init
  -> SystemClock_Config
  -> MX_GPIO/DMA/USART/ADC/TIM/I2C/SPI 初始化
  -> scheduler_init
  -> AppReport_Init
  -> Motor_Init
  -> Encoder_Init
  -> OpenMV_Init
  -> HAL_ADC_Start_DMA
  -> (可选) RTOS_AppInit / RTOS_AppStart
  -> while(1) scheduler_run
```

当前默认仍采用裸机周期调度，调度器位于 `App/scheduler.c`。已加入可选的 FreeRTOS 空任务框架，`APP_FREERTOS_ENABLE` 默认为 0，尚未迁移现有业务逻辑。

| 任务                           |  周期 | 职责                                  |
| ------------------------------ | ----: | ------------------------------------- |
| `mq2_proc`                   | 50 ms | 处理 MQ2 ADC DMA 数据并发布传感器报告 |
| `motor_proc`                 | 10 ms | 电机控制超时安全检查                  |
| `PS2_HandleControl`          | 20 ms | 读取 PS2 并生成运动命令               |
| `LoRa_proc`                  | 80 ms | 消费报告队列并统一 LoRa 上报          |
| `OpenMV_Process_With_Filter` | 50 ms | 根据视觉状态发布伤员识别报告          |

## 核心数据流

### 控制链路

```text
PS2 SPI 原始数据
  -> PS2_ReadMotionCommand
  -> MotionCommand_t
  -> Motor_ApplyCommand
  -> TIM8 PWM + GPIOD 方向控制
```

无效 PS2 数据、模式错误或控制超时时，系统会调用 `Motor_StopAll()` 进入安全停机。

### 上报链路

```text
OpenMV / MQ2
  -> ReportMessage_t
  -> AppReport_Publish
  -> AppReport_Process
  -> LoRa_SendReport
```

OpenMV 和 MQ2 模块不再直接拼接 LoRa 发送逻辑，而是通过报告队列交给通信模块统一处理。

## 目录结构

```text
STM32RescueCar/
├── App/                         # 用户业务模块
│   ├── app_report.c/.h          # 应用层报告队列
│   ├── app_motion.h             # 运动命令公共类型
│   ├── encoder.c/.h             # 编码器接口
│   ├── LoRa.c/.h                # LoRa 上报
│   ├── motor.c/.h               # 电机控制与安全停机
│   ├── mq2.c/.h                 # MQ2 ADC 数据处理
│   ├── Openmv.c/.h              # OpenMV 串口协议解析
│   ├── scheduler.c/.h           # 裸机周期调度器
│   ├── SP2.c/.h                 # PS2 手柄控制逻辑
│   └── bsp_system.h             # 应用层公共头文件
├── Core/                        # STM32CubeMX 生成代码
├── Drivers/                     # STM32 HAL/CMSIS 驱动
├── MDK-ARM/                     # Keil MDK 工程
├── STM32RescueCar.ioc           # STM32CubeMX 配置文件
└── README.md
```

## 外设资源

| 外设                | 用途             | 代码位置          |
| ------------------- | ---------------- | ----------------- |
| TIM8 CH1~CH4        | 四路电机 PWM     | `App/motor.c`   |
| GPIOD PIN0~PIN3     | 四路电机方向控制 | `App/motor.c`   |
| TIM1/TIM2/TIM3/TIM4 | 四路编码器       | `App/encoder.c` |
| SPI1                | PS2 手柄接收器   | `App/SP2.c`     |
| ADC1 + DMA          | MQ2 数据采样     | `App/mq2.c`     |
| UART4               | OpenMV 数据接收  | `App/Openmv.c`  |
| USART3              | LoRa 数据发送    | `App/LoRa.c`    |

## 可靠性改造说明

当前已完成的工程化改造：

- 将 PS2 输入解析和电机执行拆分为 `MotionCommand_t` 数据流
- 将 OpenMV/MQ2 上报和 LoRa 发送拆分为 `ReportMessage_t` 数据流
- 增加轻量级 `app_report` 环形队列，作为后续 FreeRTOS Queue 的过渡层
- 增加电机安全超时检查入口
- 修复 MQ2 采样计算累加错误
- 移除 LoRa 周期测试发送，避免干扰真实上报链路
- 使用 `vsnprintf` 替代 `vsprintf`

后续计划中的改造：

- 将现有业务逐步迁移到已建立的 FreeRTOS 任务框架
- 使用 FreeRTOS Queue 替代当前裸机报告环形队列
- 将 UART4 OpenMV 接收改为 DMA + IDLE
- 将 ADC 采样处理改为 DMA 双缓冲 + 任务通知
- 引入统一 `SystemState_t` 管理系统状态
- 增加通信失败重试、队列满统计和异常状态监控

## 编译与下载

1. 打开 Keil uVision。
2. 选择 `Project -> Open Project...`。
3. 打开：

```text
MDK-ARM/STM32RescueCar.uvprojx
```

4. 编译工程。
5. 连接 ST-LINK 或其他调试器。
6. 下载到 STM32F407ZGT6 开发板。

2026-08-06 已使用 Keil uVision 5.39 / ArmClang 6.21 完成全量编译，结果为 `0 Error(s), 0 Warning(s)`。当前编译验证对应 `APP_FREERTOS_ENABLE = 0` 的默认裸机兼容模式。

## 项目状态

- [X] STM32CubeMX + Keil 工程搭建
- [X] PS2 手柄基础控制
- [X] 四路电机 PWM 驱动
- [X] 编码器初始化与计数读取接口
- [X] MQ2 ADC DMA 采样与电压换算
- [X] OpenMV 视觉识别结果串口解析
- [X] LoRa 基础上报
- [X] 控制命令结构化
- [X] 上报消息结构化
- [X] 电机安全超时检查
- [X] FreeRTOS 基础内核与六个空任务框架（默认关闭）
- [ ] FreeRTOS 业务任务迁移
- [ ] UART DMA + IDLE 接收改造
- [ ] ADC DMA 双缓冲处理
- [ ] 完整硬件回归测试

## Git 管理说明

本仓库提交源码、Keil 工程配置和 CubeMX 配置，不提交 Keil 编译产物。

常用命令：

```powershell
git status
git add .
git commit -m "Update project"
git push
```

`docs/` 目录当前作为本地优化规划资料使用，不提交到 GitHub。
