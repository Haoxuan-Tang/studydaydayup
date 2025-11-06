#ifndef __RS485_H__
#define __RS485_H__

#include "stm32f2xx_hal.h"
#include "usart.h"


// 通道 0：USART1 (PB6=TX, PB7=RX)，DE/RE=PB4
#define RS485_CH0_UART USART1
#define RS485_CH0_DIR_PORT GPIOB
#define RS485_CH0_DIR_PIN GPIO_PIN_4
// 通道 1：USART2 (PD5=TX, PD6=RX)，DE/RE=PD7
#define RS485_CH1_UART USART2
#define RS485_CH1_DIR_PORT GPIOD
#define RS485_CH1_DIR_PIN GPIO_PIN_7
// 通道 2：USART3 (PB10=TX, PB11=RX)，DE/RE=PE15   这是与核心板相连的485
#define RS485_CH2_UART USART3
#define RS485_CH2_DIR_PORT GPIOE
#define RS485_CH2_DIR_PIN GPIO_PIN_15

// 定义RS485通道数量
#define RS485_CHANNELS 3

// 定义RS485模式
#define RS485_MODE_RX 0
#define RS485_MODE_TX 1

// 定义缓冲区大小
#define RS485_RX_BUFFER_SIZE 256
#define RS485_TX_BUFFER_SIZE 256

// RS485外部状态机定义
typedef enum {
    RS485_STATE_HAL_OK = 0,         // 就绪状态
    RS485_STATE_TX_BUSY,            // 发送忙状态
    RS485_STATE_RX_BUSY,            // 接收忙状态
    RS485_STATE_ERROR_RECOVERY      // 错误恢复状态
} RS485_StateTypeDef;

// RS485通道配置结构体
typedef struct {
    UART_HandleTypeDef *huart;        // UART句柄
    uint8_t channel_id;               // 通道号
    GPIO_TypeDef *dir_port;           // 方向控制引脚端口
    uint16_t dir_pin;                 // 方向控制引脚
    uint8_t rx_buffer[RS485_RX_BUFFER_SIZE]; // 接收缓冲区
    uint16_t rx_len;                  // 接收数据长度
    uint8_t tx_buffer[RS485_TX_BUFFER_SIZE]; // 发送缓冲区
    uint16_t tx_len;                  // 发送数据长度
    volatile uint8_t    rx_frame_complete;  // 一帧数据接收完成标志
    
    // 新增外部状态机相关
    RS485_StateTypeDef state;      // 状态机状态
   
} RS485_HandleTypeDef;

// 定义RS485通道数组
extern RS485_HandleTypeDef rs485_channels[RS485_CHANNELS];

//只要在函数中指明通道号即可，因为初始化时已经把通道号和usart句柄绑定在一起了

// 函数声明
uint8_t RS485_FindChannelByUART(UART_HandleTypeDef *huart);
HAL_StatusTypeDef RS485_InitChannel(uint8_t channel, UART_HandleTypeDef *huart, 
                                   GPIO_TypeDef *dir_port, uint16_t dir_pin);
void RS485_SetMode(uint8_t channel, uint8_t mode);
HAL_StatusTypeDef RS485_PrepareTxData(uint8_t channel, uint8_t *pData, uint16_t Size);
HAL_StatusTypeDef RS485_SendData(uint8_t channel, uint8_t *pData, uint16_t Size, uint32_t Timeout);
void RS485_Receive(uint8_t channel);
void RS485_ClearReceiveBuffer(uint8_t channel);
void RS485_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t ReceivedSize);
void UART_Error_Recovery(UART_HandleTypeDef *huart);

#endif /* __RS485_H__ */

