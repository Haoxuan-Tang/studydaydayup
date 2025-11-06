/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "dma.h"
#include "i2c.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "light.h"
#include "rs485.h"
#include "stepper_motor.h"
#include "modbus_slave.h"
#include "I2C_master.h"
#include <string.h>
#include "pelco_d.h"
#include "RS485_1.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
// 定义Modbus从站结构体
ModbusSlaveTypeDef modbus_slave;
#define modbus_slave_address 0x01 // 从站地址
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
void Modbus_Recieve_Execute(void);
static void rs485_init(void);
static void ProcessRS485Data(uint8_t channel);
uint8_t  GetOneCoilVal(uint16_t wCoilAddr);

static void main_init(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

//对应从机I2c功能码
uint8_t motor_start = 0x01;
uint8_t heater_on = 0x02;
uint8_t heater_off = 0x03;

uint8_t i2c_found_devices[128];
uint8_t found_count = 0;

// I2C轮询相关变量
static uint32_t last_i2c_poll_time = 0;
#define I2C_POLL_INTERVAL_MS 6000  // 每60秒轮询一次从机，单位毫秒


/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_I2C1_Init();
  MX_USART2_UART_Init();
  MX_USART1_UART_Init();
  MX_USART3_UART_Init();
  MX_TIM5_Init();
  MX_UART4_Init();
  MX_TIM6_Init();
  /* USER CODE BEGIN 2 */
  printf("modbus slave start\n");
  main_init();

  uint32_t currentTime = 0;
  uint32_t lastTime = 0;
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {


    //RS4851_PollAndPrint();
    //ProcessRS485Data(2);  // 处理485_3接收完成的帧
    ProcessRS4851Data();  // 处理485_2接收完成的帧

    Modbus_Recieve_Execute();
    
    // I2C/灯光自动轮询处理（每6s），内部会在自动模式下触发查询并基于回包切换日夜
    //IR_LED_Process();
    // 步进电机中断计数处理
    StepMotor_Service();

    //程序卡死测试
#if 0
      currentTime = HAL_GetTick();
    if(currentTime - lastTime >= 3000)
    {
      lastTime = currentTime;
      printf("i am ok\n");
    }
    
#endif
    
   

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 240;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_3) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
void ProcessRS485Data(uint8_t channel)
{
    if (rs485_channels[channel].rx_frame_complete) {
        //打印收到的数据
        printf("ProcessData: Received %d bytes on channel %d: ", 
               rs485_channels[channel].rx_len, channel);
        for (int i = 0; i < rs485_channels[channel].rx_len; i++) {
            printf("%02X ", rs485_channels[channel].rx_buffer[i]);
        }
        printf("\r\n");
        // 处理接收到的数据  
        ModbusSlave_ProcessFrame(channel,&modbus_slave, rs485_channels[channel].rx_buffer, rs485_channels[channel].rx_len);

        // 重置接收状态，准备下一次接收
        rs485_channels[channel].rx_frame_complete = 0; // 清除接收完成标志
        RS485_Receive(channel);
        printf("Restarted receive on channel %d\r\n", channel);
    }
}

void rs485_init(void)
{
  RS485_InitChannel(0, &huart1,RS485_CH0_DIR_PORT, RS485_CH0_DIR_PIN);
  RS485_InitChannel(1, &huart2,RS485_CH1_DIR_PORT, RS485_CH1_DIR_PIN);
  RS485_InitChannel(2, &huart3,RS485_CH2_DIR_PORT, RS485_CH2_DIR_PIN);
}


extern uint8_t manualBrightness;
extern uint8_t i2c_recv_ok;
extern DayNightMode_t currentMode;
extern volatile I2C_HOST_StateTypeDef i2c_host_state;
extern ControlMode_t controlMode;
void Modbus_Recieve_Execute()
{
  HAL_StatusTypeDef status;
  
  //雨刷处理
  if(modbus_slave.holding_regs[MODBUS_ADDR_WIPER_MOTOR] == 1)
  {
      status = I2C_Host_Transmit_IT(&motor_start , 1);
      if (status != HAL_OK) {
        printf("WIPER TX Error: %d. I2C State: 0x%02x\r\n", status, hi2c1.State);
      }else {
        printf("wiper motor send ok\n");
      }
  }
  modbus_slave.holding_regs[MODBUS_ADDR_WIPER_MOTOR] = 0;

  //加热器处理
  if(modbus_slave.holding_regs[MODBUS_ADDR_HEATER] == 1)
  {
    status = I2C_Host_Transmit_IT(&heater_on ,1);
    if (status != HAL_OK) {
      printf("Heater ON TX Error: %d. I2C State: 0x%02x\r\n", status, hi2c1.State);
    }else {
        printf("heater on send ok\n");
    }
  }else if(modbus_slave.holding_regs[MODBUS_ADDR_HEATER] == 0)
  {
    status = I2C_Host_Transmit_IT(&heater_off ,1);
    if (status != HAL_OK) {
      printf("Heater OFF TX Error: %d. I2C State: 0x%02x\r\n", status, hi2c1.State);
    }else {
        printf("heater off send ok\n");
    }
  }
  modbus_slave.holding_regs[MODBUS_ADDR_HEATER] = -1;

  //灯光处理
  // 手动模式
  if (modbus_slave.holding_regs[MODBUS_ADDR_LIGHT_MODE] == 1)
  {
    if (IR_LED_GetControlMode() != CONTROL_MANUAL)
    {
      printf("manual mode\n");
      IR_LED_SetControlMode(CONTROL_MANUAL);
      
    }
    //获取用户设置的占空比
    uint8_t duty = (uint8_t)modbus_slave.holding_regs[MODBUS_ADDR_LIGHT_Brightness];
    // 仅当占空比发生变化时才应用，避免每次循环重复设置
    if (duty != IR_LED_GetBrightness())
    {
      duty = duty > 100 ? 100 : duty;
      duty = duty < 0 ? 0 : duty;
      manualBrightness = duty;
      // 亮度变化后应用设置（自动模式与手动模式均会即时生效）
      ApplyCurrentSettings();
    }
    
  }
  // 自动模式
  else if (modbus_slave.holding_regs[MODBUS_ADDR_LIGHT_MODE] == 0)
  {
    if (IR_LED_GetControlMode() != CONTROL_AUTO)
    {
      printf("auto mode\n");
      IR_LED_SetControlMode(CONTROL_AUTO);
    }
    // I2C 回包处理交由 IR_LED_Process 完成
  }

  //水平步进电机处理
  if (pelco_flag_right)
    Hor_StepMotor_Process(1);
  if (pelco_flag_left)
    Hor_StepMotor_Process(0);
  // 垂直步进电机处理
  if (pelco_flag_up)
    Ver_StepMotor_Process(1);
  if (pelco_flag_down)
    Ver_StepMotor_Process(0);
  if (pelco_flag_stop)
  {
    Hor_StepMotor_Process(2);
    Ver_StepMotor_Process(2);
  }
}

//读取单个线圈（Coil）状态 
uint8_t  GetOneCoilVal(uint16_t wCoilAddr)
{
  if(wCoilAddr >= 0 && wCoilAddr < 16)
  {
    uint8_t uVal;//线圈所在行的值
    uVal =  modbus_slave.coils[(wCoilAddr) / 8 ];//(当前地址-线圈起始地址)/8，线圈所在的字节数
    return (uVal & ( 1 << ((wCoilAddr) % 8 ))) ? 0x01 : 0x00;
  }
  return -1;
}


//汇总初始化函数
static void main_init(void)
{
  //modbus初始化
  ModbusSlave_Init(&modbus_slave, modbus_slave_address);
  modbus_slave.holding_regs[MODBUS_ADDR_HOR_MOTOR] = 0x02;
  modbus_slave.holding_regs[MODBUS_ADDR_VER_MOTOR] = 0x02;
  modbus_slave.holding_regs[MODBUS_ADDR_HEATER] = 0x02;
  
  //RS485初始化
  //RS485_InitChannel(2, &huart3, RS485_CH2_DIR_PORT, RS485_CH2_DIR_PIN);
  RS4851_Init();
  
  //I2C初始化
  I2C_Host_Init();

  //红外LED初始化
  IR_LED_Init();
  modbus_slave.holding_regs[MODBUS_ADDR_LIGHT_Brightness] = manualBrightness;

  //电机初始化
  StepMotor_Init();

}

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
