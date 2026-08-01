/*
 * mfrc522.h
 *
 *  Created on: Jul 31, 2026
 *      Author: Kemji Agu
 */

#ifndef INC_MFRC522_H_
#define INC_MFRC522_H_

typedef struct {
    SPI_HandleTypeDef *hspi;
    GPIO_TypeDef *csPort;
    uint16_t csPin;
    GPIO_TypeDef *rstPort;
    uint16_t rstPin;
} MFRC522_t;

// Prototypes
void MFRC522_Init(MFRC522_t *reader);
uint8_t MFRC522_ReadReg(MFRC522_t *reader, uint8_t reg);
void MFRC522_WriteReg(MFRC522_t *reader, uint8_t reg, uint8_t value);
void MFRC522_check_version(MFRC522_t *reader);

// Registers
#define PCD_COMMAND_REG 	0x01 //starts and stops command execution
#define PCD_MODE_REG 		0x11 //defines general modes for transmitting and receiving
#define PCD_VERSION_REG		0x37 //shows the software version

// Commands
#define PCD_SOFT_RESET    0x0F





#endif /* INC_MFRC522_H_ */
