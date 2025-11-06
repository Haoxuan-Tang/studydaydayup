#ifndef __LIGHT_H
#define __LIGHT_H

#include "stm32f2xx_hal.h"
#include "main.h"
#include "tim.h"
#include <stdbool.h>
#include "stdint.h"




typedef enum {
    MODE_DAY = 0,
    MODE_NIGHT = 1,
} DayNightMode_t;

typedef enum {
    CONTROL_AUTO = 0,  // 自动模式
    CONTROL_MANUAL = 1 // 手动模式
} ControlMode_t;

/* Exported constants --------------------------------------------------------*/
#define PWM_MAX_DUTY  100 // 最大占空比对应值
#define PWM_DAY_DUTY  0     // 白天占空比（关闭）
#define PWM_NIGHT_DUTY 50  // 夜晚占空比（50%）


/* Exported macro ------------------------------------------------------------*/

/* 自动控制处理*/
void IR_LED_Init(void);
void IR_LED_UpdateFromI2C(DayNightMode_t newMode);
void IR_LED_SetMode(DayNightMode_t mode);
void IR_LED_SetDutyCycle(uint32_t duty1, uint32_t duty2);
void ApplyCurrentSettings(void);

// 新增：周期处理任务（每次主循环调用一次）
void IR_LED_Process(void);


// 手动控制函数
void IR_LED_SetControlMode(ControlMode_t mode);
ControlMode_t IR_LED_GetControlMode(void);
void IR_LED_SetBrightness(uint8_t brightness);
uint8_t IR_LED_GetBrightness(void);


/* External variables --------------------------------------------------------*/
extern TIM_HandleTypeDef htim5;




#endif // __LIGHT_H
