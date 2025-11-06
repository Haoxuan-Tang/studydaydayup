#include "modbus_slave.h"
#include "string.h"
#include "rs485.h"
//#include "Utils.h"





// CRC16计算表
static const uint16_t crc16_table[] = {
    0x0000, 0xC0C1, 0xC181, 0x0140, 0xC301, 0x03C0, 0x0280, 0xC241,
    0xC601, 0x06C0, 0x0780, 0xC741, 0x0500, 0xC5C1, 0xC481, 0x0440,
    0xCC01, 0x0CC0, 0x0D80, 0xCD41, 0x0F00, 0xCFC1, 0xCE81, 0x0E40,
    0x0A00, 0xCAC1, 0xCB81, 0x0B40, 0xC901, 0x09C0, 0x0880, 0xC841,
    0xD801, 0x18C0, 0x1980, 0xD941, 0x1B00, 0xDBC1, 0xDA81, 0x1A40,
    0x1E00, 0xDEC1, 0xDF81, 0x1F40, 0xDD01, 0x1DC0, 0x1C80, 0xDC41,
    0x1400, 0xD4C1, 0xD581, 0x1540, 0xD701, 0x17C0, 0x1680, 0xD641,
    0xD201, 0x12C0, 0x1380, 0xD341, 0x1100, 0xD1C1, 0xD081, 0x1040,
    0xF001, 0x30C0, 0x3180, 0xF141, 0x3300, 0xF3C1, 0xF281, 0x3240,
    0x3600, 0xF6C1, 0xF781, 0x3740, 0xF501, 0x35C0, 0x3480, 0xF441,
    0x3C00, 0xFCC1, 0xFD81, 0x3D40, 0xFF01, 0x3FC0, 0x3E80, 0xFE41,
    0xFA01, 0x3AC0, 0x3B80, 0xFB41, 0x3900, 0xF9C1, 0xF881, 0x3840,
    0x2800, 0xE8C1, 0xE981, 0x2940, 0xEB01, 0x2BC0, 0x2A80, 0xEA41,
    0xEE01, 0x2EC0, 0x2F80, 0xEF41, 0x2D00, 0xEDC1, 0xEC81, 0x2C40,
    0xE401, 0x24C0, 0x2580, 0xE541, 0x2700, 0xE7C1, 0xE681, 0x2640,
    0x2200, 0xE2C1, 0xE381, 0x2340, 0xE101, 0x21C0, 0x2080, 0xE041,
    0xA001, 0x60C0, 0x6180, 0xA141, 0x6300, 0xA3C1, 0xA281, 0x6240,
    0x6600, 0xA6C1, 0xA781, 0x6740, 0xA501, 0x65C0, 0x6480, 0xA441,
    0x6C00, 0xACC1, 0xAD81, 0x6D40, 0xAF01, 0x6FC0, 0x6E80, 0xAE41,
    0xAA01, 0x6AC0, 0x6B80, 0xAB41, 0x6900, 0xA9C1, 0xA881, 0x6840,
    0x7800, 0xB8C1, 0xB981, 0x7940, 0xBB01, 0x7BC0, 0x7A80, 0xBA41,
    0xBE01, 0x7EC0, 0x7F80, 0xBF41, 0x7D00, 0xBDC1, 0xBC81, 0x7C40,
    0xB401, 0x74C0, 0x7580, 0xB541, 0x7700, 0xB7C1, 0xB681, 0x7640,
    0x7200, 0xB2C1, 0xB381, 0x7340, 0xB101, 0x71C0, 0x7080, 0xB041,
    0x5000, 0x90C1, 0x9181, 0x5140, 0x9301, 0x53C0, 0x5280, 0x9241,
    0x9601, 0x56C0, 0x5780, 0x9741, 0x5500, 0x95C1, 0x9481, 0x5440,
    0x9C01, 0x5CC0, 0x5D80, 0x9D41, 0x5F00, 0x9FC1, 0x9E81, 0x5E40,
    0x5A00, 0x9AC1, 0x9B81, 0x5B40, 0x9901, 0x59C0, 0x5880, 0x9841,
    0x8801, 0x48C0, 0x4980, 0x8941, 0x4B00, 0x8BC1, 0x8A81, 0x4A40,
    0x4E00, 0x8EC1, 0x8F81, 0x4F40, 0x8D01, 0x4DC0, 0x4C80, 0x8C41,
    0x4400, 0x84C1, 0x8581, 0x4540, 0x8701, 0x47C0, 0x4680, 0x8641,
    0x8201, 0x42C0, 0x4380, 0x8341, 0x4100, 0x81C1, 0x8081, 0x4040
};

