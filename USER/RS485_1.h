#ifndef __RS485_1_H__
#define __RS485_1_H__

#include "stm32f2xx_hal.h"
#include "usart.h"

// 方向控制（RS485 DE/RE）
#define RS485_CH1_UART            USART2
#define RS485_CH1_DIR_PORT        GPIOD
#define RS485_CH1_DIR_PIN         GPIO_PIN_7

// 模式切换
#define RS485_MODE_RX             0
#define RS485_MODE_TX             1

// 固定帧长度（7字节）
#define RS4851_FRAME_LEN          7

// DMA接收缓冲区大小（可容纳多帧，保守选择64字节）
#define RS4851_RX_BUFFER_SIZE     64

// API（DMA+空闲中断方案）
void RS4851_Init(void);
void ProcessRS4851Data(void);

// 供全局回调转发（在rs485.c内调用）
void RS4851_OnRxEvent(UART_HandleTypeDef *huart, uint16_t size);
// 供全局错误回调转发（在rs485.c内调用）
void RS4851_OnError(UART_HandleTypeDef *huart);

#endif