#include "stepper_motor.h"
#include "gpio.h"
#include "tim.h"
#include "usart.h"


/* 限位信号（由外部GPIO中断置位/清除） */
volatile uint8_t Ver_Limit_is_activate;
volatile uint8_t Hor_Limit_is_activate;

static volatile uint8_t step_tick = 0;         // 每10ms置位，由TIM6中断累加得到
static volatile uint8_t tim6_1ms_counter = 0;  // TIM6 1ms计数器
static volatile uint8_t tim6_running = 0;      // TIM6当前是否运行

/* 线圈引脚表 */
uint32_t hor_pins[]={ULN2_A_Pin,ULN2_B_Pin,ULN2_C_Pin,ULN2_D_Pin};
uint32_t ver_pins[]={ULN1_A_Pin,ULN1_B_Pin,ULN1_C_Pin,ULN1_D_Pin};

/* 八拍半步表 */
const uint8_t stepTable[8] = {
    0x1,  // A (0001)
    0x3,  // A+B (0011)
    0x2,  // B (0010)
    0x6,  // B+C (0110)
    0x4,  // C (0100)
    0xC,  // C+D (1100)
    0x8,  // D (1000)
    0x9   // D+A (1001)
};



/* 每个电机独立的连续运行状态 */
static volatile uint8_t v_active = 0;          // 垂直电机是否运行
static uint8_t v_direction = 1;                // 1:步序+1 0:步序-1
static uint8_t v_currentStep = 0xFF;           // 0~7，0xFF未初始化


static volatile uint8_t h_active = 0;          // 水平电机是否运行
static uint8_t h_direction = 1;                // 1:步序+1 0:步序-1
static uint8_t h_currentStep = 0xFF;           // 0~7，0xFF未初始化



// 方向锁定：在触发限位后，记住并阻止继续向该方向运行，直到限位释放
static int8_t ver_blocked_dir = -1;  // -1:无锁定；1:正转命令；0:反转命令
static int8_t hor_blocked_dir = -1;  // -1:无锁定；1:正转命令；0:反转命令



/* GPIO 输出封装 */
void StepMotor_Init(void)
{
    // 初始化限位状态 及 方向锁
    Ver_Limit_is_activate = HAL_GPIO_ReadPin(ver_limit_GPIO_Port, ver_limit_Pin) == GPIO_PIN_SET ? 0 : 1;
    Hor_Limit_is_activate = HAL_GPIO_ReadPin(Hor_Limit_GPIO_Port, Hor_Limit_Pin) == GPIO_PIN_SET ? 0 : 1;
    ver_blocked_dir = -1;
    hor_blocked_dir = -1;
}

void digitalWrite(uint16_t pin,uint8_t value)
{
    if(value)
    {
        HAL_GPIO_WritePin(GPIOD,pin,GPIO_PIN_SET);
    }
    else
    {
        HAL_GPIO_WritePin(GPIOD,pin,GPIO_PIN_RESET);
    }
}


/* 按命令驱动垂直电机（1:正转，0:反转，2:停止） */
void Ver_StepMotor_Process(uint8_t ver_direction) 
{
   
    static uint8_t last_cmd = 2; // 记忆上一次命令：1正转、0反转、2停止
    // 避免重复指令
    if (ver_direction == last_cmd ) {
        return; 
    }
    printf("only once\n");
    last_cmd = ver_direction;

    if (ver_direction == 2) {
        StepMotor_Stop(ver_pins);
        return;
    }

    // 1=>步序+1（正转），0=>步序-1（反转）
    if (ver_direction == 1) 
        StepMotor_Start(1, ver_pins);
    else    
        StepMotor_Start(0, ver_pins);    
}

