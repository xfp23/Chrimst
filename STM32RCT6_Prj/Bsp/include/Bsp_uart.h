#ifndef BSP_UART_H
#define BSP_UART_H

#include "Bsp_conf.h"
#include "usart.h"

#ifdef __cplusplus
extern "C"
{
#endif

#if BSP_UART_ENABLE

#define BSP_UART_INSTANCE_NUM 1

#define BSP_UART_BUF_SIZE 128u

extern void Bsp_Uart_Init(void);

extern int Bsp_Uart_Transmit_ASYNC(uint8_t Instanse,const uint8_t *Pdata, size_t size);
#endif

#ifdef __cplusplus
}
#endif

#endif
