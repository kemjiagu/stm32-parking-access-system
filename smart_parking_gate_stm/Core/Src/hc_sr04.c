/*
 * hc_sr04.c
 *
 *  Created on: Jul 25, 2026
 *      Author: Kemji Agu
 */
#include "hc_sr04.h"
#include "parking_types.h"
extern TIM_HandleTypeDef htim2;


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
	//snprintf(distance_msg, sizeof(distance_msg), "Distance: %lu cm\r\n", entrance_gate.sr04_distance);
	//HAL_UART_Transmit(&huart2, (uint8_t*)distance_msg, strlen(distance_msg), HAL_MAX_DELAY);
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

// microsecond delay
void delay_us(uint16_t us)
{
	__HAL_TIM_SET_COUNTER(&htim2, 0);
	while(__HAL_TIM_GET_COUNTER(&htim2) < us);
}

