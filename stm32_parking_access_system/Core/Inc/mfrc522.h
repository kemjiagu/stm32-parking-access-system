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
void MFRC522_RF_ON(MFRC522_t *reader);
void MFRC522_RF_OFF(MFRC522_t *reader);
void MFRC522_SetBitMask(MFRC522_t *reader, uint8_t reg, uint8_t mask);
void MFRC522_ClearBitMask(MFRC522_t *reader, uint8_t reg, uint8_t mask);
uint8_t MFRC522_RequestA(MFRC522_t *dev, uint8_t *atqa);
uint8_t MFRC522_ANTICOLL(MFRC522_t *reader, uint8_t *uid);

// Registers
#define PCD_COMMAND_REG 	0x01 // starts and stops command execution
#define PCD_MODE_REG 		0x11 // defines general modes for transmitting and receiving
#define PCD_VERSION_REG		0x37 // shows the software version
#define PCD_TX_CONTROL_REG 	0X14 // controls the logical behavior of the antenna driver pins TX1 and TX2
#define PCD_FIFO_LEVEL_REG	0x0A // number of bytes stored in the FIFO buffer
#define PCD_BIT_FRAMING_REG	0x0D // adjustments for bit-oriented frames
#define PCD_STATUS2_REG		0X08 // receiver and transmitter status bits
#define PCD_COM_IRQ_REG     0x04 // interrupt request bits
#define PCD_ERROR_REG       0x06 // error bits showing the error status of the last command executed
#define PCD_FIFO_DATA_REG 	0X09 // input and output of 64 byte FIFO buffer
#define PCD_T_TX_MODE_REG 	0X12 // Defines the data rate during transmission.
#define PCD_T_PRESCALER_REG   	0x2b // defines settings for the internal timer
#define PCD_T_RELOAD_HIGH_REG  	0x2C //  defines the 16-bit timer reload value
#define PCD_T_RELOAD_LOW_REG   	0x2D //  defines the 16-bit timer reload value
#define PCD_TX_ASK_REG 			0x15 // controls the setting of the transmission modulation
#define PCD_T_MODE_REG  		0x2A  // internal timer configuration

// Commands
#define pcd_idle          0x00
#define pcd_soft_reset    0x0F
#define pcd_transceive 	  0x0C /* transmits data from FIFO buffer to antenna and automatically
activates the receiver after transmission
*/
#define picc_reqa  	  0x26
#define picc_sel_cl1     0x93

// Status
#define STATUS_OK          0
#define STATUS_ERROR       1
#define STATUS_TIMEOUT     2





#endif /* INC_MFRC522_H_ */