/**
 * @brief  计算Modbus CRC16校验
 * @param  data: 数据指针
 * @param  len: 数据长度
 * @retval CRC16值
 */
 uint16_t Modbus_CRC16(uint8_t *data, uint16_t len) {
    uint16_t crc = 0xFFFF;
    for (uint16_t i = 0; i < len; i++) {
        crc = (crc >> 8) ^ crc16_table[(crc ^ data[i]) & 0xFF];
    }
    return crc;
}

uint16_t Modbus1_CRC16(uint8_t *ptr, uint16_t len)
{
  uint8_t i;
  uint16_t crc = ~0x00;
  
  if((ptr == NULL) || (len == 0xFFFF)) return crc;
  
  while(len--)
  {
    crc ^= *ptr++;
    for(i = 0; i < 8; i++)
    {
      if(crc & 0x01)
      {
        crc >>= 1;
        crc ^= 0xA001;
      }
      else
      {
        crc >>= 1;
      }
    }
  }
  return(crc);
}

/**
 * @brief  初始化Modbus从站
 * @param  slave: 从站结构体指针
 * @param  addr: 从站地址
 * @retval 无
 */
void ModbusSlave_Init(ModbusSlaveTypeDef *slave, uint8_t addr) {
    slave->address = addr;
    memset(slave->coils, 0, sizeof(slave->coils));
    memset(slave->discrete_inputs, 0, sizeof(slave->discrete_inputs));
    memset(slave->holding_regs, 0, sizeof(slave->holding_regs));
    memset(slave->input_regs, 0, sizeof(slave->input_regs));
}

/**
 * @brief  处理读取线圈请求 (0x01)
 * @param  slave: 从站结构体
 * @param  req: 请求数据
 * @param  req_len: 请求长度
 * @param  resp: 响应缓冲区
 * @retval 响应长度
 */
static uint8_t Process_ReadCoils(ModbusSlaveTypeDef *slave, uint8_t *req, uint8_t req_len, uint8_t *resp) {
    uint16_t start_addr = (req[2] << 8) | req[3];
    uint16_t quantity = (req[4] << 8) | req[5];
    uint8_t byte_count;
    
    // 检查参数合法性
    if (start_addr + quantity > COILS_SIZE || quantity <= 0 || quantity > COILS_SIZE) {
        resp[1] = MODBUS_FUNC_READ_COILS | MODBUS_FUNC_ERROR;
        resp[2] = MODBUS_ERR_ILLEGAL_DATA;
        return 3;
    }
    
    // 构建响应
    //resp[0] = slave->address;// 从站地址
    resp[1] = MODBUS_FUNC_READ_COILS;// 功能码
    byte_count = (quantity + 7) / 8; 
    resp[2] = byte_count;// 字节数
    
    // 线圈数据
    memset(&resp[3], 0, byte_count);
    for (uint16_t i = 0; i < quantity; i++) {
        uint16_t coil_idx = start_addr + i;
        //coil_idx / 8: 线圈所在字节数  coil_idx % 8: 线圈在字节的位位置   &操作判断线圈是否为1
        if (slave->coils[coil_idx / 8] & (1 << (coil_idx % 8))) {
          //为1则设置对应位写1，i是递增的，先判断的是低位，先写的也是低位
          resp[3 + (i / 8)] |= (1 << (i % 8));
        }
    }
    
    return 3 + byte_count;  // 地址+功能码+字节数+数据
}


