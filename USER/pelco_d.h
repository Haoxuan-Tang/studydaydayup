#ifndef __PELCO_D_H__
#define __PELCO_D_H__

#include <stdint.h>
#include <stddef.h>

// Pelco-D 常量与命令位（仅用到同步位与第二命令位）
#define PELCO_D_SYNC         0xFFu
#define PELCO_D_CMD2_RIGHT   0x02u
#define PELCO_D_CMD2_LEFT    0x04u
#define PELCO_D_CMD2_UP      0x08u
#define PELCO_D_CMD2_DOWN    0x10u

// 五个操作标志（外部轮询这些标志并执行实际电机动作）
extern volatile uint8_t pelco_flag_right;
extern volatile uint8_t pelco_flag_left;
extern volatile uint8_t pelco_flag_up;
extern volatile uint8_t pelco_flag_down;
extern volatile uint8_t pelco_flag_stop;

// 处理一帧Pelco-D数据（长度必须为7）
// 返回1表示解析成功并设置了对应标志；返回0表示失败（同步或校验错误，或不支持的命令位）
int PelcoD_ProcessFrame(const uint8_t *buf, size_t len);

// 清除全部标志
void PelcoD_ClearFlags(void);

#endif