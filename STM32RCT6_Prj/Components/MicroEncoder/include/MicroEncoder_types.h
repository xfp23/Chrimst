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

typedef void (*MicroEncoder_Func_t)(void *param);

typedef struct
{
    uint32_t debounce;     
    uint32_t timeout;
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
} MicroEncoder_Obj_t;

typedef MicroEncoder_Obj_t *MicroEncoder_Handle_t;

#ifdef __cplusplus
}
#endif

#endif