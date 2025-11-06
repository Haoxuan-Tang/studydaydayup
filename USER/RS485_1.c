#include "RS485_1.h"
#include <stdio.h>
#include <string.h>
#include "pelco_d.h"

// DMA接收缓冲区与最后一帧缓存
static uint8_t s_dma_rx_buf[RS4851_RX_BUFFER_SIZE];
static uint8_t s_frame[RS4851_FRAME_LEN];
volatile uint8_t s_rs4851_rx_ok = 0;
// 临时缓冲区
static uint8_t  s_idle_copy_buf[RS4851_RX_BUFFER_SIZE];
static volatile uint16_t s_idle_copy_size = 0;
static volatile uint8_t  s_idle_event_pending = 0;
// 轻量化错误处理所需的标志与最后错误码
static volatile uint8_t  s_rs4851_need_recover = 0;
static volatile uint32_t s_rs4851_last_error  = 0;

static void RS4851_RestartDMA(UART_HandleTypeDef *huart)
{
    // 重新启动DMA至空闲事件接收
    // 清空缓冲区，便于调试打印更清晰
    memset(s_dma_rx_buf, 0, sizeof(s_dma_rx_buf));
    
    HAL_StatusTypeDef st = HAL_UARTEx_ReceiveToIdle_DMA(huart, s_dma_rx_buf, sizeof(s_dma_rx_buf));
    if (st != HAL_OK) {
        // 若重启失败，交由主循环做完整恢复
        s_rs4851_need_recover = 1;
    }
}

void RS4851_Init(void)
{
    // 默认进入接收模式（DE/RE=低）
    HAL_GPIO_WritePin(RS485_CH1_DIR_PORT, RS485_CH1_DIR_PIN, GPIO_PIN_RESET);

    // 使用DMA+空闲中断开始接收
    RS4851_RestartDMA(&huart2);
}

// 扫描DMA缓冲区，提取7字节Pelco-D帧，解析并设置标志位
static void RS4851_ScanAndProcessFrames(const uint8_t *buf, uint16_t size)
{
    if (buf == NULL || size < RS4851_FRAME_LEN) return;

    for (uint16_t i = 0; i + RS4851_FRAME_LEN <= size; ++i) {
        // 起始同步字节匹配
        if (buf[i] != PELCO_D_SYNC) continue;

        // 拷贝可能的帧
        memcpy(s_frame, &buf[i], RS4851_FRAME_LEN);
        // 校验并处理
        if (PelcoD_ProcessFrame(s_frame, RS4851_FRAME_LEN)) {
            // 记录收到有效帧，供打印/调试
            s_rs4851_rx_ok = 1;
            return; // 每次只处理一帧
        }
    }
}

// 由全局RxEvent回调转发进来
void RS4851_OnRxEvent(UART_HandleTypeDef *huart, uint16_t size)
{
    if (huart == NULL || huart->Instance != RS485_CH1_UART)
        return;

    // 仅在 IDLE 事件解析并重启 DMA（避免对半帧进行解析）
    uint32_t evt = HAL_UARTEx_GetRxEventType(huart);
    if (evt == HAL_UART_RXEVENT_IDLE)
    {
        __HAL_UART_FLUSH_DRREGISTER(huart);
        __HAL_UART_CLEAR_IDLEFLAG(huart);
        HAL_UART_DMAStop(huart);

        if (size > 0)
        {
            memcpy(s_idle_copy_buf, s_dma_rx_buf, size);
            s_idle_copy_size = size;
            s_idle_event_pending = 1;
        }
        // 重置 DMA 和 UART 状态
        __HAL_DMA_DISABLE(huart->hdmarx);
        __HAL_UNLOCK(huart); 
        huart->RxState = HAL_UART_STATE_READY;
        __HAL_UNLOCK(huart->hdmarx);
        huart->hdmarx->State = HAL_DMA_STATE_READY;
        // 立刻重启DMA空闲接收，保持持续接收能力
        RS4851_RestartDMA(huart);
    }
}

// USART2 错误回调转发：快速恢复并重启DMA+空闲接收
void RS4851_OnError(UART_HandleTypeDef *huart)
{
    if (huart == NULL || huart->Instance != RS485_CH1_UART) return;
    s_rs4851_last_error = huart->ErrorCode;
    s_rs4851_need_recover = 1;
}

// 主循环调用：执行完整恢复流程
static void RS4851_DoRecovery(UART_HandleTypeDef *huart)
{
    if (huart == NULL || huart->Instance != RS485_CH1_UART) return;

    // 停止可能存在的DMA传输
    if (huart->hdmarx != NULL) {
        HAL_UART_DMAStop(huart);
    }

    // 关闭UART
    CLEAR_BIT(huart->Instance->CR1, USART_CR1_UE);

    // 清除所有相关标志
    __HAL_UART_CLEAR_OREFLAG(huart);
    __HAL_UART_CLEAR_NEFLAG(huart);
    __HAL_UART_CLEAR_PEFLAG(huart);
    __HAL_UART_CLEAR_FEFLAG(huart);
    __HAL_UART_CLEAR_IDLEFLAG(huart);
    __HAL_UART_CLEAR_FLAG(huart, UART_FLAG_TC);

    // 重新初始化UART
    HAL_UART_Init(huart);
    huart->gState = HAL_UART_STATE_READY;
    huart->RxState = HAL_UART_STATE_READY;

    // 方向恢复到接收
    HAL_GPIO_WritePin(RS485_CH1_DIR_PORT, RS485_CH1_DIR_PIN, GPIO_PIN_RESET);

    // 重新启动DMA空闲接收
    RS4851_RestartDMA(huart);
}

void ProcessRS4851Data(void)
{
    // 若有待恢复任务，主循环执行完整恢复
    if (s_rs4851_need_recover) {
        RS4851_DoRecovery(&huart2);
        s_rs4851_need_recover = 0;
    }

    // 处理挂起的IDLE事件：解析帧并在主循环中重启DMA
    if (s_idle_event_pending) {
        RS4851_ScanAndProcessFrames(s_idle_copy_buf, s_idle_copy_size);
        s_idle_event_pending = 0;
    }

    if (s_rs4851_rx_ok) {
        printf("RS4851 RX:");
        for (int i = 0; i < RS4851_FRAME_LEN; ++i) {
            printf(" %02X", s_frame[i]);
        }
        printf("\r\n");
        // 已在解析时调用PelcoD_ProcessFrame，这里仅清标志
        s_rs4851_rx_ok = 0;
    }
}