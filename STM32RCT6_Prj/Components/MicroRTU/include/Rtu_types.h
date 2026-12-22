#ifndef RTU_TYPES_H
#define RTU_TYPES_H

#include "Rtu_conf.h"
#include "stdint.h"
#include "stdbool.h"
#include "stdlib.h"
#include "string.h"
#if RTU_USE_MEM
#include "MicroMem.h"
#endif

#ifdef __cplusplus
extern "C"
{
#endif

typedef enum
{
    RTU_OK,
    RTU_ERR,
    RTU_PERMISS_ERR, // Insufficient permissions
    RTU_READ_HOLD_REG,
    RTU_WRITE_HOLD_REG, // Write Hold Register
    RTU_READ_COIL,      // Read Ciol
    RTU_WRITE_COIL,     // 写线圈
    RTU_READ_INPUT_REG,
    RTU_NOACTIVE,
    RTU_ExCEPT_ACTIVE, // 有异常激活
    RTU_BUSY,
} RTU_Sta_t;

typedef enum
{
    RTU_PERMISS_OR, // only read
    RTU_PERMISS_RW, // read and write
} /*__attribute__((packed))*/ RTU_Permiss_t;

typedef enum
{
    RTU_RW_READ,
    RTU_RW_WRITE,
} RTU_RW_t;

typedef enum
{
    RTU_EX_NONE = 0x00,
    RTU_EX_ILLEGAL_FUNC = 0x01,  // 不支持该功能
    RTU_EX_ILLEGAL_ADDR = 0x02,  // 地址不在范围内
    RTU_EX_ILLEGAL_VALUE = 0x03, // 数量或数值非法
    RTU_EX_SLAVE_FAILURE = 0x04, // 内部处理出错
    RTU_EX_SLAVE_BUSY = 0x06,    // 设备正忙
} RTU_ExceptionCode_t;

typedef enum
{
    /** Def Coils */
    RTU_FUNC_READ_COILS = 0x01,           // read coils
    RTU_FUNC_MULTIPLE_WRITE_COILS = 0x0F, // read mulitiple coils
    RTU_FUNC_WRITE_SINGLE_COILS = 0x05,   // write single coils

    /** Def Hold Register */
    RTU_FUNC_READ_HOLD_REGS = 0x03,     // read hold regs
    RTU_FUNC_WRITE_SINGLE_REG = 0x06,   // write single regs
    RTU_FUNC_MULTIPLE_WRITE_REG = 0x10, // write mulitple regs

    /** Def Input Register */
    RTU_FUNC_READ_INPUT_REG = 0x04,     // read input regs

} RTU_FunctionCode_t;

typedef enum {
    RTU_TYPE_DEFAULT, // raw data
    RTU_TYPE_U8,
    RTU_TYPE_U16,
    RTU_TYPE_U32,
    RTU_TYPE_INT8,
    RTU_TYPE_INT16,
    RTU_TYPE_INT32,
    RTU_TYPE_FLOAT,
    RTU_TYPE_DOUBLE,
    RTU_TYPE_RAW,
} RTU_DataType_t;

#ifdef __cplusplus
}
#endif

#endif
