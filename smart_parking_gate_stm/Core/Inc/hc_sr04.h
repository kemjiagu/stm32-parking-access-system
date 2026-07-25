/*
 * hc_sr04.h
 *
 *  Created on: Jul 25, 2026
 *      Author: Kemji Agu
 */
#ifndef INC_HC_SR04_H_
#define INC_HC_SR04_H_

#include "main.h"
#include "parking_types.h"

void hc_sr04_trigger(GPIO_TypeDef* gpio_port, uint16_t gpio_pin);
void get_distance(ParkingGate* gate);
void detect_car(ParkingGate* gate);
void delay_us(uint16_t us);

#endif /* INC_HC_SR04_H_ */
