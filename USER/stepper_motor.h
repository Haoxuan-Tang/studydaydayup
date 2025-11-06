#ifndef __STEPPER_MOTOR_H
#define __STEPPER_MOTOR_H 

#include "stm32f2xx_hal.h"

/* 速度（步间延时，毫秒）保持固定值，若需调整可改写这个常量 */
#define STEP_DELAY 10


extern uint32_t ver_pins[];
extern uint32_t hor_pins[];
extern const uint8_t stepTable[8];
extern volatile uint8_t Hor_Limit_is_activate;
extern volatile uint8_t Ver_Limit_is_activate;


void StepMotor_Init(void);
void digitalWrite(uint16_t pin,uint8_t value);
void Ver_StepMotor_Process(uint8_t ver_direction);
void Hor_StepMotor_Process(uint8_t hor_direction);
void StepMotor_Stop(uint32_t* pins);

// 用于处理步进与限位逻辑（由 TIM6 中断仅产生节拍标志）
void StepMotor_Service(void);
void StepMotor_Start(uint8_t direction, uint32_t* pins);

#endif
