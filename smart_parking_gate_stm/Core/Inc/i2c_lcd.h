/*
 * i2c_lcd.h
 *
 *  Created on: Jul 22, 2026
 *      Author: Kemji Agu
 */

#ifndef INC_I2C_LCD_H_
#define INC_I2C_LCD_H_

#include <stdint.h>

void lcd_send_data(char data);
void lcd_send_cmd(char cmd);
void lcd_init(void);
void lcd_send_nibble(uint8_t nibble);
void lcd_send_string(char string[]);


#endif /* INC_I2C_LCD_H_ */
