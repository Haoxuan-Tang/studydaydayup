#include "pelco_d.h"
#include "usart.h"

// 五个操作标志（外部轮询并执行实际动作）
volatile uint8_t pelco_flag_right = 0;
volatile uint8_t pelco_flag_left  = 0;
volatile uint8_t pelco_flag_up    = 0;
volatile uint8_t pelco_flag_down  = 0;
volatile uint8_t pelco_flag_stop  = 0;

static uint8_t pelco_checksum(uint8_t address, uint8_t cmd1, uint8_t cmd2, uint8_t data1, uint8_t data2)
{
    return (uint8_t)(address + cmd1 + cmd2 + data1 + data2);
}

void PelcoD_ClearFlags(void)
{
    pelco_flag_right = 0;
    pelco_flag_left  = 0;
    pelco_flag_up    = 0;
    pelco_flag_down  = 0;
    pelco_flag_stop  = 0;
}

int PelcoD_ProcessFrame(const uint8_t *buf, size_t len)
{
    //此函数执行了，其参数必然是FF开头的7字节帧
    
    uint8_t address = buf[1];
    uint8_t cmd1    = buf[2];
    uint8_t cmd2    = buf[3];
    uint8_t data1   = buf[4];
    uint8_t data2   = buf[5];
    uint8_t cks     = buf[6];

    // 判断校验是否一致
    if (pelco_checksum(address, cmd1, cmd2, data1, data2) != cks) {
        printf("Pelco-D checksum error\r\n");
        return 0;
    }

    // 清除全部标志
    PelcoD_ClearFlags();

    // 根据第二命令位设置对应标志（题目给出的5种）
    if (cmd2 == PELCO_D_CMD2_RIGHT) {
        pelco_flag_right = 1;
        return 1;
    } else if (cmd2 == PELCO_D_CMD2_LEFT) {
        pelco_flag_left = 1;
        return 1;
    } else if (cmd2 == PELCO_D_CMD2_UP) {
        pelco_flag_up = 1;
        return 1;
    } else if (cmd2 == PELCO_D_CMD2_DOWN) {
        pelco_flag_down = 1;
        return 1;
    } else if (cmd2 == 0x00u) {
        pelco_flag_stop = 1;
        return 1;
    }

    // 其他未支持的命令值，返回失败
    return 0;
}
