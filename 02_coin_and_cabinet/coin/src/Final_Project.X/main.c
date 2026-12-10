#include <xc.h>
#include "coin.h"
#include "tm1637.h"

#pragma config OSC = INTIO67
#pragma config WDT = OFF
#pragma config LVP = OFF
#pragma config MCLRE = OFF
#pragma config PBADEN = OFF

#define _XTAL_FREQ 500000
// Tcy = 4/500kHz = 8 us；10 ms / 8 us = 1250；65536 - 1250 = 64286 = 0xFB1E
#define TICK_PRELOAD ((unsigned int)(65536UL - (_XTAL_FREQ / 4 / 100)))
#define GAME_PRICE 10

void __interrupt() isr(void) {
    coin_isr();

    if (INTCONbits.TMR0IE && INTCONbits.TMR0IF) {
        TMR0H = TICK_PRELOAD >> 8;      // 先 H 後 L
        TMR0L = TICK_PRELOAD & 0xFF;
        INTCONbits.TMR0IF = 0;
        coin_tick();
    }
}

static void timer0_init(void) {
    T0CONbits.T08BIT = 0;       // 16-bit
    T0CONbits.T0CS   = 0;       // 內部時脈
    T0CONbits.PSA    = 1;       // 不用 prescaler
    TMR0H = TICK_PRELOAD >> 8;
    TMR0L = TICK_PRELOAD & 0xFF;
    INTCONbits.TMR0IF = 0;
    INTCONbits.TMR0IE = 1;
    T0CONbits.TMR0ON  = 1;
}

static void uart_init(void) {
    TRISCbits.TRISC6 = 1;
    TRISCbits.TRISC7 = 1;
    TXSTAbits.SYNC = 0;
    TXSTAbits.BRGH = 1;
    BAUDCONbits.BRG16 = 1;
    SPBRGH = 0;
    SPBRG = 12;                 // 500000/(4*9600) - 1 = 12.02
    RCSTAbits.SPEN = 1;
    TXSTAbits.TXEN = 1;
    RCSTAbits.CREN = 1;
}

static void put_char(char c) {
    while (!PIR1bits.TXIF);
    TXREG = c;
}

static void put_str(const char *s) {
    while (*s) put_char(*s++);
}

static void put_uint(unsigned int n) {
    char buf[5];
    unsigned char i = 0;
    do {
        buf[i++] = (char)('0' + n % 10);
        n /= 10;
    } while (n);
    while (i) put_char(buf[--i]);
}

// UART 除錯訊息：各面額枚數與總金額
static void show_status(void) {
    put_str("1:");     put_uint(coin_get_count(0));
    put_str("  5:");   put_uint(coin_get_count(1));
    put_str("  10:");  put_uint(coin_get_count(2));
    put_str("  50:");  put_uint(coin_get_count(3));
    put_str("  total=");
    put_uint(coin_get_credit());
    put_str("\r\n");
}

void main(void) {
    unsigned int shown = 0;

    OSCCONbits.IRCF = 0b011;    // 500 kHz
    ADCON1 = 0x0F;              // 全部數位

    uart_init();
    __delay_ms(200);            // 等感測器通電穩定
    tm1637_init();
    tm1637_show_number(0);
    coin_init();
    timer0_init();
    INTCONbits.GIE = 1;         // 最後才開（這些中斷都不需要 PEIE）

    put_str("coin ready, s = start\r\n");

    while (1) {
        coin_task();
        if (coin_get_credit() != shown) {
            shown = coin_get_credit();
            tm1637_show_number(shown);   // 7 段顯示器
            show_status();
        }

        if (RCSTAbits.OERR) {   // overrun 要重開 CREN
            RCSTAbits.CREN = 0;
            RCSTAbits.CREN = 1;
        }
        if (PIR1bits.RCIF) {
            if (RCREG == 's') {          // 開始一局：扣 10 元
                if (coin_spend(GAME_PRICE)) put_str("start\r\n");
                else put_str("not enough\r\n");
            }
        }
    }
}
