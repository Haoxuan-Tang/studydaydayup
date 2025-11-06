#ifndef __I2C_MASTER_H_
#define __I2C_MASTER_H_


#include "main.h"
#include "stm32f2xx_hal.h"  

// 定义从设备地址 (7位地址0x50，HAL库会自动处理读写位)
#define I2C_SLAVE_ADDRESS (0x50 << 1)  

// 状态标志
typedef enum {
  I2C_HOST_READY = 0,
  I2C_HOST_BUSY_TX,
  I2C_HOST_BUSY_RX,
  I2C_HOST_ERROR_TX,
  I2C_HOST_ERROR_RX
} I2C_HOST_StateTypeDef;

// 外部变量声明
extern volatile I2C_HOST_StateTypeDef i2c_host_state;
extern I2C_HandleTypeDef hi2c1; 
extern uint8_t i2c_rxbuf;
extern uint8_t i2c_recv_ok;


// 函数声明
void I2C_Host_Init(void);
HAL_StatusTypeDef I2C_Host_Transmit_IT(uint8_t *pData, uint16_t Size);
HAL_StatusTypeDef I2C_Host_Receive_IT(uint8_t *pData, uint16_t Size);
void I2C_Host_TxCpltCallback(I2C_HandleTypeDef *hi2c);
void I2C_Host_RxCpltCallback(I2C_HandleTypeDef *hi2c);
void I2C_Host_ErrorHandle();
HAL_StatusTypeDef I2C_Host_PollSlaveData(void);
HAL_StatusTypeDef I2C_Host_StartReceive(void);
void HAL_I2C_ErrorCallback(I2C_HandleTypeDef *hi2c);
void HAL_I2C_AbortCpltCallback(I2C_HandleTypeDef *hi2c);

#endif /* I2C_HOST_H */