/**
 * @brief  处理读取离散输入请求 (0x02)
 * @param  slave: 从站结构体
 * @param  req: 请求数据
 * @param  req_len: 请求长度
 * @param  resp: 响应缓冲区
 * @retval 响应长度
 */
static uint8_t Process_ReadDiscreteInputs(ModbusSlaveTypeDef *slave, uint8_t *req, uint8_t req_len, uint8_t *resp) {
    uint16_t start_addr = (req[2] << 8) | req[3];  // 起始地址（2字节）
    uint16_t quantity = (req[4] << 8) | req[5];    // 读取数量（2字节）
    uint8_t byte_count;
    
    // 参数合法性检查（离散输入与线圈地址空间独立，最大数量同线圈）
    if (start_addr + quantity > DISCRETE_INPUTS_SIZE || quantity == 0 || quantity > DISCRETE_INPUTS_SIZE) {
        resp[1] = MODBUS_FUNC_READ_DISCRETE | MODBUS_FUNC_ERROR;  // 错误功能码
        resp[2] = MODBUS_ERR_ILLEGAL_DATA;  // 非法数据地址/数量
        return 3;  // 错误响应长度：功能码(1) + 错误码(1)
    }
    
    // 构建正常响应
    resp[1] = MODBUS_FUNC_READ_DISCRETE;  // 功能码
    byte_count = (quantity + 7) / 8;  // 计算数据字节数（每字节存8个输入状态）
    resp[2] = byte_count;  // 字节数字段
    
    // 填充离散输入数据（与线圈逻辑相同，从离散输入缓冲区读取）
    memset(&resp[3], 0, byte_count);
    for (uint16_t i = 0; i < quantity; i++) {
        uint16_t input_idx = start_addr + i;
        // 离散输入状态存于 discrete_inputs 数组，按位提取
        if (slave->discrete_inputs[input_idx / 8] & (1 << (input_idx % 8))) {
            resp[3 + (i / 8)] |= (1 << (i % 8));  // 置位对应bit
        }
    }
    
    // 响应长度：功能码(1) + 字节数(1) + 数据(byte_count)
    return 3 + byte_count;
}

/**
 * @brief  处理读取保持寄存器请求 (0x03)
 * @param  slave: 从站结构体
 * @param  req: 请求数据
 * @param  req_len: 请求长度
 * @param  resp: 响应缓冲区
 * @retval 响应长度
 */
static uint8_t Process_ReadHoldingRegs(ModbusSlaveTypeDef *slave, uint8_t *req, uint8_t req_len, uint8_t *resp) {
    uint16_t start_addr = (req[2] << 8) | req[3];
    uint16_t quantity = (req[4] << 8) | req[5];
    
    // 检查参数合法性
    if (start_addr + quantity > HOLDING_REGS_SIZE || quantity == 0 || quantity > HOLDING_REGS_SIZE) {
        resp[1] = MODBUS_FUNC_READ_HOLDING_REGS | MODBUS_FUNC_ERROR;
        resp[2] = MODBUS_ERR_ILLEGAL_DATA;
        return 3;
    }
    
    // 构建响应
    resp[1] = MODBUS_FUNC_READ_HOLDING_REGS;
    resp[2] = quantity * 2;  // 字节数
    
    // 填充寄存器数据
    for (uint16_t i = 0; i < quantity; i++) {
        uint16_t reg_val = slave->holding_regs[start_addr + i];
        resp[3 + i * 2] = (reg_val >> 8) & 0xFF;    // 高字节
        resp[3 + i * 2 + 1] = reg_val & 0xFF;       // 低字节
    }
    
    return 3 + quantity * 2;  // 地址+功能码+字节数+数据
}


