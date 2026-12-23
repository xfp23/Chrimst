# MicroEncoder

[中文](readme_zh.md) | English

A small, hardware-independent rotary encoder **event debouncing and dispatching** module. You feed it "one step forward / backward" from your own A/B decoding code (e.g. in an EXTI ISR); it confirms the steps, queues them and calls your callbacks from the main loop.

> This module does **not** decode the A/B phase signals. The push button of an encoder is also out of scope (use a key library such as MicroKey for short / long press).

## Features

- Direction-aware debouncing: a step is confirmed after N consecutive pulses in the same direction.
- Idle timeout: leftover, incomplete counts caused by noise are discarded automatically.
- Event counters instead of flags: fast rotation never merges two steps into one.
- Lock-free: each counter is written by only one side (ISR or main loop).
- Bounded execution time: each `TimerHandler` call processes at most one event.
- Two allocation modes: dynamic (`MicroMem`) or user-provided static object.

## Files

| File | Description |
|---|---|
| `MicroEncoder.h` | Public API |
| `MicroEncoder.c` | Implementation |
| `MicroEncoder_types.h` | Types, status codes, object definition |
| `MicroEncoder_conf.h` | Compile-time configuration |

## Configuration

Edit `MicroEncoder_conf.h`:

| Macro | Description |
|---|---|
| `MICROENCODER_USE_MEM` | `1`: the object is allocated by `MicroMem_Alloc()` (requires `MicroMem`). `0`: the user supplies a static `MicroEncoder_Obj_t`. |

Runtime configuration (`MicroEncoder_Conf_t`):

| Field | Description |
|---|---|
| `debounce` | Consecutive same-direction pulses required to confirm one step. `0` or `1` = confirm immediately. |
| `timeout` | Idle timeout in ticks. When no pulse arrives for this long, incomplete debounce counts are cleared. `0` = disabled. |
| `up_cb` / `up_param` | Callback for forward rotation. |
| `down_cb` / `down_param` | Callback for reverse rotation. |

## Quick Start

```c
#include "MicroEncoder.h"

static void OnUp(void *p)   { /* value + 1 */ }
static void OnDown(void *p) { /* value - 1 */ }

static MicroEncoder_Handle_t enc = NULL;   /* must be NULL when MICROENCODER_USE_MEM == 1 */

int main(void)
{
    MicroEncoder_Conf_t cfg =
    {
        .debounce = 1,
        .timeout  = 50,          /* 50 ms with a 1 ms tick */
        .up_cb    = OnUp,
        .down_cb  = OnDown,
    };

    MicroEncoder_Init(&enc, &cfg);

    while (1)
    {
        MicroEncoder_TimerHandler(enc);   /* dispatch callbacks */
    }
}

/* A/B phase decoding (EXTI ISR) */
void EXTIx_IRQHandler(void)
{
    if (/* forward */) MicroEncoder_SetUp(enc);
    else               MicroEncoder_SetDown(enc);
}

/* 1 ms timer interrupt (can be omitted when timeout == 0) */
void TIMx_IRQHandler(void)
{
    MicroEncoder_TickHandler(enc);
}
```

With `MICROENCODER_USE_MEM == 0`:

```c
static MicroEncoder_Obj_t enc_obj;
MicroEncoder_Init(&enc_obj, &cfg);
```

## API

| Function | Description |
|---|---|
| `MicroEncoder_Init` | Create / initialize an instance. |
| `MicroEncoder_SetUp` | Report one forward pulse (may be called from an ISR). |
| `MicroEncoder_SetDown` | Report one reverse pulse (may be called from an ISR). |
| `MicroEncoder_Reset` | Clear counters and discard pending events. |
| `MicroEncoder_TickHandler` | Call from a fixed-period timer ISR. Drives the idle timeout. |
| `MicroEncoder_TimerHandler` | Call periodically from the main loop. Processes at most one event per call. |

### Status codes

| Code | Meaning |
|---|---|
| `MICROENCODER_OK` | Success |
| `MICROENCODER_ERR` | Already initialized |
| `MICROENCODER_MEMFULL` | Allocation failed |
| `MICROENCODER_BUSY` | Reserved |
| `MICROENCODER_INVALID_PARAM` | NULL pointer or invalid argument |

## How It Works

```
ISR:        SetUp() --> debounce count --> up_event++
Main loop:  TimerHandler() --> if (up_done != up_event) { up_done++; up_cb(); }
```

- `up_event` is written only by the ISR side, `up_done` only by the main loop. Pending events = `event - done`.
- Calling `SetUp` clears the opposite direction's count (and vice versa), so isolated reverse glitches are filtered when `debounce >= 2`.

## Timeout

With `debounce >= 2`, a few noise pulses may leave a partial count. Without a timeout, it could be combined with a real rotation later and produce a false step. With `timeout` set, if no pulse arrives for `timeout` ticks, the partial counts are cleared.

- `debounce` is `0` or `1`: timeout is not needed, set it to `0`.
- Choose a value slightly larger than the longest normal gap between two pulses (typically 50~100 ms). Too small a value makes slow rotation unresponsive.

## Notes

1. Call `SetUp` and `SetDown` from the same context (e.g. one EXTI ISR). Calling them from different interrupt priorities causes races on the counters.
2. `TimerHandler` handles one event per call. Call it often enough to keep up with the fastest rotation, otherwise events pile up and the response lags.
3. Mechanical encoders should still have hardware RC filtering, or a state-table decoder in the ISR.

## License

Copyright (c) 2026 xfp23
