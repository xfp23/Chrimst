# MicroEncoder

中文 | [English](./readme.md)

一个与硬件无关的轻量旋转编码器**事件消抖与分发**模块。你在自己的 A/B 相解码代码里（比如 EXTI 中断）报告"正转 / 反转一格"，本模块负责确认、排队，并在主循环里调用你的回调。

> 本模块**不负责** A/B 相信号解码，也不处理编码器中间的按键（长短按请用 MicroKey 之类的按键库）。

## 特性

- 带方向的消抖：同方向连续出现 N 次才确认一格。
- 空闲超时：噪声造成的未凑满计数会自动清除。
- 用事件计数代替标志位：转得快也不会把两格合并成一格。
- 无锁：每个计数只由一侧（中断或主循环）写入。
- 执行时间有上限：每次 `TimerHandler` 最多处理一个事件。
- 两种内存方式：动态分配（`MicroMem`）或用户提供静态对象。

## 文件

| 文件 | 说明 |
|---|---|
| `MicroEncoder.h` | 公共 API |
| `MicroEncoder.c` | 实现 |
| `MicroEncoder_types.h` | 类型、状态码、对象定义 |
| `MicroEncoder_conf.h` | 编译期配置 |

## 配置

在 `MicroEncoder_conf.h` 中修改：

| 宏 | 说明 |
|---|---|
| `MICROENCODER_USE_MEM` | `1`：用 `MicroMem_Alloc()` 动态分配对象（需要 `MicroMem`）。`0`：由用户提供静态 `MicroEncoder_Obj_t`。 |

运行时配置（`MicroEncoder_Conf_t`）：

| 字段 | 说明 |
|---|---|
| `debounce` | 同方向需连续出现几次才算一格，`0` 或 `1` 表示立即确认。 |
| `timeout` | 空闲超时（tick）。这么久没有新脉冲，就清掉未凑满的消抖计数，`0` 表示不启用。 |
| `up_cb` / `up_param` | 正转回调。 |
| `down_cb` / `down_param` | 反转回调。 |

## 快速开始

```c
#include "MicroEncoder.h"

static void OnUp(void *p)   { /* 值 +1 */ }
static void OnDown(void *p) { /* 值 -1 */ }

static MicroEncoder_Handle_t enc = NULL;   /* MICROENCODER_USE_MEM == 1 时必须初始化为 NULL */

int main(void)
{
    MicroEncoder_Conf_t cfg =
    {
        .debounce = 1,
        .timeout  = 50,          /* 1ms tick 下为 50ms */
        .up_cb    = OnUp,
        .down_cb  = OnDown,
    };

    MicroEncoder_Init(&enc, &cfg);

    while (1)
    {
        MicroEncoder_TimerHandler(enc);   /* 分发回调 */
    }
}

/* A/B 相解码 (EXTI 中断) */
void EXTIx_IRQHandler(void)
{
    if (/* 正转 */) MicroEncoder_SetUp(enc);
    else            MicroEncoder_SetDown(enc);
}

/* 1ms 定时器中断 (timeout == 0 时可省略) */
void TIMx_IRQHandler(void)
{
    MicroEncoder_TickHandler(enc);
}
```

`MICROENCODER_USE_MEM == 0` 时：

```c
static MicroEncoder_Obj_t enc_obj;
MicroEncoder_Init(&enc_obj, &cfg);
```

## API

| 函数 | 说明 |
|---|---|
| `MicroEncoder_Init` | 创建 / 初始化实例。 |
| `MicroEncoder_SetUp` | 报告一次正转脉冲（可在中断中调用）。 |
| `MicroEncoder_SetDown` | 报告一次反转脉冲（可在中断中调用）。 |
| `MicroEncoder_Reset` | 清除计数并丢弃未处理事件。 |
| `MicroEncoder_TickHandler` | 放在固定周期的定时器中断里，驱动空闲超时。 |
| `MicroEncoder_TimerHandler` | 在主循环里周期调用，每次最多处理一个事件。 |

### 状态码

| 状态码 | 含义 |
|---|---|
| `MICROENCODER_OK` | 成功 |
| `MICROENCODER_ERR` | 已经初始化过 |
| `MICROENCODER_MEMFULL` | 内存分配失败 |
| `MICROENCODER_BUSY` | 保留 |
| `MICROENCODER_INVALID_PARAM` | 空指针或参数非法 |

## 工作原理

```
中断:    SetUp() --> 消抖计数 --> up_event++
主循环:  TimerHandler() --> if (up_done != up_event) { up_done++; up_cb(); }
```

- `up_event` 只由中断侧写，`up_done` 只由主循环写，未处理的事件数 = `event - done`。
- 调用 `SetUp` 会清掉反方向的计数（反之亦然），所以 `debounce >= 2` 时，孤立的反向毛刺会被滤掉。

## 超时（timeout）

`debounce >= 2` 时，几个噪声脉冲可能留下没凑满的计数。如果没有超时，它会在之后和真正的旋转累加，造成误判一格。设置 `timeout` 后，只要 `timeout` 个 tick 内没有新脉冲，这些残留计数就会被清掉。

- `debounce` 为 `0` 或 `1`：不需要超时，设为 `0` 即可。
- 取值要比正常旋转时相邻两个脉冲的最大间隔略大（一般 50~100ms）。太小会导致慢转没反应。

## 注意事项

1. `SetUp` 和 `SetDown` 应在同一个上下文里调用（比如同一个 EXTI 中断）。分别在不同优先级的中断里调用，计数会有竞争。
2. `TimerHandler` 每次只处理一个事件，调用频率要跟得上最快的转速，否则事件积压，响应会变慢。
3. 机械编码器最好在硬件上加 RC 滤波，或在中断里用状态表做 A/B 相解码。

## 许可

Copyright (c) 2026 xfp23