/**
 * @brief  处理读取输入寄存器请求 (0x04)
 * @param  slave: 从站结构体
 * @param  req: 请求数据
 * @param  req_len: 请求长度
 * @param  resp: 响应缓冲区
 * @retval 响应长度
 */
static uint8_t Process_ReadInputRegs(ModbusSlaveTypeDef *slave, uint8_t *req, uint8_t req_len, uint8_t *resp) {
    uint16_t start_addr = (req[2] << 8) | req[3];  // 起始地址（2字节）
    uint16_t quantity = (req[4] << 8) | req[5];    // 读取数量（2字节）
    
    // 参数合法性检查（输入寄存器与保持寄存器地址空间独立，最大数量为125）
    if (start_addr + quantity > INPUT_REGS_SIZE || quantity == 0 || quantity > INPUT_REGS_SIZE) {
        resp[1] = MODBUS_FUNC_READ_INPUT_REGS | MODBUS_FUNC_ERROR;  // 错误功能码
        resp[2] = MODBUS_ERR_ILLEGAL_DATA;  // 非法数据地址/数量
        return 3;  // 错误响应长度：功能码(1) + 错误码(1)
    }
    
    // 构建正常响应
    resp[1] = MODBUS_FUNC_READ_INPUT_REGS;  // 功能码
    resp[2] = quantity * 2;  // 字节数（每个寄存器2字节）
    
    // 填充输入寄存器数据（从 input_regs 缓冲区读取，大端模式）
    for (uint16_t i = 0; i < quantity; i++) {
        uint16_t reg_val = slave->input_regs[start_addr + i];
        resp[3 + i * 2] = (reg_val >> 8) & 0xFF;  // 高字节
        resp[3 + i * 2 + 1] = reg_val & 0xFF;     // 低字节
    }
    
    // 响应长度：功能码(1) + 字节数(1) + 数据(quantity*2)
    return 3 + quantity * 2;
}

/**
 * @brief  处理写入单个线圈请求 (0x05)
 * @param  slave: 从站结构体
 * @param  req: 请求数据
 * @param  req_len: 请求长度
 * @param  resp: 响应缓冲区
 * @retval 响应长度
 */
static uint8_t Process_WriteSingleCoil(ModbusSlaveTypeDef *slave, uint8_t *req, uint8_t req_len, uint8_t *resp) {
    uint16_t coil_addr = (req[2] << 8) | req[3];  // 线圈地址
    uint16_t coil_val = (req[4] << 8) | req[5];   // 线圈值（0x0000为关，0xFF00为开）
    
    // 检查参数合法性
    if (coil_addr >= COILS_SIZE) {
        resp[1] = MODBUS_FUNC_WRITE_SINGLE_COIL | MODBUS_FUNC_ERROR;
        resp[2] = MODBUS_ERR_ILLEGAL_DATA;
        return 3;
    }
    
    // 检查线圈值是否合法（只能是0x0000或0xFF00）
    if (coil_val != 0x0000 && coil_val != 0xFF00) {
        resp[1] = MODBUS_FUNC_WRITE_SINGLE_COIL | MODBUS_FUNC_ERROR;
        resp[2] = MODBUS_ERR_ILLEGAL_DATA;
        return 3;
    }
    
    // 写入线圈状态
    if (coil_val == 0xFF00) {
        // 置位：线圈地址对应的位设置为1
        slave->coils[coil_addr / 8] |= (1 << (coil_addr % 8));
    } else {
        // 清零：线圈地址对应的位设置为0
        slave->coils[coil_addr / 8] &= ~(1 << (coil_addr % 8));
    }
    
    // 响应：原样返回地址、功能码、线圈地址和值
    memcpy(&resp[1], &req[1], 5);  // 复制线圈地址（2字节）和值（2字节）
    return 6;  // 地址+功能码+线圈地址(2字节)+值(2字节)
}


/**
 * @brief  处理写入单个寄存器请求 (0x06)
 * @param  slave: 从站结构体
 * @param  req: 请求数据
 * @param  req_len: 请求长度
 * @param  resp: 响应缓冲区
 * @retval 响应长度
 */
