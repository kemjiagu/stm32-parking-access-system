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
#include "i2c_lcd.h"
#include "hc_sr04.h"
#include "parking_types.h"
#include "mfrc522.h"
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
I2C_HandleTypeDef hi2c1;

SPI_HandleTypeDef hspi2;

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
		.max_capacity = 5,
		.lot_full = false
};

MFRC522_t rfid = {
		.hspi = &hspi2,
		.csPort = RFID_CS_GPIO_Port,
		.csPin = RFID_CS_Pin,
		.rstPort = RFID_RST_GPIO_Port,
		.rstPin = RFID_RST_Pin
};

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_TIM2_Init(void);
static void MX_TIM1_Init(void);
static void MX_I2C1_Init(void);
static void MX_SPI2_Init(void);
/* USER CODE BEGIN PFP */

void set_access(void);
void update_output(void);
void move_gate(TIM_HandleTypeDef* htim,uint32_t channel, uint32_t ccr_value);
void update_occupancy(void);
void update_lcd(void);
void initial_lcd_print(void);
uint8_t check_rfid(void);

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* Get the user credentials*/


/* Grant access if the user has correct
 * credentials, deny otherwise or if the
 * lot is full*/
void set_access(void)
{

	if(parking_lot.cars_inside >= parking_lot.max_capacity)
	{
		HAL_UART_Transmit(&huart2,(uint8_t*)lot_full_msg, strlen(lot_full_msg), HAL_MAX_DELAY);
		HAL_UART_Transmit(&huart2, (uint8_t*)&access_denied_msg, strlen(access_denied_msg), HAL_MAX_DELAY);
		entrance_gate.access_state = access_denied;
		parking_lot.lot_full = true;
		return;
	}

	uint8_t rfid_status = check_rfid();

	if(rfid_status == STATUS_OK)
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

/* Update parking lot occupancy when
 * cars enter or leave the lot */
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

//move a servo using PWM
void move_gate(TIM_HandleTypeDef* htim,uint32_t channel, uint32_t ccr_value)
{
	__HAL_TIM_SET_COMPARE(htim,channel,ccr_value);
}

/*Updates the LCD when parking lot status
 * or vehicle count changes */
void update_lcd(void)
{
	char lot_occupancy[30];
	static uint8_t prev_cars_amt = 0;

	snprintf(lot_occupancy, sizeof(lot_occupancy), "Occupancy: %d/%d", parking_lot.cars_inside, parking_lot.max_capacity);
	if(parking_lot.cars_inside != prev_cars_amt)
	{
	lcd_set_cursor(2,1);
	lcd_send_string(lot_occupancy);
	prev_cars_amt = parking_lot.cars_inside;
	}

	static AccessState prev_entr_state = access_idle;
	static bool prev_car_detected = false;

	if( entrance_gate.access_state != prev_entr_state ||
		entrance_gate.car_detected != prev_car_detected )
	{

		if (entrance_gate.access_state == access_granted)
		{
		    lcd_set_cursor(3, 1);
		    lcd_send_string("Entry: Granted      ");
		}
		else if (entrance_gate.access_state == access_denied)
		{
		    lcd_set_cursor(3, 1);
		    lcd_send_string("Entry: Denied       ");
		}
		else if (entrance_gate.car_detected)
		{
		    lcd_set_cursor(3, 1);
		    lcd_send_string("Entry: Car Detected ");
		}
		else
		{
		    lcd_set_cursor(3, 1);
		    lcd_send_string("Entry: Idle         ");
		}
		prev_entr_state = entrance_gate.access_state;
		prev_car_detected = entrance_gate.car_detected;
	}

	static AccessState prev_exit_state = access_idle;
		if(exit_gate.access_state != prev_exit_state)
		{
			if(exit_gate.access_state == access_idle)
			{
				lcd_set_cursor(4, 1);
				lcd_send_string("Exit: Idle         ");

			}
			else if(exit_gate.access_state == access_granted)
			{
				lcd_set_cursor(4, 1);
				lcd_send_string("Exit: Granted        ");
			}
			else
			{
				lcd_set_cursor(4, 1);
				lcd_send_string("Exit: Denied         ");
			}
			prev_exit_state = exit_gate.access_state;
		}

}

/* Prints the initial state to the LCD*/
void initial_lcd_print(void)
{
	char lot_occupancy[30];
	snprintf(lot_occupancy, sizeof(lot_occupancy), "Occupancy: %d/%d", parking_lot.cars_inside, parking_lot.max_capacity);

	lcd_set_cursor(1, 4);
	lcd_send_string("Parking Status");

	lcd_set_cursor(2,1);
	lcd_send_string(lot_occupancy);

	lcd_set_cursor(3, 1);
	lcd_send_string("Entry: Idle");

	lcd_set_cursor(4, 1);
	lcd_send_string("Exit: Idle");
}

uint8_t check_rfid(void)
{
	uint8_t atqa[2];
	uint8_t uid[5];
	uint8_t authorized_uid[4] = {0xD7, 0x88, 0xD7, 0x64};
	uint32_t timeout = HAL_GetTick() + 10000;

	while(timeout > HAL_GetTick())
	{
		if(MFRC522_RequestA(&rfid, atqa) != STATUS_OK)
		{
			HAL_Delay(200);
			continue;
		}
		if(MFRC522_ANTICOLL(&rfid, uid) != STATUS_OK)
		{
			HAL_Delay(200);
			continue;
		}
		if(memcmp(uid, authorized_uid, 4) == 0)
		{
			return STATUS_OK;
		}
		else
		{
			return STATUS_ERROR;
		}
		HAL_Delay(200);
	}
	return STATUS_TIMEOUT;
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
  MX_SPI2_Init();
  /* USER CODE BEGIN 2 */
HAL_TIM_Base_Start(&htim2);
HAL_TIM_IC_Start_IT(&htim2, TIM_CHANNEL_1);
HAL_TIM_IC_Start_IT(&htim2, TIM_CHANNEL_2);
HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_2);


lcd_init();
initial_lcd_print();
MFRC522_Init(&rfid);
MFRC522_check_version(&rfid);









  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {


	  entrance_gate.access_state = access_idle;
	  exit_gate.access_state = access_idle;
	  hc_sr04_trigger(ENTR_SR04_TRIG_GPIO_Port, ENTR_SR04_TRIG_Pin);
	  hc_sr04_trigger(EXIT_SR04_TRIG_GPIO_Port, EXIT_SR04_TRIG_Pin);
	  detect_car(&entrance_gate);
	  detect_car(&exit_gate);

		  if(entrance_gate.car_detected == true)
		  {
		 update_lcd();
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
		  update_lcd();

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
			  update_lcd();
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
  * @brief SPI2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI2_Init(void)
{

  /* USER CODE BEGIN SPI2_Init 0 */

  /* USER CODE END SPI2_Init 0 */

  /* USER CODE BEGIN SPI2_Init 1 */

  /* USER CODE END SPI2_Init 1 */
  /* SPI2 parameter configuration*/
  hspi2.Instance = SPI2;
  hspi2.Init.Mode = SPI_MODE_MASTER;
  hspi2.Init.Direction = SPI_DIRECTION_2LINES;
  hspi2.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi2.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi2.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi2.Init.NSS = SPI_NSS_SOFT;
  hspi2.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_32;
  hspi2.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi2.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi2.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi2.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI2_Init 2 */

  /* USER CODE END SPI2_Init 2 */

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

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, RFID_RST_Pin|RFID_CS_Pin, GPIO_PIN_RESET);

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

  /*Configure GPIO pins : RFID_RST_Pin RFID_CS_Pin */
  GPIO_InitStruct.Pin = RFID_RST_Pin|RFID_CS_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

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
