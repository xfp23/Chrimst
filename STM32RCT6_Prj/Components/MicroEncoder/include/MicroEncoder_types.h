#ifndef MICROENCODER_TYPES_H
#define MICROENCODER_TYPES_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "MicroEncoder_conf.h"
#if MICROENCODER_USE_MEM
#include "MicroMem.h"
#endif

#ifdef __cplusplus
extern "C" {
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
/* 返回 AB 电平：bit1 = A，bit0 = B */
typedef uint8_t (*MicroEncoder_Read_t)(void *param);

typedef struct
{
    MicroEncoder_Read_t read_cb;    /* 唯一和硬件相关的接口 */
    void *read_param;
    uint8_t steps;                  /* 每格状态数：4 或 2 */
    bool reverse;                   /* 方向反了置 true */
    MicroEncoder_Func_t up_cb;
    MicroEncoder_Func_t down_cb;
    void *up_param;
    void *down_param;
} MicroEncoder_Conf_t;

typedef struct
{
    MicroEncoder_Conf_t conf;
    uint8_t last;                   /* 上次 AB 状态 */
    int8_t acc;                     /* 本格累计 */
    volatile uint32_t pos;          /* 只由 TickHandler 写 */
    uint32_t done;                  /* 只在主循环侧写 */
} MicroEncoder_Obj_t;

typedef MicroEncoder_Obj_t *MicroEncoder_Handle_t;

#ifdef __cplusplus
}
#endif
#endif