static uint8_t Process_WriteSingleReg(ModbusSlaveTypeDef *slave, uint8_t *req, uint8_t req_len, uint8_t *resp) {
    uint16_t reg_addr = (req[2] << 8) | req[3];
    uint16_t reg_val = (req[4] << 8) | req[5];
    
    // 检查参数合法性
    if (reg_addr >= HOLDING_REGS_SIZE) {
        resp[1] = MODBUS_FUNC_WRITE_SINGLE_REG | MODBUS_FUNC_ERROR;
        resp[2] = MODBUS_ERR_ILLEGAL_DATA;
        return 3;
    }
    
    // 写入寄存器
    slave->holding_regs[reg_addr] = reg_val;
    
    // 响应：原样返回地址、功能码、寄存器地址和值
    memcpy(&resp[1], &req[1], 5);
    return 6;  // 地址+功能码+寄存器地址(2字节)+值(2字节)
}

/**
 * @brief  处理写入多个线圈请求 (0x0F)
 * @param  slave: 从站结构体
 * @param  req: 请求数据
 * @param  req_len: 请求长度
 * @param  resp: 响应缓冲区
 * @retval 响应长度
 */
static uint8_t Process_WriteMultipleCoils(ModbusSlaveTypeDef *slave, uint8_t *req, uint8_t req_len, uint8_t *resp) {
    uint16_t start_addr = (req[2] << 8) | req[3];
    uint16_t quantity = (req[4] << 8) | req[5];
    uint8_t byte_count = req[6];
    
    // 检查参数合法性
    if (start_addr + quantity > COILS_SIZE || quantity == 0 || quantity > 0x07B0 ||
        byte_count != (quantity + 7) / 8) {
        resp[1] = MODBUS_FUNC_WRITE_MULTIPLE_COILS | MODBUS_FUNC_ERROR;
        resp[2] = MODBUS_ERR_ILLEGAL_DATA;
        return 3;
    }
    
    // 写入线圈数据
    for (uint16_t i = 0; i < quantity; i++) {
        uint16_t coil_idx = start_addr + i;
        uint8_t bit_val = (req[7 + (i / 8)] >> (i % 8)) & 0x01;
        
        if (bit_val) {
            slave->coils[coil_idx / 8] |= (1 << (coil_idx % 8));  // 置位
        } else {
            slave->coils[coil_idx / 8] &= ~(1 << (coil_idx % 8)); // 清零
        }
    }
    
    // 响应：返回地址、功能码、起始地址和数量
    resp[1] = MODBUS_FUNC_WRITE_MULTIPLE_COILS;
    resp[2] = req[2];  // 起始地址高字节
    resp[3] = req[3];  // 起始地址低字节
    resp[4] = req[4];  // 数量高字节
    resp[5] = req[5];  // 数量低字节
    
    return 6;
}

/**
 * @brief  处理写入多个寄存器请求 (0x10)
 * @param  slave: 从站结构体
 * @param  req: 请求数据
 * @param  req_len: 请求长度
 * @param  resp: 响应缓冲区
 * @retval 响应长度
 */
static uint8_t Process_WriteMultipleRegs(ModbusSlaveTypeDef *slave, uint8_t *req, uint8_t req_len, uint8_t *resp) {
    uint16_t start_addr = (req[2] << 8) | req[3];
    uint16_t quantity = (req[4] << 8) | req[5];
    uint8_t byte_count = req[6];
    
    // 检查参数合法性
    if (start_addr + quantity > HOLDING_REGS_SIZE || quantity == 0 || quantity > 0x007B ||
        byte_count != quantity * 2) {
        resp[1] = MODBUS_FUNC_WRITE_MULTIPLE_REGS | MODBUS_FUNC_ERROR;
        resp[2] = MODBUS_ERR_ILLEGAL_DATA;
        return 3;
    }
    
    // 写入寄存器数据
    for (uint16_t i = 0; i < quantity; i++) {
        uint16_t reg_val = (req[7 + i * 2] << 8) | req[8 + i * 2];
        slave->holding_regs[start_addr + i] = reg_val;
    }
    
    // 响应：返回地址、功能码、起始地址和数量
    resp[1] = MODBUS_FUNC_WRITE_MULTIPLE_REGS;
    resp[2] = req[2];  // 起始地址高字节
    resp[3] = req[3];  // 起始地址低字节
    resp[4] = req[4];  // 数量高字节
    resp[5] = req[5];  // 数量低字节
    
    return 6;
}

