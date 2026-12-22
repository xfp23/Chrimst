#ifndef MODBUS_RTU_TYPES_H
#define MODBUS_RTU_TYPES_H

#include "Rtu_types.h"

#ifdef __cplusplus
extern "C"
{
#endif

typedef struct {
    uint16_t addr; // Trigger addr
    RTU_RW_t op;
    uint16_t value; // bus op value
}RtuSlave_Ctx_t;

typedef RTU_ExceptionCode_t (*RtuSlave_Func_t)(RtuSlave_Ctx_t *ctx);

typedef struct RtuSlave_Register
{
    uint16_t address;
    uint8_t permiss;
    uint8_t type;
    float factor;
    float offset;

    RtuSlave_Func_t callback;
    void *value;

    struct RtuSlave_Register *next;
} RtuSlave_Register_t;

typedef struct
{
    uint16_t addr;
    RTU_Permiss_t permiss;
    RTU_DataType_t type;
    float factor;
    float offset;

    RtuSlave_Func_t callback;
    void *data;
} RtuSlave_RegisterMap_t;

typedef struct
{
    bool ready;
    size_t len;
} RtuSlave_GFrame_t;

typedef struct
{
    uint8_t id;
    uint8_t board_id;

    uint8_t current_id;
    
    volatile uint8_t buf[RTU_DEFAULT_BUF_SIZE];
    volatile uint16_t buf_size;

    volatile RtuSlave_GFrame_t g_frame;
    volatile bool is_busy;
    volatile bool tx_waiting;
    volatile bool tx_timeout;

    volatile uint32_t tick;

    RtuSlave_Register_t *coils;       // coils / read and write
    RtuSlave_Register_t *holdingRegs; // holding / read and write
    RtuSlave_Register_t *inputRegs;   // input register / read only

} RtuSlave_Obj_t;

#ifdef __cplusplus
}
#endif

#endif 
