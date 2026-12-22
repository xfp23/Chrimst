/**
 * @file MicroBuzzer_types.h
 * @author xfp23
 * @brief 
 * @version 0.1
 * @date 2026-12-23
 * 
 * @copyright Copyright (c) 2026
 * 
 */
#ifndef MICROBUZZER_TYPES_H
#define MICROBUZZER_TYPES_H

#include "stdint.h"
#include "MicroBuzzer_conf.h"
#include "stdlib.h"
#include "stdbool.h"
#include "string.h"
#if MICROBUZZER_USE_MEM
#include "MicroMem.h"
#endif

#ifdef __cplusplus
extern "C"
{
#endif

typedef enum
{
    MICROBUZZER_OK,
    MICROBUZZER_ERR,
    MICROBUZZER_MEMFULL,
    MICROBUZZER_BUSY,
    MICROBUZZER_INVALID_PARAM,
} MicroBuzzer_Status_t;

typedef enum
{
    MICROBUZZER_STEP_IDLE = 0,
    MICROBUZZER_STEP_START,     /* 准备开始响 */
    MICROBUZZER_STEP_ON,        /* 正在响, 等 start_tick 到 */
    MICROBUZZER_STEP_OFF,       /* 间隔中, 等 stop_tick 到 */
} MicroBuzzer_Step_t;

typedef void (*MicroBuzzer_Func_t)(void *param);

typedef struct
{
    MicroBuzzer_Func_t start;
    MicroBuzzer_Func_t stop;
    void *start_param;
    void *stop_param;

} MicroBuzzer_Conf_t;

typedef struct
{
    uint32_t start_tick;        /* 每次响的时长 (tick) */
    uint32_t stop_tick;         /* 每次间隔的时长 (tick) */
    uint32_t count;             /* 响几下, 0 = 无限 */
    uint32_t done;              /* 已响完几下 */
    bool     active;
} MicroBuzzer_Run_t;

typedef struct
{
    MicroBuzzer_Conf_t conf;
    volatile uint32_t run_tick; // tick
    volatile MicroBuzzer_Run_t run; // runtime
    uint8_t step; 
} MicroBuzzer_Obj_t;

typedef MicroBuzzer_Obj_t *MicroBuzzer_Handle_t;

#ifdef __cplusplus
}
#endif

#endif