/* 按命令驱动水平电机（1:正转，0:反转，2:停止） */
void Hor_StepMotor_Process(uint8_t hor_direction) 
{
    static uint8_t last_cmd = 2; // 记忆上一次命令：1正转、0反转、2停止
    // 避免重复指令
    if (hor_direction == last_cmd ) {
        return; 
    }
    //printf("only once\n");
    last_cmd = hor_direction;
    if (hor_direction == 2) {
        StepMotor_Stop(hor_pins);
        return;
    }

    // 1=>步序+1（正转），0=>步序-1（反转）
    if (hor_direction == 1) 
        StepMotor_Start(1, hor_pins);
    else 
        StepMotor_Start(0, hor_pins);
}

void StepMotor_Start(uint8_t direction, uint32_t* pins)
{
    if (pins == ver_pins) {
        v_direction = direction ? 1 : 0;
        if (v_currentStep == 0xFF) {
            v_currentStep = (v_direction ? 0 : 7);
        }
        v_active = 1;
        
    } else if (pins == hor_pins) {
        h_direction = direction ? 1 : 0;
        if (h_currentStep == 0xFF) {
            h_currentStep = (h_direction ? 0 : 7);
        }
        h_active = 1;
    }
    // 有任何一个电机活动则确保TIM6开启
    if (!tim6_running && (v_active || h_active)) {
        HAL_TIM_Base_Start_IT(&htim6);
        tim6_running = 1;
        printf("TIM 6 Start\n");
        //printf("v_direction = %d, h_direction = %d\n", v_direction, h_direction);
        //printf("v_currentStep = %d, h_currentStep = %d\n", v_currentStep, h_currentStep);
        //printf("v_active = %d, h_active = %d\n", v_active, h_active);
    }
}

/* 停止指定电机（不影响另一电机） */
void StepMotor_Stop(uint32_t* pins) 
{
    if (pins == ver_pins) {
        HAL_GPIO_WritePin(GPIOD, ver_pins[0] | ver_pins[1] | ver_pins[2] | ver_pins[3], GPIO_PIN_RESET);
        //printf("ver_StepMotor_Stop\n");
        v_active = 0;
    } else if (pins == hor_pins) {
        HAL_GPIO_WritePin(GPIOD, hor_pins[0] | hor_pins[1] | hor_pins[2] | hor_pins[3], GPIO_PIN_RESET);
        h_active = 0;
        //printf("hor_StepMotor_Stop\n");
    }
}

/* TIM6节拍：并行推进两个电机，处理限位方向锁 */
// 主循环服务：在主循环中周期性调用，处理两个电机的步进与限位逻辑


void StepMotor_Service(void)
{
    if (step_tick == 0)
        return;    // 没有新的节拍
    step_tick = 0; // 重置节拍标志
    
    // 垂直电机一步处理  按可运行与不可运行状态处理
    if (v_active)
    {
        for (uint8_t j = 0; j < 4; j++)
        {
            digitalWrite(ver_pins[j], (stepTable[v_currentStep] >> j) & 0x01);
        }
        v_currentStep = (uint8_t)((int8_t)v_currentStep + (v_direction ? 1 : -1));
        v_currentStep = (v_currentStep + 8) % 8;
    }

    // 水平电机一步处理
    if (h_active)
    {
        for (uint8_t j = 0; j < 4; j++)
        {
            digitalWrite(hor_pins[j], (stepTable[h_currentStep] >> j) & 0x01);
        }
        h_currentStep = (uint8_t)((int8_t)h_currentStep + (h_direction ? 1 : -1));
        h_currentStep = (h_currentStep + 8) % 8;
    }

    // 若两个电机均已不活动，则停止定时器节拍
    if (!v_active && !h_active && tim6_running)
    {
        printf("TIM 6 Stop\n");
        HAL_TIM_Base_Stop_IT(&htim6);
        tim6_running = 0;
    }
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM6) {
    tim6_1ms_counter++;
    if (tim6_1ms_counter >= 20) {
      tim6_1ms_counter = 0;
      step_tick = 1;
    }
  }
}

