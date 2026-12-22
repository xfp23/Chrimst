#include "Bsp_uart.h"
#include "main.h"

#if BSP_UART_ENABLE

static uint8_t Bsp_Uart_buf[BSP_UART_INSTANCE_NUM][BSP_UART_BUF_SIZE] = {0};

void Bsp_Uart_Init(void)
{
    HAL_UART_Receive_DMA(&huart1, Bsp_Uart_buf[0], BSP_UART_BUF_SIZE);
    __HAL_UART_ENABLE_IT(&huart1, UART_IT_IDLE);
    HAL_UART_Receive_IT(&huart1, Bsp_Uart_buf[0], BSP_UART_BUF_SIZE);
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1)
    {

        if (__HAL_UART_GET_FLAG(&huart1, UART_FLAG_IDLE) != RESET)
        {
            __HAL_UART_CLEAR_IDLEFLAG(&huart1);
            HAL_UART_DMAStop(&huart1); // 停止dma接收

            // 用户回调
            uint16_t rxLen = BSP_UART_BUF_SIZE - __HAL_DMA_GET_COUNTER(huart1.hdmarx);

            MicroOS_TriggerMessageEvent(OSAL_MSGEVENT_UARTRX,Bsp_Uart_buf[0],rxLen);
            HAL_UART_Receive_DMA(&huart1, Bsp_Uart_buf[0], BSP_UART_BUF_SIZE);
        }
    }
}

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1)
    {
        // USART1 DMA 发送完成
        uint8_t args = 1;
        MicroOS_TriggerMessageEvent(OSAL_MSGEVENT_UARTTXDONE,&args,1);
        // 用户回调
    }
}

int Bsp_Uart_Transmit_ASYNC(uint8_t Instanse, const uint8_t *Pdata, size_t size)
{
    if (Instanse == 1)
    {
        return (int)HAL_UART_Transmit_DMA(&huart1, Pdata, size);
    }

    return -1;
}

#endif
