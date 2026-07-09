#include <reg51.h>

sbit TX = P3^1;           // TX pin of the 8051 (connected to RX of GSM module)
sbit RX = P3^0;           // RX pin of the 8051 (connected to TX of GSM module)
sbit SMOKE_SENSOR = P3^2; // Smoke sensor input pin (adjust if connected to a different pin)
//sbit ALARM_PIN = P1^1;    // Pin P1.1 to turn on when smoke is detected

void delay(unsigned int ms) {
    while (ms--) {
        unsigned int i;
        for (i = 0; i < 120; i++);
    }
}

void UART_Init() {
    // Set baud rate to 9600 (for 11.0592 MHz crystal)
    TMOD = 0x20; // Timer 1, mode 2 (8-bit auto-reload)
    TH1 = 253;   // Load value for 9600 baud rate
    TR1 = 1;     // Start Timer 1
    SCON = 0x50; // Set UART mode 1 (8-bit UART, variable baud rate)
}

void UART_Write(char c) {
    SBUF = c;                  // Load character into buffer
    while (!TI);               // Wait for transmission to complete
    TI = 0;                    // Clear transmission interrupt flag
}

void UART_Write_String(char *str) {
    while (*str) {
        UART_Write(*str++);    // Send each character of the string
    }
}

void make_call(char *number) {
    UART_Write_String("ATD");  // AT command to dial
    UART_Write_String(number); // The phone number
    UART_Write_String(";\r");  // Ending command
}

void send_sms(char *number, char *message) {
    UART_Write_String("AT+CMGF=1\r");  // Set SMS mode to text
    delay(1000);                       // Wait for the command to be processed
    UART_Write_String("AT+CMGS=\"");   // Start SMS sending
    UART_Write_String(number);         // Recipient's phone number
    UART_Write_String("\"\r");         // Close the number
    delay(1000);                       // Wait for the command to be processed
    UART_Write_String(message);        // Write the message
    UART_Write(26);                    // Send Ctrl+Z to send the message
}

void main() {
    UART_Init();               // Initialize UART
    delay(1000);               // Allow time for GSM module to initialize
		P1 = 0xFF;
    while (1) {
        // Check if smoke sensor is activated
        if (SMOKE_SENSOR == 0) {  // Assumes the sensor outputs high when smoke is detected
            // Turn on P1.1 to activate alarm
            P1 &= ~0x02;  // Set bit 1 of P1 to 1 (turn on P1.1)

            make_call("9150157082");  // Replace with the desired phone number for the call
            delay(20000);             // Wait for a while to allow call to connect

            // Optionally hang up after some time
            UART_Write_String("ATH\r"); // AT command to hang up

            // Send SMS
            send_sms("9150157082", "Smoke detected! Please check immediately."); // Replace with the desired message and recipient's number

            delay(5000);  // Avoid continuous triggers by adding a delay after action

            // Turn off P1.1 after the alarm is triggered
            //P1 &= ~0x02;  // Clear bit 1 of P1 to 0 (turn off P1.1)
        }
    }
}