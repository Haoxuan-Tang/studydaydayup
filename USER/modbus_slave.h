#ifndef INC_MODBUS_SLAVE_H_
#define INC_MODBUS_SLAVE_H_


#include "stdint.h"
#include "usart.h"
#include "rs485.h"





// Modbus从站存储区地址定义
//输出线圈
#define MODBUS_ADDR_LIGHT_ON 0x02
//输入线圈

//保持寄存器
#define MODBUS_ADDR_HOR_MOTOR 0x00
#define MODBUS_ADDR_VER_MOTOR 0x01
#define MODBUS_ADDR_WIPER_MOTOR 0x02
#define MODBUS_ADDR_HEATER 0x03
#define MODBUS_ADDR_LIGHT_Brightness 0x04
#define MODBUS_ADDR_LIGHT_MODE 0x05

// 功能码定义
#define MODBUS_FUNC_READ_COILS        0x01
#define MODBUS_FUNC_READ_DISCRETE     0x02
#define MODBUS_FUNC_READ_HOLDING_REGS 0x03
#define MODBUS_FUNC_READ_INPUT_REGS   0x04
#define MODBUS_FUNC_WRITE_SINGLE_COIL 0x05
#define MODBUS_FUNC_WRITE_SINGLE_REG  0x06
#define MODBUS_FUNC_WRITE_MULTIPLE_COILS 0x0F
#define MODBUS_FUNC_WRITE_MULTIPLE_REGS 0x10
#define MODBUS_FUNC_ERROR             0x80

// 错误码定义
#define MODBUS_ERR_ILLEGAL_FUNC       0x01  // 非法功能码
#define MODBUS_ERR_ILLEGAL_DATA_ADDR  0x02  // 非法数据地址
#define MODBUS_ERR_ILLEGAL_DATA       0x03  // 非法数据值
#define MODBUS_ERR_SLAVE_DEVICE_FAIL  0x04  // 从站设备故障

// 数据缓冲区大小定义（可根据实际需求调整）
#define COILS_SIZE            16  // 线圈数量（16 = 2字节）
#define DISCRETE_INPUTS_SIZE  16  // 离散输入数量
#define HOLDING_REGS_SIZE     16   // 保持寄存器数量
#define INPUT_REGS_SIZE       16   // 输入寄存器数量

// Modbus从站结构体
typedef struct {
    uint8_t address;                          // 从站地址
    uint8_t coils[COILS_SIZE / 8];            // 线圈（1字节=8个线圈）
    uint8_t discrete_inputs[DISCRETE_INPUTS_SIZE / 8];  // 离散输入
    uint16_t holding_regs[HOLDING_REGS_SIZE]; // 保持寄存器
    uint16_t input_regs[INPUT_REGS_SIZE];     // 输入寄存器
} ModbusSlaveTypeDef;

// 函数声明
void ModbusSlave_Init(ModbusSlaveTypeDef *slave, uint8_t addr);
void ModbusSlave_ProcessFrame(uint8_t channel, ModbusSlaveTypeDef *slave, 
                             uint8_t *frame, uint16_t len);


 uint16_t Modbus_CRC16(uint8_t *data, uint16_t len);
 uint16_t Modbus1_CRC16(uint8_t *ptr, uint16_t len);
#endif
