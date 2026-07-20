/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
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

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdbool.h>
#include <string.h>
#include <stdio.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

  typedef enum
  {
	  access_idle,
	  access_granted,
	  access_denied
  }AccessState;

  typedef struct
  {
  	AccessState access_state;
  	bool car_detected;
  	uint32_t sr04_distance;
  	uint32_t edge_difference;
  }ParkingGate;

  typedef struct
  {
	  uint8_t cars_inside;
	  uint8_t max_capacity;
  }ParkingLot;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;

TIM_HandleTypeDef htim1;
TIM_HandleTypeDef htim2;

UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */

uint32_t entr_first_capture = 0;
uint32_t entr_second_capture = 0;
uint32_t exit_first_capture = 0;
uint32_t exit_second_capture = 0;
uint32_t frequency = 0;
uint8_t is_entr_first_cap = 1;
uint8_t is_exit_first_cap = 1;



char rfid_code[] = "1234";
char user_rfid[8];
char scan_prompt[] = "Enter RFID\r\n";
char access_granted_msg[] = "Access Granted\r\n";
char access_denied_msg[] = "Access Denied\r\n";
char entr_dtc_msg[] = "Car detected at entrance\r\n";
char exit_dtc_msg[] = "Car detected at exit\r\n";
char car_entered_msg[] = "A car has entered the lot\r\n";
char car_exited_msg[] = "A car has exited the lot\r\n";
char lot_full_msg[] = "The parking lot is at capacity\r\n";
char sr04_trig_msg[] = "Trigger sent\r\n";
char distance_msg[40];
char i2c_ready_msg[40];




ParkingGate entrance_gate = {
		.access_state = access_idle,
		.car_detected = false,
		.sr04_distance = 0,
		.edge_difference = 0

};

ParkingGate exit_gate = {
		.access_state = access_idle,
		.car_detected = false,
		.sr04_distance = 0,
		.edge_difference = 0
};
ParkingLot parking_lot = {
		.cars_inside = 0,
		.max_capacity = 5
};

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_TIM2_Init(void);
static void MX_TIM1_Init(void);
static void MX_I2C1_Init(void);
/* USER CODE BEGIN PFP */
void get_credentials(void);
void set_access(void);
void update_output(void);
void detect_car(ParkingGate* gate);
void move_gate(TIM_HandleTypeDef* htim);
void update_occupancy(void);
void delay_us(uint16_t us);
void hc_sr04_trigger(GPIO_TypeDef* gpio_port, uint16_t gpio_pin);
void get_distance(ParkingGate* gate);
void scan_i2c_addr(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */


void get_credentials(void)
{
	HAL_UART_Transmit(&huart2, (uint8_t*)&scan_prompt, strlen(scan_prompt), HAL_MAX_DELAY);
	for(uint8_t i = 0;i < 8; i++ )
		{
			HAL_UART_Receive(&huart2,(uint8_t*)&user_rfid[i], 1, HAL_MAX_DELAY);
			if(user_rfid[i] == '\r')
			{
				user_rfid[i] = '\0';
				break;
			}
		}
}

void set_access(void)
{

	get_credentials();

	if(parking_lot.cars_inside >= parking_lot.max_capacity)
	{
		HAL_UART_Transmit(&huart2,(uint8_t*)lot_full_msg, strlen(lot_full_msg), HAL_MAX_DELAY);
		HAL_UART_Transmit(&huart2, (uint8_t*)&access_denied_msg, strlen(access_denied_msg), HAL_MAX_DELAY);
		entrance_gate.access_state = access_denied;
		return;
	}
	if(strcmp(user_rfid, rfid_code) == 0)
	{
		 entrance_gate.access_state = access_granted;
		 HAL_UART_Transmit(&huart2, (uint8_t*)&access_granted_msg, strlen(access_granted_msg), HAL_MAX_DELAY);

		 //turn on green led here

	}
	else
	{
		 entrance_gate.access_state = access_denied;
		 HAL_UART_Transmit(&huart2, (uint8_t*)&access_denied_msg, strlen(access_denied_msg), HAL_MAX_DELAY);
	 //turn on red led here
	}
}


void detect_car(ParkingGate* gate)
{
	uint8_t close_count = 0;

	for(int i = 0; i < 5; i++)
	{
		get_distance(gate);
		if(gate->sr04_distance < 15)
		{
			close_count++;
		}
	}
	if(close_count >= 3)
	{
	gate->car_detected = true;
		//HAL_UART_Transmit(&huart2, (uint8_t*)car_dtc_msg, strlen(car_dtc_msg), HAL_MAX_DELAY);
	}else
	{
	gate->car_detected = false;
	}



}



void update_occupancy(void)
{
	if(entrance_gate.access_state == access_granted)
	{
		if(parking_lot.cars_inside < parking_lot.max_capacity)
		{
		parking_lot.cars_inside++;
		HAL_UART_Transmit(&huart2,(uint8_t*)car_entered_msg, strlen(car_entered_msg), HAL_MAX_DELAY);
		}
	}

	if(exit_gate.access_state == access_granted)
	{
		if(parking_lot.cars_inside > 0)
		{
		parking_lot.cars_inside--;
		HAL_UART_Transmit(&huart2,(uint8_t*)car_exited_msg, strlen(car_exited_msg), HAL_MAX_DELAY);
		}
	}
}



void delay_us(uint16_t us)
{
	__HAL_TIM_SET_COUNTER(&htim2, 0);
	while(__HAL_TIM_GET_COUNTER(&htim2) < us);
}

void hc_sr04_trigger(GPIO_TypeDef* gpio_port, uint16_t gpio_pin)
{
	HAL_GPIO_WritePin(gpio_port, gpio_pin, GPIO_PIN_RESET);
	delay_us(2);
	HAL_GPIO_WritePin(gpio_port, gpio_pin, GPIO_PIN_SET);
	delay_us(10);
	HAL_GPIO_WritePin(gpio_port, gpio_pin, GPIO_PIN_RESET);
	//HAL_UART_Transmit(&huart2,(uint8_t*)sr04_trig_msg, strlen(sr04_trig_msg), HAL_MAX_DELAY);
	HAL_Delay(60);

}

void get_distance(ParkingGate* gate)
{
	gate->sr04_distance = gate->edge_difference / 58;
	snprintf(distance_msg, sizeof(distance_msg), "Distance: %lu cm\r\n", entrance_gate.sr04_distance);
	//HAL_UART_Transmit(&huart2, (uint8_t*)distance_msg, strlen(distance_msg), HAL_MAX_DELAY);
}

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
  MX_USART2_UART_Init();
  MX_TIM2_Init();
  MX_TIM1_Init();
  MX_I2C1_Init();
  /* USER CODE BEGIN 2 */
HAL_TIM_Base_Start(&htim2);
HAL_TIM_IC_Start_IT(&htim2, TIM_CHANNEL_1);
HAL_TIM_IC_Start_IT(&htim2, TIM_CHANNEL_2);
HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_2);

