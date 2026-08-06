# FreeRTOS 化改造方案

## 1. 改造背景

当前工程采用裸机主循环 + `HAL_GetTick()` 周期调度。该方式适合功能较少的阶段，但随着 PS2 控制、MQ2 采样、OpenMV 视觉解析和 LoRa 上报同时运行，会出现以下风险：

- 控制、采集、视觉、通信共用一个执行流。
- 通信发送或调试打印可能影响手柄控制响应。
- 串口接收和业务解析耦合，后续协议扩展困难。
- 任务缺少优先级、阻塞隔离和统一超时管理。

因此后续需要逐步迁移到 FreeRTOS 任务化架构。

## 2. 当前已完成的任务化前置改造

| 改造点 | 状态 | 说明 |
| --- | --- | --- |
| 运动命令结构化 | 已完成 | `MotionCommand_t` 承接 PS2 输入和电机执行 |
| 上报消息结构化 | 已完成 | `ReportMessage_t` 承接 OpenMV/MQ2 到 LoRa 的数据 |
| 控制链路安全检查 | 已完成 | `Motor_SafetyCheck()` 提供超时停机入口 |
| 通信上报解耦 | 已完成 | `app_report` 环形队列缓存报告消息 |
| RTOS Queue 替换 | 未完成 | 后续将 `app_report` 替换为 FreeRTOS Queue |
| UART DMA + IDLE | 未完成 | 当前仍为 UART4 单字节中断 |
| ADC DMA 双缓冲 | 设计中 | 当前已有 ADC DMA，后续增加半满/全满处理策略 |
| FreeRTOS 基础内核与空任务 | 已完成 | 引入官方 FreeRTOS-Kernel V11.1.0 最小文件集和 GCC/ARM_CM4F（适配 ArmClang）移植层；默认不启动，业务未迁移 |

## 3. 目标任务划分

| 任务 | 职责 | 优先级 | 触发方式 |
| --- | --- | --- | --- |
| `ControlTask` | 读取 PS2，生成运动命令 | 高 | 20 ms 周期 |
| `MotorTask` | 执行运动命令，处理安全停机 | 高 | 队列触发 + 10 ms 超时检查 |
| `SensorTask` | 处理 MQ2 和编码器数据 | 中 | DMA 通知 + 周期处理 |
| `VisionTask` | 解析 OpenMV 数据，更新视觉状态 | 中 | UART 事件通知 |
| `CommTask` | 统一处理 LoRa 上报 | 低 | 报告队列触发 |
| `MonitorTask` | 系统心跳、异常状态、故障恢复 | 低 | 100 ms 周期 |

## 4. 队列和同步设计

| 数据流 | 当前实现 | FreeRTOS 目标 |
| --- | --- | --- |
| PS2 -> Motor | 直接调用 `Motor_ApplyCommand()` | `xQueueSend(motionQueue)` |
| OpenMV -> LoRa | `AppReport_Publish()` | `xQueueSend(reportQueue)` |
| MQ2 -> LoRa | `AppReport_Publish()` | `xQueueSend(reportQueue)` |
| UART ISR -> Vision | 单字节中断状态机 | TaskNotify 或 StreamBuffer |
| ADC DMA -> Sensor | 周期读取 DMA 缓冲区 | TaskNotify + 双缓冲 |
| 系统状态共享 | 全局变量 | Mutex 保护的 `SystemState_t` |

## 5. 建议数据结构

### 5.1 运动命令

当前已在 `App/app_motion.h` 中实现：`r`n`r`n```c`r`ntypedef struct {`r`n    int16_t speed;`r`n    int16_t steer;`r`n    uint8_t valid;`r`n    uint32_t timestamp;`r`n} MotionCommand_t;`r`n```

### 5.2 上报消息

当前已实现：

```c
typedef struct {
    ReportType_t type;
    uint32_t timestamp;
    float mq2_voltage;
    uint8_t victim_found;
} ReportMessage_t;
```

### 5.3 系统状态

后续建议新增：

```c
typedef struct {
    uint8_t victim_found;
    float mq2_voltage;
    int32_t encoder_count[4];
    uint32_t last_ps2_tick;
    uint32_t last_openmv_tick;
    uint32_t last_sensor_tick;
} SystemState_t;
```

## 6. UART DMA + IDLE 改造方案

目标：替换当前 UART4 单字节中断接收。

建议流程：

```text
UART4 DMA 环形缓冲
  -> IDLE 中断
  -> 计算本次新增数据长度
  -> 投递给 VisionTask
  -> VisionTask 解析完整协议帧
```

原则：

- 中断中只做长度计算和通知。
- 协议解析不放在中断中。
- 异常帧丢弃，不影响其他任务。

## 7. ADC DMA 双缓冲改造方案

目标：让 MQ2 采样和处理分离。

建议流程：

```text
ADC DMA Half Complete / Complete
  -> 设置 half/full 标志或 TaskNotify
  -> SensorTask 读取对应半缓冲
  -> 滤波与电压换算
  -> 更新 SystemState
  -> 发布 ReportMessage_t
```

原则：

- DMA 回调中不做浮点计算。
- 滤波函数独立，便于替换。
- 上报不直接读取 ADC 原始缓冲区。

## 8. 迁移顺序

1. 保持裸机工程可运行。
2. 完成控制命令和报告消息结构化。
3. 已引入 FreeRTOS，但默认只保留空任务框架，不接管业务。
4. 将 `LoRa_proc()` 迁移为 `CommTask`。
5. 将 `PS2_HandleControl()` 迁移为 `ControlTask`。
6. 将 `Motor_SafetyCheck()` 迁移为 `MotorTask`。
7. 将 OpenMV 接收改为 DMA/IDLE + `VisionTask`。
8. 将 MQ2 改为 ADC DMA 双缓冲 + `SensorTask`。
9. 删除裸机 scheduler 或保留为兼容层。

## 9. 验收标准

- 通信阻塞不会影响电机安全停机。
- OpenMV 数据解析异常不会卡死控制任务。
- MQ2 采样处理不会阻塞 PS2 控制。
- 所有任务都有明确优先级和栈大小配置。
- 队列满、发送超时、数据异常都有处理策略。

