#include "MgrModbusSlave.h"
#include "UserApp.h"

uint16_t hold_regs_data = 2323;

const static RtuSlave_RegisterMap_t hold_regs_table[] = {
    { .addr = 4085, .data = &hold_regs_data, .factor = 1, .offset = 0, .permiss = RTU_PERMISS_RW, .type = RTU_TYPE_DEFAULT, .callback = NULL,},
};

void MgrModbusSlave_Init(void)
{
    RtuSlave_Init();

    RtuSlave_RegisterHoldReg(hold_regs_table,RTU_MAP_SIZEOF(hold_regs_table));
}

void MgrModbusSlave_TimerHandler(void)
{
    RtuSlave_TimerHandler();
}

void MgrModbusSlave_TickHandler(void)
{
    RtuSlave_TickHandler();
}

int RtuSlave_Transmit(const uint8_t *data, size_t size)
{
#if BSP_UART_ENABLE
    if (Bsp_Uart_Transmit_ASYNC(1, data, size) != 0)
    {
        return 1;
    }
#else
	(void)data;
	(void)size;
#endif

    return 0;
}

void RtuSlave_TxDoneHook(void)
{
    // 485发送完成钩子
}
