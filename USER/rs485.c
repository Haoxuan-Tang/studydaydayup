#include "rs485.h"
#include "string.h"
#include "RS485_1.h"



/*          485处理             */

RS485_HandleTypeDef rs485_channels[RS485_CHANNELS];  // RS485通道数组

/**
 * @brief  查找UART对应的通道号
 * @param  huart: UART句柄指针
 * @retval 通道号（0~RS485_CHANNELS-1），未找到返回0xFF
 */
 uint8_t RS485_FindChannelByUART(UART_HandleTypeDef *huart) {
    for (uint8_t i = 0; i < RS485_CHANNELS; i++) {
        if (rs485_channels[i].huart == huart) {
            return rs485_channels[i].channel_id;  // 返回结构体中存储的通道号
        }
    }
    return 0xFF;  // 未找到对应通道
}

/**
 * @brief  初始化所有RS485通道
 * @retval 无
 */

/**
 * @brief  初始化指定的RS485通道
 * @param  channel: 通道号 (0到RS485_CHANNELS-1)
 * @param  huart: UART句柄指针
 * @param  dir_port: 方向控制引脚端口
 * @param  dir_pin: 方向控制引脚
 * @retval HAL状态
 */
HAL_StatusTypeDef RS485_InitChannel(uint8_t channel, UART_HandleTypeDef *huart, 
                                   GPIO_TypeDef *dir_port, uint16_t dir_pin) {
    if (channel >= RS485_CHANNELS) {
        return HAL_ERROR;
    }
    
    rs485_channels[channel].huart = huart;
    rs485_channels[channel].channel_id = channel;
    rs485_channels[channel].dir_port = dir_port;
    rs485_channels[channel].dir_pin = dir_pin;
    rs485_channels[channel].rx_len = 0;
    rs485_channels[channel].tx_len = 0;
    
    rs485_channels[channel].rx_frame_complete = 0;
    
    // 初始化外部状态机
    rs485_channels[channel].state = RS485_STATE_HAL_OK;
    
    // 清空缓冲区
    memset(rs485_channels[channel].rx_buffer, 0, RS485_RX_BUFFER_SIZE);
    memset(rs485_channels[channel].tx_buffer, 0, RS485_TX_BUFFER_SIZE);
    
    //开始接收
    RS485_Receive(channel);

    return HAL_OK;
}

/**
 * @brief  设置指定RS485通道的工作模式
 * @param  channel: 通道号
 * @param  mode: RS485_MODE_RX或RS485_MODE_TX
 * @retval 无
 */
void RS485_SetMode(uint8_t channel, uint8_t mode) {
    if (channel >= RS485_CHANNELS) {
        return;
    }
    
    if (mode == RS485_MODE_TX) {
        HAL_GPIO_WritePin(rs485_channels[channel].dir_port, 
                         rs485_channels[channel].dir_pin, GPIO_PIN_SET);
    } else {
        HAL_GPIO_WritePin(rs485_channels[channel].dir_port, 
                         rs485_channels[channel].dir_pin, GPIO_PIN_RESET);
    }
}



/**
 * @brief  直接通过指定RS485通道发送数据
 * @param  channel: 通道号
 * @param  pData: 要发送的数据指针
 * @param  Size: 数据长度
 * @param  Timeout: 超时时间
 * @retval HAL状态
 */
HAL_StatusTypeDef RS485_SendData(uint8_t channel, uint8_t *pData, uint16_t Size, uint32_t Timeout) {
    if (channel >= RS485_CHANNELS || rs485_channels[channel].state != RS485_STATE_HAL_OK) {
        return HAL_ERROR;
    }
    
    RS485_HandleTypeDef *ch = &rs485_channels[channel];
    UART_HandleTypeDef *huart = ch->huart;
    
    // 标记通道为忙，防止并发发送
    ch->state = RS485_STATE_TX_BUSY;
    HAL_StatusTypeDef status;
    RS485_SetMode(channel, RS485_MODE_TX);
    status = HAL_UART_Transmit(huart, pData, Size, Timeout);
    if (status != HAL_OK) {
        printf("RS485 Ch%d: HAL_UART_Transmit failed\r\n", channel);
        ch->state = RS485_STATE_ERROR_RECOVERY;
        return status;
    }
    //使用的是非中断发送，在这恢复状态
    RS485_SetMode(channel, RS485_MODE_RX);
    ch->state = RS485_STATE_HAL_OK;
    return status;
}

/**
 * @brief  填充指定RS485通道的发送缓冲区
 * @param  channel: 通道号
 * @param  pData: 要发送的数据指针
 * @param  Size: 数据长度
 * @retval HAL状态
 */
HAL_StatusTypeDef RS485_PrepareTxData(uint8_t channel, uint8_t *pData, uint16_t Size) {
    if (channel >= RS485_CHANNELS || Size > RS485_TX_BUFFER_SIZE) {
        return HAL_ERROR;
    }
    memset(rs485_channels[channel].tx_buffer, 0, RS485_TX_BUFFER_SIZE);
    memcpy(rs485_channels[channel].tx_buffer, pData, Size);
    rs485_channels[channel].tx_len = Size;
    return HAL_OK;
}



