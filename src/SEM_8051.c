#include <reg52.h>
#include <stdio.h>
#include <string.h>

/* =========================================================================
 *  PIN DEFINITIONS (Matched to 8051.EMS.drawio schematic)
 * ========================================================================= */

// 16x2 LCD in 4-bit mode (Port 2)
sbit LCD_RS = P2^0;
sbit LCD_EN = P2^1;
sbit LCD_D4 = P2^2;
sbit LCD_D5 = P2^3;
sbit LCD_D6 = P2^4;
sbit LCD_D7 = P2^5;

// ADC0804 Interface (Data: Port 1, Control: Port 0)
#define ADC_DATA P1
sbit ADC_RD   = P0^3;
sbit ADC_WR   = P0^4;
sbit ADC_INTR = P0^5;

// CD4051BE Analog Multiplexer Select Pins (Port 3)
sbit MUX_A = P3^2;
sbit MUX_B = P3^3;
sbit MUX_C = P3^4;

// Relay Control Pin
sbit RELAY = P3^6;

/* =========================================================================
 *  SYSTEM CONFIGURATION & THRESHOLDS
 * ========================================================================= */
#define POWER_LIMIT_W   1000.0f   // Predefined protection limit in Watts
#define TARIFF_RATE     8.0f      // Cost per kWh (unit) in Rs.
#define LOOP_INTERVAL_S 1.0f      // Approx. time per loop iteration (seconds)

// Calibration constants (adjust during hardware testing)
#define V_CALIB_FACTOR  (230.0f / 200.0f)   // Maps ADC reading to RMS Voltage
#define I_ZERO_OFFSET   128                 // 2.5V zero-current ADC midpoint (5V/2)
#define I_CALIB_FACTOR  0.195f              // ~100mV/A (ACS712-20A) -> 0.0195V/step

// Global Variables
float voltage = 0.0f;
float current = 0.0f;
float power   = 0.0f;
float energy_kwh = 0.0f;
float cost    = 0.0f;

// UART Receive Buffer for GSM/Web Commands
volatile char rx_buf[32];
volatile unsigned char rx_idx = 0;

/* =========================================================================
 *  DELAY FUNCTIONS (Calibrated for 11.0592 MHz crystal)
 * ========================================================================= */
void delay_ms(unsigned int ms) {
    unsigned int i, j;
    for (i = 0; i < ms; i++)
        for (j = 0; j < 114; j++);
}

void delay_us(unsigned int us) {
    while (us--);
}

/* =========================================================================
 *  16x2 LCD FUNCTIONS (4-BIT MODE)
 * ========================================================================= */
void lcd_nibble(unsigned char nib) {
    LCD_D4 = (nib & 0x01) ? 1 : 0;
    LCD_D5 = (nib & 0x02) ? 1 : 0;
    LCD_D6 = (nib & 0x04) ? 1 : 0;
    LCD_D7 = (nib & 0x08) ? 1 : 0;

    LCD_EN = 1;
    delay_us(5);
    LCD_EN = 0;
    delay_us(5);
}

void lcd_cmd(unsigned char cmd) {
    LCD_RS = 0;
    lcd_nibble(cmd >> 4);
    lcd_nibble(cmd & 0x0F);
    delay_ms(2);
}

void lcd_data(unsigned char dat) {
    LCD_RS = 1;
    lcd_nibble(dat >> 4);
    lcd_nibble(dat & 0x0F);
    delay_ms(1);
}

void lcd_init(void) {
    delay_ms(20);
    lcd_cmd(0x33);
    lcd_cmd(0x32);  // 4-bit mode
    lcd_cmd(0x28);  // 2 lines, 5x7 matrix
    lcd_cmd(0x0C);  // Display ON, Cursor OFF
    lcd_cmd(0x06);  // Auto-increment cursor
    lcd_cmd(0x01);  // Clear display
    delay_ms(2);
}

void lcd_string(char *str) {
    while (*str) {
        lcd_data(*str++);
    }
}

void lcd_set_cursor(unsigned char row, unsigned char col) {
    unsigned char addr = (row == 0) ? (0x80 + col) : (0xC0 + col);
    lcd_cmd(addr);
}

void lcd_update_display(float v, float p, float c) {
    char line1[17];
    char line2[17];

    sprintf(line1, "V:%3.0fV P:%4.0fW  ", v, p);
    sprintf(line2, "Cost:Rs.%5.2f  ", c);

    lcd_set_cursor(0, 0);
    lcd_string(line1);
    lcd_set_cursor(1, 0);
    lcd_string(line2);
}

/* =========================================================================
 *  UART FUNCTIONS (FOR SIM900A GSM/GPRS AT 9600 BAUD, 11.0592 MHz)
 * ========================================================================= */
void uart_init(void) {
    SCON = 0x50;    // Mode 1: 8-bit UART, REN enabled
    TMOD |= 0x20;   // Timer 1, Mode 2 (8-bit auto-reload)
    TH1 = 0xFD;     // 9600 baud @ 11.0592 MHz
    TL1 = 0xFD;
    TR1 = 1;        // Start Timer 1
    ES = 1;         // Enable Serial Interrupt
    EA = 1;         // Enable Global Interrupt
}

void uart_tx(char ch) {
    SBUF = ch;
    while (TI == 0);
    TI = 0;
}

void uart_string(char *str) {
    while (*str) {
        uart_tx(*str++);
    }
}

// Serial Interrupt Service Routine (receives GSM/Web commands)
void serial_isr(void) interrupt 4 {
    if (RI) {
        char c = SBUF;
        RI = 0;
        if (rx_idx < sizeof(rx_buf) - 1) {
            rx_buf[rx_idx++] = c;
            rx_buf[rx_idx] = '\0';
        }
    }
}

