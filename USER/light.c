#include "light.h"
#include "gpio.h"
#include "tim.h"
#include "I2C_master.h"
#include "usart.h"


// 配置：轮询周期（毫秒）
#ifndef IR_I2C_POLL_INTERVAL_MS
#define IR_I2C_POLL_INTERVAL_MS 60000u
#endif

DayNightMode_t currentMode = MODE_DAY;      // 当前模式

ControlMode_t controlMode = CONTROL_AUTO;   // 控制模式（自动/手动）
uint8_t manualBrightness = 50;              // 手动设置的亮度百分比(0-100)，同时用于自动模式

// 内部状态
uint32_t last_poll_tick = 0;         // 上次轮询时间戳

/**
  * @brief  红外LED初始化
  * @retval 无
  */
void IR_LED_Init(void)
{
    // 启动定时器5的PWM输出
    HAL_TIM_PWM_Start(&htim5, TIM_CHANNEL_1);  // 第一组红外灯
    HAL_TIM_PWM_Start(&htim5, TIM_CHANNEL_2);  // 第二组红外灯

   
    // 应用一次默认配置
    ApplyCurrentSettings();
}

/**
  * @brief  从I2C接收数据更新模式
  * @param  newMode: 新的模式 (MODE_DAY 或 MODE_NIGHT)
  * @retval 无
  */
void IR_LED_UpdateFromI2C(DayNightMode_t newMode)
{
    // 如果在手动模式下，忽略I2C指令
    if (controlMode == CONTROL_MANUAL) {
        return;
    }
    // 直接设置新模式
    IR_LED_SetMode(newMode);
}

/**
  * @brief  设置白天/黑夜模式
  * @param  mode: 模式 (MODE_DAY 或 MODE_NIGHT)
  * @retval 无
  */
void IR_LED_SetMode(DayNightMode_t mode)
{
    if (currentMode == mode) 
    {
        return;  // 模式未变化，无需更新
    }
    //printf("jin lai le\n");
    currentMode = mode;
    ApplyCurrentSettings();
}

/**
  * @brief  设置PWM占空比
  * @param  duty1: 通道1占空比 (0-PWM_MAX_DUTY)
  * @param  duty2: 通道2占空比 (0-PWM_MAX_DUTY)
  * @retval 无
  */
void IR_LED_SetDutyCycle(uint32_t duty1, uint32_t duty2)
{
    // 限制占空比在有效范围内
    if (duty1 > PWM_MAX_DUTY) duty1 = PWM_MAX_DUTY;
    if (duty2 > PWM_MAX_DUTY) duty2 = PWM_MAX_DUTY;
    __HAL_TIM_SET_COMPARE(&htim5, TIM_CHANNEL_1, duty1);
    __HAL_TIM_SET_COMPARE(&htim5, TIM_CHANNEL_2, duty2);
}

/**
  * @brief  设置控制模式,并根据参数设置占空比
  * @param  mode: 控制模式 (CONTROL_AUTO 或 CONTROL_MANUAL)
  * @retval 无
  */
void IR_LED_SetControlMode(ControlMode_t mode)
{
    if (controlMode == mode) {
        return; // 模式未变化
    }
    controlMode = mode;
    // 切换模式时应用当前设置；手动模式将直接应用手动占空比一次
    ApplyCurrentSettings();
}

/**
  * @brief  获取当前控制模式
  * @retval 当前控制模式
  */
ControlMode_t IR_LED_GetControlMode(void)
{
    return controlMode;
}


/**
  * @brief  设置亮度（同时影响自动模式和手动模式）
  * @param  brightness: 亮度百分比 (0-100)
  * @retval 无
  */
void IR_LED_SetBrightness(uint8_t brightness)
{
   
}

uint8_t IR_LED_GetBrightness(void)
{
    return manualBrightness;
}

/* Private functions ---------------------------------------------------------*/

/**
  * @brief  白天黑夜及手动占空比设置 处理逻辑
  * @retval 无
  */
void ApplyCurrentSettings(void)
{
    if (controlMode == CONTROL_AUTO) {
        // 自动模式：根据白天/黑夜模式和手动设置的亮度控制
        switch (currentMode)
        {
            case MODE_DAY:
                // 白天模式：关闭红外灯
                //printf(" DAY jin lai le \n");
                IR_LED_SetDutyCycle(PWM_DAY_DUTY, PWM_DAY_DUTY);
                break;
            case MODE_NIGHT:
                // 夜晚模式：使用手动设置的亮度
                //printf(" NIGHT jin lai le \n");
                IR_LED_SetDutyCycle(manualBrightness, manualBrightness);
                break;
            default:
                break;
        }
    } else {
        // 手动模式：直接应用设置的亮度占空比
        printf(" manual set duty \n");
        IR_LED_SetDutyCycle(manualBrightness, manualBrightness);
    }
}

/**
  * @brief  周期处理任务：
  * 自动模式下：每 6s 发送 I2C 查询并在接收完成后依据数据切换日夜模式；
  * 手动模式下：不查询 I2C，仅根据手动亮度输出。
  */
void IR_LED_Process(void)
{
    uint32_t now = HAL_GetTick();

    if (controlMode == CONTROL_AUTO) {
        // 定期轮询 I2C 从机
        if ((now - last_poll_tick) >= IR_I2C_POLL_INTERVAL_MS) {
            if (I2C_Host_PollSlaveData() == HAL_OK) {
                // 发起成功，等待回调置位 i2c_recv_ok
            }
            last_poll_tick = now;
        }

        // 如果收到了从机响应，根据收到的值切换模式
        if (i2c_recv_ok == 1) {
            i2c_recv_ok = 0;
            printf("i2c_rxbuf: 0x%02x\n", i2c_rxbuf);
            DayNightMode_t newMode = (i2c_rxbuf == 0x05) ? MODE_NIGHT : MODE_DAY;
            IR_LED_UpdateFromI2C(newMode);
        }
    } 
}
