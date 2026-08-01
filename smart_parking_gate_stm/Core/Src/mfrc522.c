/*
 * mfrc522.c
 *
 *  Created on: Jul 31, 2026
 *      Author: Kemji Agu
 */

#include "main.h"
#include "mfrc522.h"
#include "stdio.h"
extern UART_HandleTypeDef huart2;

void MFRC522_Init(MFRC522_t *reader){
	//Hardware reset, set reset pin low then high
	 HAL_GPIO_WritePin(reader->rstPort, reader->rstPin, GPIO_PIN_RESET);
	 HAL_Delay(50);
	 HAL_GPIO_WritePin(reader->rstPort, reader->rstPin, GPIO_PIN_SET);
	 HAL_Delay(50);

	 //ignore first SPI transaction after reset
	 (void)MFRC522_ReadReg(reader, PCD_VERSION_REG);
	 HAL_Delay(5);

}

void MFRC522_WriteReg(MFRC522_t *reader, uint8_t reg, uint8_t value) {
    uint8_t addr = (reg << 1) & 0x7E;
    HAL_GPIO_WritePin(reader->csPort, reader->csPin, GPIO_PIN_RESET);
    HAL_SPI_Transmit(reader->hspi, &addr, 1, HAL_MAX_DELAY);
    HAL_SPI_Transmit(reader->hspi, &value, 1, HAL_MAX_DELAY);
    HAL_GPIO_WritePin(reader->csPort, reader->csPin, GPIO_PIN_SET);
    HAL_Delay(1);
    //DEBUG_LOG("WriteReg: 0x%02X = 0x%02X", reg, value);
}

uint8_t MFRC522_ReadReg(MFRC522_t *reader, uint8_t reg) {
    uint8_t addr = ((reg << 1) & 0x7E) | 0x80;
    uint8_t val = 0;
    HAL_GPIO_WritePin(reader->csPort, reader->csPin, GPIO_PIN_RESET);
    HAL_SPI_Transmit(reader->hspi, &addr, 1, HAL_MAX_DELAY);
    HAL_SPI_Receive(reader->hspi, &val, 1, HAL_MAX_DELAY);
    HAL_GPIO_WritePin(reader->csPort, reader->csPin, GPIO_PIN_SET);
    HAL_Delay(1);
   // DEBUG_LOG("ReadReg: 0x%02X -> 0x%02X", reg, val);
    return val;
}

void MFRC522_check_version(MFRC522_t *reader)
{
	char buffer[50];
	uint8_t version = MFRC522_ReadReg(reader, PCD_VERSION_REG);
	int length = snprintf(buffer, sizeof(buffer), "Version: 0x%02X\r\n", version);
	HAL_UART_Transmit(&huart2, (uint8_t*)buffer, length, HAL_MAX_DELAY);

}







