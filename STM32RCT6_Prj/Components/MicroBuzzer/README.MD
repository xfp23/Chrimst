# MicroBuzzer

[中文](./readme_zh.md) | English

A tiny, hardware-independent buzzer driver for microcontrollers. It plays beep patterns defined by **beep duration**, **gap duration** and **repeat count**, using a non-blocking state machine.

## Features

- Hardware independent: the buzzer is switched through two user callbacks (on / off).
- Non-blocking: a 1-line tick ISR plus a state machine polled from the main loop.
- Flexible patterns: single beep, N beeps, or endless beeping until stopped.
- Two allocation modes: dynamic (`MicroMem`) or user-provided static object.
- Multiple instances supported.

## Files

| File | Description |
|---|---|
| `MicroBuzzer.h` | Public API |
| `MicroBuzzer.c` | Implementation |
| `MicroBuzzer_types.h` | Types, status codes, object definition |
| `MicroBuzzer_conf.h` | Compile-time configuration |

## Configuration

Edit `MicroBuzzer_conf.h`:

| Macro | Description |
|---|---|
| `MICROBUZZER_USE_MEM` | `1`: the object is allocated by `MicroMem_Alloc()` (requires `MicroMem`). `0`: the user supplies a static `MicroBuzzer_Obj_t`. |

## Quick Start

```c
#include "MicroBuzzer.h"

static void Buz_On(void *p)  { HAL_GPIO_WritePin(BUZ_GPIO_Port, BUZ_Pin, GPIO_PIN_SET); }
static void Buz_Off(void *p) { HAL_GPIO_WritePin(BUZ_GPIO_Port, BUZ_Pin, GPIO_PIN_RESET); }

static MicroBuzzer_Handle_t buz = NULL;   /* must be NULL when MICROBUZZER_USE_MEM == 1 */

int main(void)
{
    MicroBuzzer_Conf_t cfg =
    {
        .start = Buz_On,      /* buzzer ON  */
        .stop  = Buz_Off,     /* buzzer OFF */
        .start_param = NULL,
        .stop_param  = NULL,
    };

    MicroBuzzer_Init(&buz, &cfg);

    /* 100 ms beep, 200 ms gap, 3 times (tick = 1 ms) */
    MicroBuzzer_SetAction(buz, 100, 200, 3);

    while (1)
    {
        MicroBuzzer_TimerHandler(buz);    /* state machine */
    }
}

/* 1 ms timer interrupt */
void TIMx_IRQHandler(void)
{
    MicroBuzzer_TickHandler(buz);
}
```

With `MICROBUZZER_USE_MEM == 0`:

```c
static MicroBuzzer_Obj_t buz_obj;
MicroBuzzer_Init(&buz_obj, &cfg);
MicroBuzzer_SetAction(&buz_obj, 100, 200, 3);
```

## API

| Function | Description |
|---|---|
| `MicroBuzzer_Init` | Create / initialize an instance. The buzzer is turned off at init. |
| `MicroBuzzer_SetAction` | Start a pattern: `start_tick` (beep time, > 0), `stop_tick` (gap time, may be 0), `count` (> 0, or `MICROBUZZER_FOREVER`). |
| `MicroBuzzer_Stop` | Stop the pattern and always call the off callback. |
| `MicroBuzzer_IsBusy` | Returns `true` while a pattern is running. |
| `MicroBuzzer_TickHandler` | Call from a fixed-period timer ISR. Only decrements a counter. |
| `MicroBuzzer_TimerHandler` | Call periodically from the main loop / task. Runs the state machine. |

### Status codes

| Code | Meaning |
|---|---|
| `MICROBUZZER_OK` | Success |
| `MICROBUZZER_ERR` | Already initialized |
| `MICROBUZZER_MEMFULL` | Allocation failed |
| `MICROBUZZER_BUSY` | A pattern is already running (call `Stop` first) |
| `MICROBUZZER_INVALID_PARAM` | NULL pointer or invalid argument |

## State Machine

```
IDLE --SetAction--> START --> ON --(start_tick elapsed)--> OFF --(stop_tick elapsed)--> START ...
                                 \
                                  `--(count reached)--> IDLE
```

- The last beep does not wait for a trailing gap; the pattern ends right after it.
- If `stop_tick == 0`, beeps follow each other without a gap.

## Usage Examples

| Goal | Call |
|---|---|
| Single 200 ms beep | `SetAction(h, 200, 0, 1)` |
| Double beep | `SetAction(h, 80, 80, 2)` |
| Alarm until stopped | `SetAction(h, 300, 300, MICROBUZZER_FOREVER)` |
| Continuous tone until stopped | `SetAction(h, 1000, 300, MICROBUZZER_FOREVER)` |

## Notes

1. Timing accuracy is determined by how often `MicroBuzzer_TimerHandler()` is called, not by the tick period. Call it more often than the shortest duration you use.
2. Callbacks run in the context that calls `TimerHandler` / `Stop`. If `Stop` is called from an ISR, keep the callback short.
3. `SetAction` returns `BUSY` while running. To replace a pattern, call `Stop` first.
4. Only `run_tick` is shared between the ISR and the main loop; on 32-bit MCUs a single read/write is atomic.

## License

Copyright (c) 2026 xfp23
