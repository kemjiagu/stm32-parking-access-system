# STM32 Parking Access System
A smart parking access system built on the STM32F446RE, featuring custom peripheral drivers for vehicle detection, RFID-based access control, automated gate operation, and real-time status updates on a 20x4 LCD.

# Hardware Demonstration 


https://github.com/user-attachments/assets/be5dce88-e633-4d11-90b2-e6cdfabbcfbe



## Schematic
![Parking System Schematic](assets/parking_system_schematic.svg)

## Features
- Vehicle detection using HC-SR04 ultrasonic sensors
- RFID access authentication using the MFRC522
- Automated entrance and exit gates using servo motors
- Real time parking occupancy tracking
- Live status updates on a 20x4 LCD
- Custom peripheral drivers and RFID handling

## Peripherals & Interfaces
- GPIO
- SPI
- I2C
- UART
- PWM
- Timer Input Capture

## Hardware
- STM32 Nucleo-F446RE
- 2x HC-SR04 ultrasonic sensors
- MFRC522 RFID reader
- 2x SG90 servo motors
- 20x4 I2C LCD
- Breadboard power supply modules
- External 5V power source

## How It Works
When the entrance ultrasonic sensor detects a vehicle, it allows the user to scan an RFID tag. If the RFID UID matches the authorized UID, the gate opens allowing the vehicle to enter then the parking lot occupancy increments. If an invalid RFID is scanned, the gate stays closed and displays an "access denied" message on the LCD. When the exit ultrasonic sensor detects a vehicle, the exit gate opens, allowing the vehicle to leave then the parking lot occupancy decrements. If the parking lot is at maximum capacity, entrance access is automatically denied and the gate remains closed. System states, including vehicle detection, access status, and parking occupancy, are displayed in real time on the LCD.

