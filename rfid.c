#include <lpc21xx.h>
#include <string.h>
#include "lpc2129.h"

#define GLED (1<<18)
#define RLED (1<<19)


#define NUM_STUDENTS 3

void UART0_ISR(void) __irq;
void UART0_config(void);

void EINT_CONFIG(void);
void EINT0_ISR(void) __irq;
void EINT1_ISR(void) __irq;

void buzzer_beep(unsigned char count, unsigned int on_ms, unsigned int off_ms);
void unauthorized_alert(void);

// Student RFID database (same tags as original code)
char ids[NUM_STUDENTS][13]           = {"060067A55296", "050053755477", "060066DF942B"};
char student_names[NUM_STUDENTS][16] = {"Sathya", "Sowmiya", "Divya"};

// Attendance status (0 = not marked yet, 1 = already marked present)
unsigned char marked[NUM_STUDENTS] = {0, 0, 0};

char rfid[13];
volatile unsigned char flag = 0, i = 0, n = 0;
volatile unsigned char EI0F = 0, EI1F = 0;
int present_count = 0;

void buzzer_beep(unsigned char count, unsigned int on_ms, unsigned int off_ms) {
    unsigned char k;
    for(k = 0; k < count; k++) {
        IOSET0 = BUZ;
        delay_ms(on_ms);
        IOCLR0 = BUZ;
        if(k < (count - 1)) {
            delay_ms(off_ms);
        }
    }
}

void unauthorized_alert(void) {
    unsigned char k;
    for(k = 0; k < 8; k++) {
        IOCLR0 = RLED;   // Red LED ON (active-low)
        IOSET0 = BUZ;    // Buzzer ON
        delay_ms(120);
        IOSET0 = RLED;   // Red LED OFF
        IOCLR0 = BUZ;    // Buzzer OFF
        delay_ms(120);
    }
}

int main() {
    PINSEL0 |= (1<<0) | (1<<2) | (1<<29);
    PINSEL1 |= 0x1;
    IODIR0  |= (0xFF<<2) | (1<<10) | (1<<11) | BUZ | GLED | RLED;

    // Turn LEDs and Buzzer OFF initially (active-low LEDs)
    IOSET0 = GLED | RLED;
    IOCLR0 = BUZ;

    LCD_INIT();
    LCD_CMD(0x81);
    LCD_STR("SMART ATTENDANCE");
    LCD_CMD(0xC3);
    LCD_STR("SYSTEM READY");

    UART0_config();
    EINT_CONFIG();

    while(1) {
        // EINT0: Show total present count
        if(EI0F == 1) {
		 	int absent_count;
            EI0F = 0;
			absent_count=NUM_STUDENTS - present_count;
            LCD_CMD(0x01);
            
            LCD_CMD(0x80);
            LCD_STR("PRESENT: ");
            LCD_INT(present_count);
			LCD_CMD(0xC0);
            LCD_STR("ABSENT: ");
            LCD_INT(absent_count);

            buzzer_beep(1, 150, 0);
            delay_ms(3000);
            LCD_CMD(0x01);
        }

        // EINT1: Reset attendance for a new session
        if(EI1F == 1) {
            unsigned char k;
            EI1F = 0;
            present_count = 0;
            for(k = 0; k < NUM_STUDENTS; k++) {
                marked[k] = 0;
            }

            LCD_CMD(0x01);
            LCD_CMD(0x80);
            LCD_STR("ATTENDANCE");
            LCD_CMD(0xC0);
            LCD_STR("SESSION RESET");

            buzzer_beep(1, 150, 0);
            delay_ms(2500);
            LCD_CMD(0x01);
        }

        // Flag 1: Valid ID scanned first time -> Mark PRESENT + 1 buzzer
        if(flag == 1) {
            flag = 0;
            marked[n] = 1;
            present_count++;

            LCD_CMD(0x01);
            LCD_CMD(0x80);
            LCD_STR(student_names[n]);
            LCD_CMD(0xC0);
            LCD_STR("PRESENT CNT:");
            LCD_INT(present_count);

            IOCLR0 = GLED;
            buzzer_beep(1, 200, 0);
            IOSET0 = GLED;

            delay_ms(2000);
            LCD_CMD(0x01);
        }

        // Flag 2: Unauthorized ID -> UNAUTHORIZED ENTRY + LED blink + 8 buzzers
        else if(flag == 2) {
            flag = 0;
            LCD_CMD(0x01);
            LCD_CMD(0x80);
            LCD_STR("UNAUTHORIZED");
            LCD_CMD(0xC4);
            LCD_STR("ENTRY");

            unauthorized_alert();

            delay_ms(1000);
            LCD_CMD(0x01);
        }

        // Flag 3: Same valid ID scanned again -> MARKED ALREADY + 2 buzzers
        else if(flag == 3) {
            flag = 0;
            LCD_CMD(0x01);
            LCD_CMD(0x80);
            LCD_STR(student_names[n]);
            LCD_CMD(0xC0);
            LCD_STR("MARKED ALREADY");

            buzzer_beep(2, 150, 150);

            delay_ms(2000);
            LCD_CMD(0x01);
        }
    }
}

// UART0 CONFIGURATION
void UART0_config(void) {
    U0LCR = 0x83;
    U0DLL = 97;
    U0DLM = 0;
    U0LCR = 0x03;

    VICIntSelect = 0;
    VICVectCntl0 = (1<<5) | 6;
    VICVectAddr0 = (unsigned long)UART0_ISR;
    VICIntEnable |= (1<<6);
    U0IER = (1<<0);
}

// UART0 ISR CODE
void UART0_ISR(void) __irq {
    unsigned char t, found = 0;

    rfid[i++] = UART0_RX();

    if(i < 12) {
        VICVectAddr = 0;
        return;
    }

    rfid[12] = '\0';
    i = 0;

    for(t = 0; t < NUM_STUDENTS; t++) {
        if(strcmp(rfid, ids[t]) == 0) {
            n = t;
            found = 1;
            break;
        }
    }

    if(found) {
        if(marked[n] == 0) {
            flag = 1; // First valid scan -> Present
        } else {
            flag = 3; // Repeat scan -> Marked already
        }
    } else {
        flag = 2; // Unauthorized ID
    }

    VICVectAddr = 0;
}

// EXTERNAL INTERRUPT CONFIGURATION
void EINT_CONFIG(void) {
    VICIntSelect = 0;

    VICVectCntl1 = (1<<5) | 14;
    VICVectAddr1 = (unsigned long)EINT0_ISR;

    VICVectCntl2 = (1<<5) | 15;
    VICVectAddr2 = (unsigned long)EINT1_ISR;

    VICIntEnable |= (1<<14) | (1<<15);
    EXTMODE  = 0x00;
    EXTPOLAR = 0x00;
}

// EINT0 ISR (Show Present Count)
void EINT0_ISR(void) __irq {
    delay_ms1(250);
    EXTINT = (1<<0);
    EI0F = 1;
    VICVectAddr = 0;
}

// EINT1 ISR (Reset Attendance)
void EINT1_ISR(void) __irq {
    delay_ms1(250);
    EXTINT = (1<<1);
    EI1F = 1;
    VICVectAddr = 0;
}
