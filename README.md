# RFID-Based Smart Attendance System

## Project Overview

The RFID-Based Smart Attendance System is an embedded system developed using the LPC2129 microcontroller and EM-18 RFID reader.

The system automatically identifies students using RFID cards and records their attendance.

## Components Used

- LPC2129 Microcontroller Development Board
- EM-18 RFID Reader
- 16x2 LCD Display
- Buzzer
- Green LED
- Red LED
- External Push Buttons
- RFID Cards
- Connecting Wires

## Software Requirements

- Embedded C
- Keil µVision IDE
- Flash Magic
- GitHub

## Working Principle

1. The EM-18 RFID reader reads the RFID card.
2. The RFID reader sends the card ID through UART communication.
3. The LPC2129 microcontroller receives and compares the ID with stored student IDs.
4. If the ID is valid, attendance is marked.
5. The LCD displays the student's name and attendance count.
6. A green LED and buzzer indicate successful attendance.
7. An unauthorized RFID card triggers a red LED and buzzer alert.
8. External interrupts are used to display attendance count and reset the attendance session.

## Features

- Automatic RFID-based attendance.
- Student identification.
- Duplicate attendance detection.
- Unauthorized card detection.
- Present and absent count display.
- Attendance session reset.

## Hardware Platform

- Microcontroller: LPC2129
- RFID Module: EM-18
- Programming Language: Embedded C

## Project Status

Developed as an Embedded Systems project.

## Author
Suganya V 

