/*
 * i2c_lcd.c
 *
 *  Created on: Jul 22, 2026
 *      Author: Kemji Agu
 *
 *
 */
#include <i2c_lcd.h>
#include "main.h"
extern I2C_HandleTypeDef hi2c1;

void lcd_send_data(uint8_t data)
{
char data_upper;
char data_lower;
uint8_t data_t[4];
data_upper = (data&0xF0); //preserves upper nibble and sets lower to 0000
data_lower = ((data<<4)&0xF0); // shifts data 4 bits then preserves bits 7-4 for lower nibble
data_t[0] = data_upper | 0x0D; // set enable high and rs low for upper nibble
data_t[1] = data_upper | 0x09; // set enable and rs low for upper nibble
data_t[2] = data_lower | 0x0D; // set enable high and rs low for lower nibble
data_t[3] = data_lower | 0x09; // set enable and rs low for lower nibble
 HAL_I2C_Master_Transmit(&hi2c1, (0x27 << 1), data_t, 4, 100);

}



void lcd_send_cmd(uint8_t cmd)
{
	char cmd_upper;
	char cmd_lower;
	uint8_t cmd_t[4];
	cmd_upper = (cmd&0xF0); //preserves upper nibble and sets lower to 0000
	cmd_lower = ((cmd<<4)&0xF0); // shifts data 4 bits then preserves bits 7-4 for lower nibble
	cmd_t[0] = cmd_upper | 0x0C; // set enable high and rs low for upper nibble
	cmd_t[1] = cmd_upper | 0x08; // set enable and rs low for upper nibble
	cmd_t[2] = cmd_lower | 0x0C; // set enable high and rs low for lower nibble
	cmd_t[3] = cmd_lower | 0x08; // set enable and rs low for lower nibble

	HAL_I2C_Master_Transmit(&hi2c1, (0x27 << 1), cmd_t, 4, 100);
}

void lcd_send_nibble(uint8_t nibble)
{
	uint8_t data[2];
	uint8_t shifted_nib = ((nibble&0x0F)<<4);

	data[0] = shifted_nib | 0x0C; //enable = 1
	data[1] = shifted_nib | 0x08; //enable = 0
	HAL_I2C_Master_Transmit(&hi2c1, (0x27 << 1), data, 2, 100);

}


void lcd_init(void)
{
	HAL_Delay(50);
	lcd_send_nibble(0x03);
	HAL_Delay(5);
	lcd_send_nibble(0x03);
	HAL_Delay(1);
	lcd_send_nibble(0x03);
	HAL_Delay(1);
	lcd_send_nibble(0x02);
	HAL_Delay(1);
	lcd_send_cmd(0x28); // function set
	HAL_Delay(1);
	lcd_send_cmd(0x08); // display off
	HAL_Delay(1);
	lcd_send_cmd(0x01); // display clear
	HAL_Delay(1);
	lcd_send_cmd(0x06); //entry mode set
	HAL_Delay(1);
	lcd_send_cmd(0x0C); //display on
	HAL_Delay(1);

}

void lcd_send_string(char string[])
{
	for(uint8_t i = 0; string[i] != '\0'; i++)
	{
		lcd_send_data(string[i]);
	}
}


/*
 * Sets the cursor position
 * valid row positions: 1-4
 * valid column positions: 1-20
  */
void lcd_set_cursor(uint8_t row, uint8_t col)
{
	//treat row and column as 1 based for simplicity
	if((row >= 1 && row <= 4) && (col >= 1 && col <= 20 ))
	{
	static const uint8_t row_offset[4] = {0x00, 0x40, 0x14, 0x54};

	uint8_t full_offset = row_offset[row - 1] + (col - 1);
	uint8_t cmd = full_offset | 0x80;
	lcd_send_cmd(cmd);
	}


}

