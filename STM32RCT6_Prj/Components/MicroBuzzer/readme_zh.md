# MicroBuzzer

中文 | [English](./readme.md)

一个与硬件无关的轻量蜂鸣器驱动。通过**每次响的时长**、**间隔时长**、**响几下**来描述一段鸣叫模式，内部用非阻塞状态机执行。

## 特性

- 与硬件无关：通过两个用户回调（开 / 关）控制蜂鸣器。
- 非阻塞：中断里只做一次递减，状态机在主循环里轮询。
- 模式灵活：单声、N 声、或一直响到手动停止。
- 两种内存方式：动态分配（`MicroMem`）或用户提供静态对象。
- 支持多个实例。

## 文件

| 文件 | 说明 |
|---|---|
| `MicroBuzzer.h` | 公共 API |
| `MicroBuzzer.c` | 实现 |
| `MicroBuzzer_types.h` | 类型、状态码、对象定义 |
| `MicroBuzzer_conf.h` | 编译期配置 |

## 配置

在 `MicroBuzzer_conf.h` 中修改：

| 宏 | 说明 |
|---|---|
| `MICROBUZZER_USE_MEM` | `1`：用 `MicroMem_Alloc()` 动态分配对象（需要 `MicroMem`）。`0`：由用户提供静态 `MicroBuzzer_Obj_t`。 |

## 快速开始

```c
#include "MicroBuzzer.h"

static void Buz_On(void *p)  { HAL_GPIO_WritePin(BUZ_GPIO_Port, BUZ_Pin, GPIO_PIN_SET); }
static void Buz_Off(void *p) { HAL_GPIO_WritePin(BUZ_GPIO_Port, BUZ_Pin, GPIO_PIN_RESET); }

static MicroBuzzer_Handle_t buz = NULL;   /* MICROBUZZER_USE_MEM == 1 时必须初始化为 NULL */

int main(void)
{
    MicroBuzzer_Conf_t cfg =
    {
        .start = Buz_On,      /* 蜂鸣器开 */
        .stop  = Buz_Off,     /* 蜂鸣器关 */
        .start_param = NULL,
        .stop_param  = NULL,
    };

    MicroBuzzer_Init(&buz, &cfg);

    /* 每次响 100ms, 间隔 200ms, 响 3 下 (tick = 1ms) */
    MicroBuzzer_SetAction(buz, 100, 200, 3);

    while (1)
    {
        MicroBuzzer_TimerHandler(buz);    /* 状态机 */
    }
}

/* 1ms 定时器中断 */
void TIMx_IRQHandler(void)
{
    MicroBuzzer_TickHandler(buz);
}
```

`MICROBUZZER_USE_MEM == 0` 时：

```c
static MicroBuzzer_Obj_t buz_obj;
MicroBuzzer_Init(&buz_obj, &cfg);
MicroBuzzer_SetAction(&buz_obj, 100, 200, 3);
```

## API

| 函数 | 说明 |
|---|---|
| `MicroBuzzer_Init` | 创建 / 初始化实例，初始化时会关闭蜂鸣器。 |
| `MicroBuzzer_SetAction` | 启动一段模式：`start_tick`（响的时长，必须 > 0）、`stop_tick`（间隔，可为 0）、`count`（> 0，或 `MICROBUZZER_FOREVER` 表示无限）。 |
| `MicroBuzzer_Stop` | 停止模式，并且一定会调用关闭回调。 |
| `MicroBuzzer_IsBusy` | 模式运行中返回 `true`。 |
| `MicroBuzzer_TickHandler` | 放在固定周期的定时器中断里，只做计数递减。 |
| `MicroBuzzer_TimerHandler` | 在主循环 / 任务里周期调用，运行状态机。 |

### 状态码

| 状态码 | 含义 |
|---|---|
| `MICROBUZZER_OK` | 成功 |
| `MICROBUZZER_ERR` | 已经初始化过 |
| `MICROBUZZER_MEMFULL` | 内存分配失败 |
| `MICROBUZZER_BUSY` | 上一个模式还在运行（需先 `Stop`） |
| `MICROBUZZER_INVALID_PARAM` | 空指针或参数非法 |

## 状态机

```
IDLE --SetAction--> START --> ON --(start_tick 到)--> OFF --(stop_tick 到)--> START ...
                                \
                                 `--(响满 count 次)--> IDLE
```

- 最后一声响完后不再等待间隔，直接结束。
- `stop_tick == 0` 时，各声之间没有间隔。

## 使用示例

| 需求 | 调用 |
|---|---|
| 单声 200ms | `SetAction(h, 200, 0, 1)` |
| 双响 | `SetAction(h, 80, 80, 2)` |
| 报警直到停止 | `SetAction(h, 300, 300, MICROBUZZER_FOREVER)` |
| 长鸣直到停止 | `SetAction(h, 1000, 0, MICROBUZZER_FOREVER)` |

## 注意事项

1. 时间精度取决于 `MicroBuzzer_TimerHandler()` 的调用频率，而不是 tick 周期。调用间隔应小于用到的最短时长。
2. 回调在调用 `TimerHandler` / `Stop` 的上下文里执行。如果在中断里调用 `Stop`，回调要尽量短。
3. 运行中 `SetAction` 会返回 `BUSY`，想替换模式请先 `Stop`。
4. 只有 `run_tick` 在中断和主循环之间共享，32 位 MCU 上单次读写是原子的。

## 许可

Copyright (c) 2026 xfp23
