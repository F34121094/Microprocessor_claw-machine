/*
 * Claw machine - UART control test (PIC18F4520, XC8, internal 8 MHz)
 * (Comments are in English so they survive any MPLAB file encoding.)
 *
 * ---------------- Wiring ----------------
 *  X axis ULN2003 : IN1 RA0 (pin 2), IN2 RA1 (pin 3), IN3 RA2 (pin 4), IN4 RA3 (pin 5)
 *  Y axis ULN2003 : IN1 RD4 (pin 27), IN2 RD5 (pin 28), IN3 RD6 (pin 29), IN4 RD7 (pin 30)
 *                   (purple, black, white, gray)
 *  Z servo (360)  : RC2 / CCP1 (pin 17)
 *  Claw servo     : RC1 / CCP2 (pin 16)
 *  UART (TTL)     : PIC RC6/TX (pin 25) -> TTL RX
 *                   PIC RC7/RX (pin 26) -> TTL TX
 *                   GND <-> GND
 *  9600 baud, 8 data bits, no parity, 1 stop bit
 *
 * ---------------- Keys (PC terminal) ----------------
 *   W / S : Y forward / back        A / D : X left / right
 *   Q / E : Z down / up             SPACE : stop everything
 *   O     : claw open               C     : claw close
 *   G     : auto grab (open -> down -> close -> up)
 *   P     : print X/Y position (steps)
 *   ?     : print help
 *  Holding a key keeps moving (terminal auto-repeat);
 *  releasing it stops after HOLD_MS.
 */

#include <xc.h>
#include <stdint.h>

#pragma config OSC = INTIO67
#pragma config FCMEN = OFF
#pragma config IESO = OFF
#pragma config PWRT = ON
#pragma config BOREN = SBORDIS
#pragma config BORV = 3
#pragma config WDT = OFF
#pragma config MCLRE = OFF
#pragma config PBADEN = OFF
#pragma config LVP = OFF
#pragma config XINST = OFF
#pragma config CCP2MX = PORTC   // CCP2 output on RC1

#define _XTAL_FREQ 8000000UL

/* ================= Settings you may tune ================= */
#define STEP_PERIOD_MS   2  // stepper: one half-step every N ms (bigger = slower)
#define HOLD_MS          500    // keep moving this long after the last key
#define X_INVERT         0      // set 1 if X moves the wrong way
#define Y_INVERT         0      // set 1 if Y moves the wrong way

#define Z_STOP_US        1500   // 360 servo: stop (adjust if it creeps)
#define Z_DOWN_US        1200   // direction A = down
#define Z_UP_US          1800   // direction B = up
#define Z_TRAVEL_S       5      // auto grab: seconds to go down / up

#define CLAW_OPEN_DUTY   60
#define CLAW_CLOSE_DUTY  79
#define CLAW_WAIT_MS     1000
#define CLAW_STEP_MS     50     // claw speed: ms per duty step (0 = jump)
#define DUTY_UNIT_US     32     // 20000 / (4 x (PR2 + 1)), PR2 = 155

/* ================= Servo (CCP compare) ================= */
#define PERIOD_US  20000
#define MIN_US     500
#define MAX_US     2600
#define CH_Z       1
#define CH_CLAW    2

static volatile uint16_t high1 = 3000, next1 = 0;   // CCP1, unit 0.5 us
static volatile uint16_t high2 = 3000, next2 = 0;   // CCP2
static uint8_t claw_duty = CLAW_CLOSE_DUTY;

/* ================= Steppers ================= */
static const uint8_t SEQ[8] = {0x01,0x03,0x02,0x06,0x04,0x0C,0x08,0x09};

static volatile int8_t   x_dir = 0, y_dir = 0;     // -1, 0, +1
static volatile uint16_t x_hold = 0, y_hold = 0, z_hold = 0;
static volatile int16_t  x_pos = 0, y_pos = 0;     // position in steps
static volatile uint8_t  xi = 0, yi = 0, step_tick = 0;
static uint8_t z_moving = 0;

/* ================= UART receive ================= */
static volatile uint8_t rx_char = 0, rx_flag = 0;

/* ---------- low-level outputs ---------- */
static void x_out(uint8_t p) { LATA = (uint8_t)((LATA & 0xF0) | (p & 0x0F)); }
static void y_out(uint8_t p) { LATD = (uint8_t)((LATD & 0x0F) | (uint8_t)(p << 4)); }

