#ifndef MICROENCODER_TYPES_H
#define MICROENCODER_TYPES_H

#include "stdint.h"
#include "stdbool.h"
#include "stdlib.h"
#include "string.h"
#include "MicroEncoder_conf.h"
#if MICROENCODER_USE_MEM
#include "MicroMem.h"
#endif

#ifdef __cplusplus
extern "C"
{
#endif

typedef enum
{
    MICROENCODER_OK,
    MICROENCODER_ERR,
    MICROENCODER_MEMFULL,
    MICROENCODER_BUSY,
    MICROENCODER_INVALID_PARAM,
} MicroEncoder_Status_t;

typedef enum
{
    MICROENCODER_DIR_UP = 0,
    MICROENCODER_DIR_DOWN
} MicroEncoder_Dir_t;

typedef void (*MicroEncoder_Func_t)(void *param);

typedef struct
{
    uint32_t debounce;
    uint32_t timeout;
    uint16_t switch_time;
    MicroEncoder_Func_t up_cb;
    MicroEncoder_Func_t down_cb;
    void *up_param;
    void *down_param;
} MicroEncoder_Conf_t;

typedef struct
{
    MicroEncoder_Conf_t conf;

    volatile uint32_t up_count;
    volatile uint32_t down_count;
    volatile uint32_t idle_tick;

    volatile uint32_t up_event;
    volatile uint32_t down_event;
    uint32_t up_done;
    uint32_t down_done;
    volatile uint16_t lock_tick;     /* >0 表示方向已锁定 */
    volatile MicroEncoder_Dir_t dir; /* 锁定的方向 */
} MicroEncoder_Obj_t;

typedef MicroEncoder_Obj_t *MicroEncoder_Handle_t;

#ifdef __cplusplus
}
#endif

#endif
