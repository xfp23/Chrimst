/**
 * @file MicroEncoder_types.h
 * 
 * @author xfp23
 * @brief 
 * @version 0.1
 * @date 2026-12-23
 * 
 * @copyright Copyright (c) 2026
 * 
 */
#ifndef MICROENCODER_TYPES_H
#define MICROENCODER_TYPES_H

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
    uint32_t debounce; // 消抖系数
    MicroEncoder_Func_t up_cb;
    MicroEncoder_Func_t down_cb;
    // 编码器的中间按钮是一个按键 区分长短按交给microkey负责
} MicroEncoder_Conf_t;

typedef struct
{
    MicroEncoder_Conf_t conf;
} MicroEncoder_Obj_t;

typedef MicroEncoder_Obj_t *MicroEncoder_Handle_t;

#ifdef __cplusplus
}
#endif

#endif