/* ---------- servo helpers ---------- */
static void servo_set_us(uint8_t ch, uint16_t us)
{
    if (us < MIN_US) us = MIN_US;
    if (us > MAX_US) us = MAX_US;
    if (ch == CH_Z) { PIE1bits.CCP1IE = 0; high1 = us * 2; PIE1bits.CCP1IE = 1; }
    else            { PIE2bits.CCP2IE = 0; high2 = us * 2; PIE2bits.CCP2IE = 1; }
}

static uint16_t tmr1_now(void)
{
    return (uint16_t)(TMR1L | ((uint16_t)TMR1H << 8));   // read L first (RD16 mode)
}

/* ================= Interrupt ================= */
void __interrupt() isr(void)
{
    /* CCP1: Z servo pulse */
    if (PIE1bits.CCP1IE && PIR1bits.CCP1IF) {
        PIR1bits.CCP1IF = 0;
        if ((CCP1CON & 0x0F) == 0x08) { CCP1CON = (CCP1CON & 0xF0) | 0x09; next1 += high1; }
        else { CCP1CON = (CCP1CON & 0xF0) | 0x08; next1 += (uint16_t)(PERIOD_US * 2) - high1; }
        CCPR1H = (uint8_t)(next1 >> 8);
        CCPR1L = (uint8_t)(next1 & 0xFF);
    }

    /* CCP2: claw servo pulse */
    if (PIE2bits.CCP2IE && PIR2bits.CCP2IF) {
        PIR2bits.CCP2IF = 0;
        if ((CCP2CON & 0x0F) == 0x08) { CCP2CON = (CCP2CON & 0xF0) | 0x09; next2 += high2; }
        else { CCP2CON = (CCP2CON & 0xF0) | 0x08; next2 += (uint16_t)(PERIOD_US * 2) - high2; }
        CCPR2H = (uint8_t)(next2 >> 8);
        CCPR2L = (uint8_t)(next2 & 0xFF);
    }

    /* Timer0: 1 ms tick -> steppers + hold timers */
    if (INTCONbits.TMR0IE && INTCONbits.TMR0IF) {
        TMR0L = 6;                      // 250 counts x 4 us = 1 ms
        INTCONbits.TMR0IF = 0;

        if (x_hold) x_hold--; else x_dir = 0;
        if (y_hold) y_hold--; else y_dir = 0;
        if (z_hold) z_hold--;

        if (++step_tick >= STEP_PERIOD_MS) {
            step_tick = 0;
            if (x_dir) {
                int8_t d = X_INVERT ? -x_dir : x_dir;
                xi = (uint8_t)(xi + d) & 7;
                x_out(SEQ[xi]);
                x_pos += x_dir;
            } else {
                x_out(0);               // coils off when idle
            }
            if (y_dir) {
                int8_t d = Y_INVERT ? -y_dir : y_dir;
                yi = (uint8_t)(yi + d) & 7;
                y_out(SEQ[yi]);
                y_pos += y_dir;
            } else {
                y_out(0);
            }
        }
    }

    /* UART receive */
    if (PIE1bits.RCIE && PIR1bits.RCIF) {
        if (RCSTAbits.OERR) { RCSTAbits.CREN = 0; RCSTAbits.CREN = 1; }
        rx_char = RCREG;                // reading clears RCIF
        rx_flag = 1;
    }
}

/* ================= Claw ================= */
static void claw_release(void)
{
    PIE2bits.CCP2IE = 0;
    CCP2CON = 0x00;
    LATCbits.LATC1 = 0;
}

static void claw_attach(void)
{
    next2 = tmr1_now() + 200;
    CCPR2H = (uint8_t)(next2 >> 8);
    CCPR2L = (uint8_t)(next2 & 0xFF);
    CCP2CON = 0x08;
    PIR2bits.CCP2IF = 0;
    PIE2bits.CCP2IE = 1;
}

static void claw_set_duty(uint8_t duty)
{
    servo_set_us(CH_CLAW, (uint16_t)duty * DUTY_UNIT_US);
}

static void claw_move_to(uint8_t target)
{
    while (claw_duty != target) {
        if (claw_duty < target) claw_duty++; else claw_duty--;
        claw_set_duty(claw_duty);
#if CLAW_STEP_MS > 0
        __delay_ms(CLAW_STEP_MS);
#endif
    }
}

static void claw_open(void)
{
    claw_attach();
    claw_set_duty(claw_duty);
    __delay_ms(100);
    claw_move_to(CLAW_OPEN_DUTY);
    __delay_ms(CLAW_WAIT_MS);
    claw_release();
}