void clear_rx_buffer(void) {
    rx_idx = 0;
    rx_buf[0] = '\0';
}

/* =========================================================================
 *  GSM/GPRS (SIM900A) FUNCTIONS
 * ========================================================================= */
void gsm_init(void) {
    delay_ms(1000);
    uart_string("AT\r\n");
    delay_ms(500);
    uart_string("ATE0\r\n");             // Echo off
    delay_ms(500);
    uart_string("AT+CMGF=1\r\n");        // Text mode (for SMS fallback)
    delay_ms(500);
    uart_string("AT+CNMI=2,2,0,0,0\r\n");// Direct SMS output to UART
    delay_ms(500);
    clear_rx_buffer();
}

void gsm_send_data(float v, float i, float p, float c) {
    char payload[80];

    // Send formatted telemetry data over UART/GPRS to web server
    sprintf(payload, "DATA:V=%.1f,I=%.2f,P=%.1f,C=%.2f\r\n", v, i, p, c);

    // Example HTTP/GPRS push sequence (replace APN & URL with your server)
    uart_string("AT+HTTPINIT\r\n");
    delay_ms(300);
    uart_string("AT+HTTPPARA=\"CID\",1\r\n");
    delay_ms(300);
    uart_string("AT+HTTPPARA=\"URL\",\"http://192.168.0.100:21196/update?");
    uart_string(payload);
    uart_string("\"\r\n");
    delay_ms(300);
    uart_string("AT+HTTPACTION=0\r\n");
    delay_ms(800);
    uart_string("AT+HTTPTERM\r\n");
    delay_ms(200);
}

/* =========================================================================
 *  CD4051BE MULTIPLEXER & ADC0804 FUNCTIONS
 * ========================================================================= */
void mux_select_voltage(void) {
    // Channel 0 (I/O 0) -> ZMPT101B Voltage Sensor
    MUX_A = 0;
    MUX_B = 0;
    MUX_C = 0;
    delay_ms(5);  // Settling delay after switching
}

void mux_select_current(void) {
    // Channel 1 (I/O 1) -> ACS712 Current Sensor
    MUX_A = 1;
    MUX_B = 0;
    MUX_C = 0;
    delay_ms(5);  // Settling delay after switching
}

unsigned char adc_read(void) {
    unsigned char val;

    ADC_DATA = 0xFF;  // Configure Port 1 as input
    ADC_RD = 1;
    ADC_WR = 0;       // Start conversion (LOW pulse)
    delay_us(10);
    ADC_WR = 1;

    while (ADC_INTR == 1); // Wait until conversion completes (INTR goes LOW)

    ADC_RD = 0;       // Enable ADC output
    delay_us(10);
    val = ADC_DATA;   // Read 8-bit digital value
    ADC_RD = 1;

    return val;
}

/* =========================================================================
 *  MAIN PROGRAM (Matches Flowchart Execution Order)
 * ========================================================================= */
void main(void) {
    unsigned char adc_v, adc_i;
    int diff_i;

    // 1. INITIALIZE SYSTEM (LCD, GSM, I/O ports)
    P0 = 0xFF;
    P1 = 0xFF;
    P2 = 0x00;
    P3 = 0xFF;
    RELAY = 1;   // Start with Load ON (adjust to 0 if Active-LOW relay)

    lcd_init();
    lcd_set_cursor(0, 0);
    lcd_string("Smart Energy EMS");
    lcd_set_cursor(1, 0);
    lcd_string("Initializing... ");

    uart_init();
    gsm_init();
    delay_ms(1000);
    lcd_cmd(0x01);

    // 2. MAIN CONTROL LOOP
    while (1) {
        // Step A: Multiplexer select Voltage sensor -> ADC0804 Read Vt
        mux_select_voltage();
        adc_v = adc_read();

        // Step B: Multiplexer select Current sensor -> ADC0804 Read Ct
        mux_select_current();
        adc_i = adc_read();

        // Step C: Data collection & AT89S52 calculations (V, I, Power, Cost)
        voltage = (float)adc_v * V_CALIB_FACTOR;

        diff_i = (int)adc_i - I_ZERO_OFFSET;
        if (diff_i < 0) diff_i = -diff_i;
        current = (float)diff_i * I_CALIB_FACTOR;

        power = voltage * current;

        // Accumulate energy (kWh) and cost
        energy_kwh += (power * (LOOP_INTERVAL_S / 3600.0f)) / 1000.0f;
        cost = energy_kwh * TARIFF_RATE;

        // Step D: Local Display — Update 16x2 LCD with V, Power, Cost
        lcd_update_display(voltage, power, cost);

        // Step E: GSM/GPRS — Send data to Web Page (V, I, Power, Cost)
        gsm_send_data(voltage, current, power, cost);

        // Step F: Protection Check — Is Power > Predefined Limit?
        if (power > POWER_LIMIT_W) {
            // YES: Turn OFF unnecessary loads via Relay
            RELAY = 0;
            lcd_set_cursor(1, 0);
            lcd_string("OVERLOAD! OFF   ");
        } else {
            // NO: Check received command from Web Page / GSM
            if (strstr((char *)rx_buf, "ON") != NULL) {
                RELAY = 1;  // Set Load ON
                clear_rx_buffer();
            } else if (strstr((char *)rx_buf, "OFF") != NULL) {
                RELAY = 0;  // Set Load OFF
                clear_rx_buffer();
            }
        }

        // Back to start of loop
        delay_ms(500);
    }
}