/**
 * @brief  启动指定RS485通道的接收
 * @param  channel: 通道号
 * @retval 无
 */
void RS485_Receive(uint8_t channel) {
    if (channel >= RS485_CHANNELS || rs485_channels[channel].state != RS485_STATE_HAL_OK) {
        return;
    }
    RS485_HandleTypeDef *ch = &rs485_channels[channel];
    UART_HandleTypeDef *huart = ch->huart;
    
    // 设置为接收模式
    RS485_SetMode(channel, RS485_MODE_RX);
    //设置状态机为接收繁忙
    rs485_channels[channel].state = RS485_STATE_RX_BUSY;
    // 清空接收缓冲区
    RS485_ClearReceiveBuffer(channel);
    HAL_StatusTypeDef status = HAL_UARTEx_ReceiveToIdle_IT(huart, ch->rx_buffer, RS485_RX_BUFFER_SIZE);
    
    if (status != HAL_OK) {
        printf("RS485 Ch%d: HAL_UARTEx_ReceiveToIdle_IT failed, status=%d\r\n", channel, status);
        ch->state = RS485_STATE_ERROR_RECOVERY;
    }
}


/**
 * @brief  清除指定RS485通道的接收缓冲区
 * @param  channel: 通道号
 * @retval 无
 */
void RS485_ClearReceiveBuffer(uint8_t channel) {
    if (channel >= RS485_CHANNELS) {
        return;
    }
    rs485_channels[channel].rx_len = 0;
    memset(rs485_channels[channel].rx_buffer, 0, RS485_RX_BUFFER_SIZE);
}


//UART接收完成回调函数
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t ReceivedSize) 
{
  // Pelco-D的USART2由RS485_1模块管理（DMA+空闲中断方案）
  if (huart && huart->Instance == RS485_CH1_UART) {
    RS4851_OnRxEvent(huart, ReceivedSize);
    return;
  }
  // 其他通道使用通用rs485处理
  RS485_UARTEx_RxEventCallback(huart,ReceivedSize);
}
/**
 * @brief  UART接收完成回调函数（字节级）
 * @param  huart: UART句柄指针
 * @retval 无
 */
void RS485_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t ReceivedSize) {
    uint8_t channel = RS485_FindChannelByUART(huart);
    if (channel >= RS485_CHANNELS) {
        return;
    }

    if (ReceivedSize > 0 && ReceivedSize != RS485_RX_BUFFER_SIZE) {
        rs485_channels[channel].rx_len = ReceivedSize;
        // 设置接收完成标志
        rs485_channels[channel].rx_frame_complete = 1;
        rs485_channels[channel].state = RS485_STATE_HAL_OK;
    }
}


// UART错误回调函数
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    // RS485_1 (USART2) 使用独立的DMA+空闲接收方案，单独恢复
    if (huart && huart->Instance == RS485_CH1_UART) {
        RS4851_OnError(huart);
        return;
    }
    // 非 USART2 保留通用恢复处理
    UART_Error_Recovery(huart);
}

/**
 * @brief  UART错误回调函数
 * @param  huart: UART句柄指针
 * @retval 无
 */
void UART_Error_Recovery(UART_HandleTypeDef *huart)
{
    uint8_t channel = RS485_FindChannelByUART(huart);
    if (channel >= RS485_CHANNELS) {
        return;
    }
    RS485_HandleTypeDef *ch = &rs485_channels[channel];
    
    //printf("RS485 Ch%d: Error 0x%x\r\n", channel, err);
    
    // 1. 强制停止可能存在的DMA传输（如果使用了DMA）
    //HAL_UART_DMAStop(huart);

    // 2. 禁用UART的发送器和接收器
    // 这一步通过操作硬件寄存器来完成，是恢复的关键
    CLEAR_BIT(huart->Instance->CR1, USART_CR1_UE); // 关闭UART

    // 3. 清除所有错误和状态标志
    __HAL_UART_CLEAR_OREFLAG(huart);
    __HAL_UART_CLEAR_NEFLAG(huart);
    __HAL_UART_CLEAR_PEFLAG(huart);
    __HAL_UART_CLEAR_FEFLAG(huart);
    __HAL_UART_CLEAR_IDLEFLAG(huart);
    __HAL_UART_CLEAR_FLAG(huart, UART_FLAG_TC);

    // 4. 重新初始化UART外设
    // 这会重新配置所有寄存器，相当于一个软重启
    HAL_UART_Init(huart);

    // 5. （可选但推荐）手动将HAL句柄的状态重置为READY
    // 因为HAL_UART_Init 通常会做这一步，但显式设置更安全
    huart->gState = HAL_UART_STATE_READY;
    huart->RxState = HAL_UART_STATE_READY;
    
    RS485_InitChannel(channel, huart, ch->dir_port, ch->dir_pin);
}