static void claw_close(void)
{
    claw_attach();
    claw_set_duty(claw_duty);
    __delay_ms(100);
    claw_move_to(CLAW_CLOSE_DUTY);
    __delay_ms(500);
    claw_release();
}

/* ================= Motion commands ================= */
static void move_x(int8_t d)
{
   
}

static void move_y(int8_t d)
{
 
}

static void move_z(uint16_t us)
{
    servo_set_us(CH_Z, us);
    INTCONbits.TMR0IE = 0; z_hold = HOLD_MS; INTCONbits.TMR0IE = 1;
    z_moving = 1;
}

static void stop_all(void)
{
    INTCONbits.TMR0IE = 0;
    x_hold = 0; y_hold = 0; z_hold = 0;
    x_dir = 0;  y_dir = 0;
    INTCONbits.TMR0IE = 1;
    servo_set_us(CH_Z, Z_STOP_US);
    z_moving = 0;
}

static void wait_s(uint8_t s)
{
    while (s--) __delay_ms(1000);
}

/* open -> down -> close -> up (blocking, XY stopped) */
static void auto_grab(void)
{
    stop_all();
    uart_puts("Auto grab...\r\n");
    claw_open();
    servo_set_us(CH_Z, Z_DOWN_US); wait_s(Z_TRAVEL_S);
    servo_set_us(CH_Z, Z_STOP_US); __delay_ms(300);
    claw_close();
    servo_set_us(CH_Z, Z_UP_US);   wait_s(Z_TRAVEL_S);
    servo_set_us(CH_Z, Z_STOP_US);
    rx_flag = 0;                       // ignore keys pressed during the sequence
    uart_puts("Done\r\n");
}

/* ================= Init ================= */
static void init(void)
{
    OSCCON = 0x72;                      // internal 8 MHz
    while (!OSCCONbits.IOFS);
    ADCON1 = 0x0F;                      // all digital (RA0~RA3 used by X axis)

    /* steppers */
    TRISA &= 0xF0;  x_out(0);           // RA0~RA3 output
    TRISD &= 0x0F;  y_out(0);           // RD4~RD7 output

    /* servos */
    TRISCbits.TRISC2 = 0;
    TRISCbits.TRISC1 = 0;
    T1CON = 0x81;                       // Timer1: 0.5 us per count, 16-bit
    T3CONbits.T3CCP1 = 0;               // CCP1 and CCP2 use Timer1
    T3CONbits.T3CCP2 = 0;

    uint16_t now = tmr1_now();
    next1 = now + 200;
    CCPR1H = (uint8_t)(next1 >> 8); CCPR1L = (uint8_t)(next1 & 0xFF);
    CCP1CON = 0x08;
    next2 = now + 200 + 10000;          // offset 5 ms from CCP1
    CCPR2H = (uint8_t)(next2 >> 8); CCPR2L = (uint8_t)(next2 & 0xFF);
    CCP2CON = 0x08;
    PIR1bits.CCP1IF = 0; PIR2bits.CCP2IF = 0;
    PIE1bits.CCP1IE = 1; PIE2bits.CCP2IE = 1;

    /* Timer0: 8-bit, prescaler 1:8 -> 4 us per count, reload 6 -> 1 ms */
    T0CON = 0b11000010;
    TMR0L = 6;
    INTCONbits.TMR0IF = 0;
    INTCONbits.TMR0IE = 1;

    uart_init();

    INTCONbits.PEIE = 1;
    INTCONbits.GIE = 1;
}

/* ================= Main ================= */
void main(void)
{
    init();
    servo_set_us(CH_Z, Z_STOP_US);
    claw_duty = CLAW_CLOSE_DUTY;
    claw_set_duty(claw_duty);
    __delay_ms(1000);
    claw_release();

    print_help();

    while (1) {
        /* stop Z when its key is released */
        if (z_moving) {
            uint16_t h;
            INTCONbits.TMR0IE = 0; h = z_hold; INTCONbits.TMR0IE = 1;
            if (h == 0) { servo_set_us(CH_Z, Z_STOP_US); z_moving = 0; }
        }

        if (!rx_flag) continue;
        char c = (char)rx_char;
        rx_flag = 0;
        if (c >= 'A' && c <= 'Z') c = (char)(c + 32);   // to lower case

        switch (c) {
            
            case 'q': move_z(Z_DOWN_US); break;
            case 'e': move_z(Z_UP_US);   break;
           
            default: break;
        }
    }
}