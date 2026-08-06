/*
 * mfrc522.c
 *
 *  Created on: Jul 31, 2026
 *      Author: Kemji Agu
 */

#include "main.h"
#include "mfrc522.h"
#include "stdio.h"
#include <string.h>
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

	 MFRC522_WriteReg(reader, PCD_T_MODE_REG,        0x8D);
	 MFRC522_WriteReg(reader, PCD_T_PRESCALER_REG,   0x3E);
	 MFRC522_WriteReg(reader, PCD_T_RELOAD_HIGH_REG, 0x00);
	 MFRC522_WriteReg(reader, PCD_T_RELOAD_LOW_REG,  0x30);

	 MFRC522_WriteReg(reader, PCD_TX_ASK_REG,         0x40);
	 MFRC522_WriteReg(reader, PCD_MODE_REG,           0x3D);

	 MFRC522_RF_ON(reader);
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

void MFRC522_SetBitMask(MFRC522_t *reader, uint8_t reg, uint8_t mask)
{
    uint8_t value = MFRC522_ReadReg(reader, reg);
    MFRC522_WriteReg(reader, reg, value | mask);
}

void MFRC522_ClearBitMask(MFRC522_t *reader, uint8_t reg, uint8_t mask)
{
	uint8_t value = MFRC522_ReadReg(reader, reg);
	MFRC522_WriteReg(reader, reg, value &(~mask));
}

void MFRC522_RF_ON(MFRC522_t *reader)
{
	MFRC522_SetBitMask(reader, PCD_TX_CONTROL_REG, 0x03);
}

void MFRC522_RF_OFF(MFRC522_t *reader)
{
	MFRC522_ClearBitMask(reader, PCD_TX_CONTROL_REG, 0x03);
}

uint8_t MFRC522_RequestA(MFRC522_t *reader, uint8_t *atqa) {
    //DEBUG_LOG("RequestA");
    MFRC522_RF_OFF(reader); // Reset RF
    HAL_Delay(5);  // Allow chip to stabilize
    MFRC522_RF_ON(reader);
    HAL_Delay(5);  // Ensure RF is ready
    MFRC522_WriteReg(reader, PCD_FIFO_LEVEL_REG, 0x80);   // Flush FIFO
    MFRC522_WriteReg(reader, PCD_BIT_FRAMING_REG, 0x07);  // 7 bits for REQA
    MFRC522_WriteReg(reader, PCD_COM_IRQ_REG, 0x7F); // Clear flags
    MFRC522_WriteReg(reader, PCD_FIFO_DATA_REG, picc_reqa);
    HAL_Delay(2);  // Increased for counterfeit chip stability
    MFRC522_WriteReg(reader, PCD_COMMAND_REG, pcd_transceive);
    MFRC522_SetBitMask(reader, PCD_BIT_FRAMING_REG, 0x80);
    // Poll for completion (25ms timeout)
    uint32_t timeout = HAL_GetTick() + 25;
    while (HAL_GetTick() < timeout) {

        uint8_t irq_status = MFRC522_ReadReg(reader, PCD_COM_IRQ_REG);
        if (irq_status & 0x20)
        {  //  stream received
        	uint8_t error = MFRC522_ReadReg(reader, PCD_ERROR_REG);
        	    if (error != 0x00)
        	    {
        	    	HAL_UART_Transmit(&huart2,(uint8_t*)"Error Reg\n\r", strlen("Error Reg\n\r"), 100);
        	        return STATUS_ERROR;
        	    }

        	    uint8_t fifo_level = MFRC522_ReadReg(reader, PCD_FIFO_LEVEL_REG);

        	    if (fifo_level != 2)
        	    {
        	    	HAL_UART_Transmit(&huart2, (uint8_t*)"FIFO Level err\n\r", strlen("FIFO Level err\n\r"), 100);
        	    	return STATUS_ERROR;

        	    }

        	    atqa[0] = MFRC522_ReadReg(reader, PCD_FIFO_DATA_REG);
        	    atqa[1] = MFRC522_ReadReg(reader, PCD_FIFO_DATA_REG);
        	    HAL_UART_Transmit(&huart2, (uint8_t*)"PICC detected\n\r", strlen("PICC detected\n\r"), 100);
        	    return STATUS_OK; // PICC detected
        }

        }
    HAL_UART_Transmit(  &huart2,  (uint8_t *)"No PICC\r\n",  strlen("No PICC\r\n"), 100);
    return STATUS_TIMEOUT; 	//timeout
}

uint8_t MFRC522_ANTICOLL(MFRC522_t *reader, uint8_t *uid)
{
	MFRC522_WriteReg(reader, PCD_COM_IRQ_REG, 0x7F);      // Clear IRQs
	MFRC522_WriteReg(reader, PCD_FIFO_LEVEL_REG, 0x80);   // Flush FIFO
	MFRC522_WriteReg(reader, PCD_BIT_FRAMING_REG, 0x00);  // Full frame
	MFRC522_WriteReg(reader, PCD_FIFO_DATA_REG, picc_sel_cl1);  // 0x93
	MFRC522_WriteReg(reader, PCD_FIFO_DATA_REG, 0x20);    // Fixed CRC
	HAL_Delay(2);  // Delay for stability
	MFRC522_WriteReg(reader, PCD_COMMAND_REG, pcd_transceive);
	MFRC522_SetBitMask(reader, PCD_BIT_FRAMING_REG, 0x80);

 uint32_t timeout = HAL_GetTick() + 25;

 while(HAL_GetTick() < timeout)
 {
	 uint8_t fifo_lvl = MFRC522_ReadReg(reader, PCD_FIFO_LEVEL_REG);
	 if(fifo_lvl == 5)
	 {
		 for(uint8_t i = 0; i < 5; i++)
		 uid[i] = MFRC522_ReadReg(reader, PCD_FIFO_DATA_REG);

	 }

	uint8_t bcc = uid[4];
	uint8_t correct_bcc = (uid[0] ^ uid[1] ^ uid[2] ^ uid[3]);
	if(bcc == correct_bcc)
	{
		HAL_UART_Transmit(&huart2, (uint8_t*)"BCC MATCHES\n\r", strlen("BCC MATCHES\n\r"), 100);
		return STATUS_OK;
	}


}
 HAL_UART_Transmit(&huart2, (uint8_t*)"ANTI_COLL TIMEOUT\n\r",strlen("ANTI_COLL TIMEOUT\n\r") , 100);
 return STATUS_TIMEOUT;
}



