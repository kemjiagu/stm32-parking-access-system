/*
 * lcd.h
 *
 *  Created on: Jul 22, 2026
 *      Author: aguke
 */

#ifndef INC_LCD_H_
#define INC_LCD_H_


void lcd_send_data(char data);
void lcd_send_cmd(char cmd);
void lcd_init(void);
void lcd_send_nibble(uint8_t nibble);
void lcd_send_string(char string[]);


#endif /* INC_LCD_H_ */
