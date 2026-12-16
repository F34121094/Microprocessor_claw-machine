#include <xc.h>
#include "board.h"
#include "servo.h"

/*
 * 由「z方向_爪子開合」的程式搬過來，做法相同：
 *   Timer1 不除頻：8 MHz / 4 = 2 MHz → 0.5 us 一格，20 ms = 40000 格（16 位元放得下）
 *   比較模式 1000：符合時腳位拉高；1001：符合時腳位拉低
 *   每次比較中斷就切換模式，並把下一次比較點往後加「高電位時間」或「剩下的低電位時間」
 * 唯一的改變：爪子從 RC1 改到 RB3（RC1 是 TM1637 的 DIO）
 */
#define PERIOD_US  20000U
#define MIN_US     500
#define MAX_US     2600
#define TICKS_PER_US  2         // 0.5 us 一格

static volatile uint16_t high1 = 1500 * TICKS_PER_US, next1 = 0;   // CCP1：Z 軸
static volatile uint16_t high2 = 1500 * TICKS_PER_US, next2 = 0;   // CCP2：爪子

static uint16_t tmr1_now(void) {
    uint8_t l = TMR1L;                      // 先讀 L，H 會被鎖住（RD16 模式）
    return (uint16_t)(l | ((uint16_t)TMR1H << 8));
}

void servo_init(void) {
    TRISCbits.TRISC2 = 0;  LATCbits.LATC2 = 0;
    TRISBbits.TRISB3 = 0;  LATBbits.LATB3 = 0;

    T1CON = 0x81;                           // RD16、1:1、內部時脈、啟動
    T3CONbits.T3CCP1 = 0;                   // CCP1、CCP2 都用 Timer1
    T3CONbits.T3CCP2 = 0;

    next1 = tmr1_now() + 200;
    CCPR1H = (uint8_t)(next1 >> 8);
    CCPR1L = (uint8_t)(next1 & 0xFF);
    CCP1CON = 0x08;
    PIR1bits.CCP1IF = 0;
    PIE1bits.CCP1IE = 1;

    CCP2CON = 0x00;                         // 爪子平常不送脈波，要動時才 attach
    PIR2bits.CCP2IF = 0;
    PIE2bits.CCP2IE = 0;
}

void servo_isr(void) {
    if (PIE1bits.CCP1IE && PIR1bits.CCP1IF) {
        PIR1bits.CCP1IF = 0;
        if ((CCP1CON & 0x0F) == 0x08) { CCP1CON = (CCP1CON & 0xF0) | 0x09; next1 += high1; }
        else { CCP1CON = (CCP1CON & 0xF0) | 0x08; next1 += (uint16_t)(PERIOD_US * TICKS_PER_US) - high1; }
        CCPR1H = (uint8_t)(next1 >> 8);
        CCPR1L = (uint8_t)(next1 & 0xFF);
    }
    if (PIE2bits.CCP2IE && PIR2bits.CCP2IF) {
        PIR2bits.CCP2IF = 0;
        if ((CCP2CON & 0x0F) == 0x08) { CCP2CON = (CCP2CON & 0xF0) | 0x09; next2 += high2; }
        else { CCP2CON = (CCP2CON & 0xF0) | 0x08; next2 += (uint16_t)(PERIOD_US * TICKS_PER_US) - high2; }
        CCPR2H = (uint8_t)(next2 >> 8);
        CCPR2L = (uint8_t)(next2 & 0xFF);
    }
}

void servo_set_us(uint8_t ch, uint16_t us) {
    uint8_t gie = INTCONbits.GIE;           // 16 位元寫入不能被 ISR 切一半
    if (us < MIN_US) us = MIN_US;
    if (us > MAX_US) us = MAX_US;
    INTCONbits.GIE = 0;
    if (ch == CH_Z) high1 = us * TICKS_PER_US;
    else            high2 = us * TICKS_PER_US;
    INTCONbits.GIE = gie;
}

void servo_claw_attach(void) {
    uint8_t gie = INTCONbits.GIE;
    INTCONbits.GIE = 0;
    next2 = tmr1_now() + 200;
    CCPR2H = (uint8_t)(next2 >> 8);
    CCPR2L = (uint8_t)(next2 & 0xFF);
    CCP2CON = 0x08;
    PIR2bits.CCP2IF = 0;
    PIE2bits.CCP2IE = 1;
    INTCONbits.GIE = gie;
}

void servo_claw_release(void) {
    PIE2bits.CCP2IE = 0;
    CCP2CON = 0x00;
    LATBbits.LATB3 = 0;
}