void scan_i2c_addr(void)
{
	HAL_StatusTypeDef status;


	for(uint16_t devaddr = 0x20 ; devaddr <= 0x27; devaddr++)
	{
		status = HAL_I2C_IsDeviceReady(&hi2c1, (devaddr << 1), 3,HAL_MAX_DELAY);
			if(status == HAL_OK)
			{
				snprintf(i2c_ready_msg,40, "Ack at: 0x%02X\r\n", devaddr );
				HAL_UART_Transmit(&huart2, (uint8_t*)i2c_ready_msg, strlen(i2c_ready_msg), HAL_MAX_DELAY);
				break;
			}
		}
}


void move_gate(TIM_HandleTypeDef* htim,uint32_t channel, uint32_t ccr_value)
{
	__HAL_TIM_SET_COMPARE(htim,channel,ccr_value);
}




  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {

	  scan_i2c_addr();
	  entrance_gate.access_state = access_idle;
	  exit_gate.access_state = access_idle;
	  hc_sr04_trigger(ENTR_SR04_TRIG_GPIO_Port, ENTR_SR04_TRIG_Pin);
	  hc_sr04_trigger(EXIT_SR04_TRIG_GPIO_Port, EXIT_SR04_TRIG_Pin);
	  detect_car(&entrance_gate);
	  detect_car(&exit_gate);

		  if(entrance_gate.car_detected == true)
		  {
		  HAL_UART_Transmit(&huart2, (uint8_t*)entr_dtc_msg, strlen(entr_dtc_msg), HAL_MAX_DELAY);
		  set_access();
			  if(entrance_gate.access_state == access_granted)
			  {
			  move_gate(&htim1,TIM_CHANNEL_1, 2000);
			  HAL_Delay(3000);
			  move_gate(&htim1,TIM_CHANNEL_1, 1500);
			  }
		  //update_outputs();
		  update_occupancy();
		  }

		  if(exit_gate.car_detected == true)
		  {

			  HAL_UART_Transmit(&huart2, (uint8_t*)exit_dtc_msg, strlen(exit_dtc_msg), HAL_MAX_DELAY);
			  HAL_Delay(1500);
			  exit_gate.access_state = access_granted;
			  move_gate(&htim1, TIM_CHANNEL_2, 2000);
			  HAL_Delay(3000);
			  move_gate(&htim1, TIM_CHANNEL_2, 1500);
			  update_occupancy();
		  }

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

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 16;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;
  RCC_OscInitStruct.PLL.PLLQ = 2;
  RCC_OscInitStruct.PLL.PLLR = 2;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief TIM1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM1_Init(void)
{

  /* USER CODE BEGIN TIM1_Init 0 */

  /* USER CODE END TIM1_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};
  TIM_BreakDeadTimeConfigTypeDef sBreakDeadTimeConfig = {0};

  /* USER CODE BEGIN TIM1_Init 1 */

  /* USER CODE END TIM1_Init 1 */
  htim1.Instance = TIM1;
  htim1.Init.Prescaler = 83;
  htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim1.Init.Period = 19999;
  htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim1.Init.RepetitionCounter = 0;
  htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim1) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim1, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim1) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim1, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 1500;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCNPolarity = TIM_OCNPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  sConfigOC.OCIdleState = TIM_OCIDLESTATE_RESET;
  sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;
  if (HAL_TIM_PWM_ConfigChannel(&htim1, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.Pulse = 0;
  if (HAL_TIM_PWM_ConfigChannel(&htim1, &sConfigOC, TIM_CHANNEL_2) != HAL_OK)
  {
    Error_Handler();
  }
  sBreakDeadTimeConfig.OffStateRunMode = TIM_OSSR_DISABLE;
  sBreakDeadTimeConfig.OffStateIDLEMode = TIM_OSSI_DISABLE;
  sBreakDeadTimeConfig.LockLevel = TIM_LOCKLEVEL_OFF;
  sBreakDeadTimeConfig.DeadTime = 0;
  sBreakDeadTimeConfig.BreakState = TIM_BREAK_DISABLE;
  sBreakDeadTimeConfig.BreakPolarity = TIM_BREAKPOLARITY_HIGH;
  sBreakDeadTimeConfig.AutomaticOutput = TIM_AUTOMATICOUTPUT_DISABLE;
  if (HAL_TIMEx_ConfigBreakDeadTime(&htim1, &sBreakDeadTimeConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM1_Init 2 */

  /* USER CODE END TIM1_Init 2 */
  HAL_TIM_MspPostInit(&htim1);

}

/**
  * @brief TIM2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM2_Init(void)
{

  /* USER CODE BEGIN TIM2_Init 0 */

  /* USER CODE END TIM2_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_IC_InitTypeDef sConfigIC = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 83;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 4294967295;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_IC_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigIC.ICPolarity = TIM_INPUTCHANNELPOLARITY_RISING;
  sConfigIC.ICSelection = TIM_ICSELECTION_DIRECTTI;
  sConfigIC.ICPrescaler = TIM_ICPSC_DIV1;
  sConfigIC.ICFilter = 0;
  if (HAL_TIM_IC_ConfigChannel(&htim2, &sConfigIC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_IC_ConfigChannel(&htim2, &sConfigIC, TIM_CHANNEL_2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */

  /* USER CODE END TIM2_Init 2 */

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, ENTR_SR04_TRIG_Pin|LD2_Pin|EXIT_SR04_TRIG_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : B1_Pin */
  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : ENTR_SR04_TRIG_Pin LD2_Pin EXIT_SR04_TRIG_Pin */
  GPIO_InitStruct.Pin = ENTR_SR04_TRIG_Pin|LD2_Pin|EXIT_SR04_TRIG_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
	//char interrupt_msg[] = "interrupt hit";
	//HAL_UART_Transmit(&huart2,(uint8_t*)interrupt_msg, strlen(interrupt_msg), HAL_MAX_DELAY);

	if(htim->Instance == TIM2 && htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1)
	{
		if(is_entr_first_cap == 1)
		{
			entr_first_capture = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);
			is_entr_first_cap = 0;
			__HAL_TIM_SET_CAPTUREPOLARITY(htim, TIM_CHANNEL_1, TIM_INPUTCHANNELPOLARITY_FALLING);
		}
		else
		{
			entr_second_capture = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);
			if(entr_second_capture >= entr_first_capture)
			{
			entrance_gate.edge_difference = entr_second_capture - entr_first_capture;
			}else
			{
				entrance_gate.edge_difference = htim->Init.Period - (entr_first_capture + entr_second_capture);
			}
			is_entr_first_cap = 1;
			__HAL_TIM_SET_CAPTUREPOLARITY(htim, TIM_CHANNEL_1, TIM_INPUTCHANNELPOLARITY_RISING);
		}
	}
	else if(htim->Instance == TIM2 && htim->Channel == HAL_TIM_ACTIVE_CHANNEL_2)
	{
		if(is_exit_first_cap == 1)
		{
			exit_first_capture = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_2);
		__HAL_TIM_SET_CAPTUREPOLARITY(htim, TIM_CHANNEL_2, TIM_INPUTCHANNELPOLARITY_FALLING);
			is_exit_first_cap = 0;

		}
		else
		{
			exit_second_capture = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_2);

			if(exit_second_capture >= exit_first_capture)
			{
				exit_gate.edge_difference = exit_second_capture - exit_first_capture;
			}
			else
			{
				exit_gate.edge_difference = htim->Init.Period - (exit_second_capture + exit_first_capture);
			}
			__HAL_TIM_SET_CAPTUREPOLARITY(htim, TIM_CHANNEL_2, TIM_INPUTCHANNELPOLARITY_RISING);
			is_exit_first_cap = 1;
		}
	}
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
#ifdef USE_FULL_ASSERT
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
