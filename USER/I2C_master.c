#include "I2C_master.h"
#include "usart.h"

uint8_t i2c_rxbuf = 0;// 接收缓冲区
uint8_t i2c_recv_ok;// 接收完成标志

// 全局变量定义
volatile I2C_HOST_StateTypeDef i2c_host_state = I2C_HOST_READY;
static uint8_t is_polling_mode = 0;  // 标记是否处于轮询模式

// I2C主机初始化
void I2C_Host_Init(void) {
  // 确保I2C外设已停止
  HAL_I2C_DeInit(&hi2c1);
  // 重新初始化I2C
  HAL_I2C_Init(&hi2c1);
  // 重置状态
  i2c_host_state = I2C_HOST_READY;
}

// I2C主机中断发送函数
HAL_StatusTypeDef I2C_Host_Transmit_IT(uint8_t *pData, uint16_t Size) {
  HAL_StatusTypeDef status;

  if (i2c_host_state == I2C_HOST_BUSY_RX) {
    // 中止当前接收操作
    HAL_I2C_Master_Abort_IT(&hi2c1, I2C_SLAVE_ADDRESS);
  }
   // 检查是否就绪
  if (i2c_host_state != I2C_HOST_READY) {
    return HAL_BUSY;
  }
  // 设置状态为发送中
  i2c_host_state = I2C_HOST_BUSY_TX;
  
  // 启动中断发送
  status = HAL_I2C_Master_Transmit_IT(&hi2c1, I2C_SLAVE_ADDRESS, pData, Size);
  if (status != HAL_OK) {
    i2c_host_state = I2C_HOST_ERROR_TX;
  }
  
  return status;
}

// I2C主机中断接收函数
HAL_StatusTypeDef I2C_Host_Receive_IT(uint8_t *pData, uint16_t Size) {
  HAL_StatusTypeDef status;
  
  // 检查I2C主机是否就绪
  if (i2c_host_state != I2C_HOST_READY) {
    return HAL_BUSY;
  }
  
  // 设置状态为接收中
  i2c_host_state = I2C_HOST_BUSY_RX;
  
  // 启动中断接收
  status = HAL_I2C_Master_Receive_IT(&hi2c1, I2C_SLAVE_ADDRESS, pData, Size);
  if (status != HAL_OK) {
    i2c_host_state = I2C_HOST_ERROR_RX;
  }
  return status;
}

// I2C发送完成回调函数
void I2C_Host_TxCpltCallback(I2C_HandleTypeDef *hi2c) {
  if (hi2c->Instance == hi2c1.Instance) {
    i2c_host_state = I2C_HOST_READY;
    printf("I2C Transmission Complete!\r\n");
    
    // 如果是轮询模式，发送完成后直接启动接收
    if (is_polling_mode == 1) {
      is_polling_mode = 0;
      // 启动接收从机数据
      I2C_Host_Receive_IT(&i2c_rxbuf, 1);
      printf("Waiting for slave response...\r\n");
    }
  }
}

// I2C接收完成回调函数
void I2C_Host_RxCpltCallback(I2C_HandleTypeDef *hi2c) {
  if (hi2c->Instance == hi2c1.Instance) {
    i2c_host_state = I2C_HOST_READY;
    i2c_recv_ok = 1; // 设置接收完成标志
  }
}

// I2C错误回调函数
void I2C_Host_ErrorHandle() 
{
  if (i2c_host_state == I2C_HOST_ERROR_TX || i2c_host_state == I2C_HOST_ERROR_RX) {
    i2c_host_state = I2C_HOST_READY;
    
  }
}

// 轮询从机数据函数
HAL_StatusTypeDef I2C_Host_PollSlaveData(void) {
  HAL_StatusTypeDef status = HAL_ERROR;
  
  // 检查I2C主机是否就绪
  if (i2c_host_state != I2C_HOST_READY) {
    return HAL_BUSY;
  }
  
  // 发送查询命令给从机
  static uint8_t query_cmd = 0xFF; // 查询命令
  is_polling_mode = 1;  // 设置轮询模式标志
  status = I2C_Host_Transmit_IT(&query_cmd, 1);
  
  if (status == HAL_OK) {
    printf("query_cmd send ok\r\n");
  } else {
     //printf("query_cmd send fail: %d. I2C State: 0x%02x\r\n", status, hi2c1.State);
    is_polling_mode = 0;  // 发送失败，清除标志
  }
  
  return status;
}

// 启动接收从机数据
HAL_StatusTypeDef I2C_Host_StartReceive(void) {
  if (i2c_host_state == I2C_HOST_READY) {
    return I2C_Host_Receive_IT(&i2c_rxbuf, 1);
  }
  return HAL_BUSY;
}

// HAL I2C错误回调函数
void HAL_I2C_ErrorCallback(I2C_HandleTypeDef *hi2c) {
  if (hi2c->Instance == hi2c1.Instance) {
    
    // 重置状态
    i2c_host_state = I2C_HOST_READY;
    is_polling_mode = 0;  // 清除轮询模式标志
    
    // 清除错误标志
    hi2c->ErrorCode = HAL_I2C_ERROR_NONE;
  }
}

void HAL_I2C_AbortCpltCallback(I2C_HandleTypeDef *hi2c)
{
  if (hi2c->Instance == hi2c1.Instance) {
    i2c_host_state = I2C_HOST_READY;
    is_polling_mode = 0;
  }
}