/**
 * @brief  处理Modbus请求帧并生成响应
 * @param  channel: RS485通道号
 * @param  slave: 从站结构体
 * @param  frame: 接收到的帧数据
 * @param  len: 帧长度
 * @retval 无
 */
void ModbusSlave_ProcessFrame(uint8_t channel, ModbusSlaveTypeDef *slave, uint8_t *frame, uint16_t len) {
    uint8_t resp[256];
    uint8_t resp_len = 0;
    uint16_t crc_received, crc_calculated;
    
    // 检查帧长度和地址匹配
    if (len < 4 || frame[0] != slave->address) {
        printf("Invalid frame length or address\n");
        return;
    }
    
    // 检查CRC校验
    #if 1
    crc_received = (frame[len - 1] << 8) | frame[len - 2];
    crc_calculated = Modbus1_CRC16(frame, len - 2);

    if (crc_received != crc_calculated) {
        printf("CRC is fail,CRC1=%d,CRC2=%d\n",crc_received, crc_calculated);
        return;
    }
    #endif

    // 初始化响应缓冲区（从站地址）
    resp[0] = slave->address;
    //resp_len = 1;
    
    // 根据功能码处理
    switch (frame[1]) {
        case MODBUS_FUNC_READ_COILS:
            resp_len += Process_ReadCoils(slave, frame, len, &resp[0]);
            break;
        case MODBUS_FUNC_READ_DISCRETE:
            resp_len += Process_ReadDiscreteInputs(slave, frame, len, &resp[0]);
            break;            
        case MODBUS_FUNC_READ_HOLDING_REGS:
            resp_len += Process_ReadHoldingRegs(slave, frame, len, &resp[0]);
            break;
        case MODBUS_FUNC_READ_INPUT_REGS:
            resp_len += Process_ReadInputRegs(slave, frame, len, &resp[0]);
            break;
        case MODBUS_FUNC_WRITE_SINGLE_COIL:
            resp_len += Process_WriteSingleCoil(slave, frame, len, &resp[0]);
            break;
        case MODBUS_FUNC_WRITE_SINGLE_REG:
            resp_len += Process_WriteSingleReg(slave, frame, len, &resp[0]);
            break;  
        case MODBUS_FUNC_WRITE_MULTIPLE_COILS:
            resp_len += Process_WriteMultipleCoils(slave, frame, len, &resp[0]);
            break;
        case MODBUS_FUNC_WRITE_MULTIPLE_REGS:
            resp_len += Process_WriteMultipleRegs(slave, frame, len, &resp[0]);
            break;
            
        default:
            // 非法功能码
            resp[1] = frame[1] | MODBUS_FUNC_ERROR;
            resp[2] = MODBUS_ERR_ILLEGAL_FUNC;
            resp_len += 3;
            break;
    }
    
    // 添加CRC校验
    uint16_t crc = Modbus1_CRC16(resp, resp_len);
    resp[resp_len++] = crc & 0xFF;
    resp[resp_len++] = (crc >> 8) & 0xFF;
    
    
    // 发送响应（改为缓冲区发送路径）
    //RS485_PrepareTxData(channel, resp, resp_len);
    RS485_SendData(channel, resp, resp_len, 100);
    printf("RS485 channel 2 send data :");
    for(int i = 0; i < resp_len; i++)
    {
        printf("%02x ",resp[i]);
    }
    printf("\n");
}
    
