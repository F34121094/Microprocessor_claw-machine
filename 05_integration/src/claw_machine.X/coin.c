#include <xc.h>
#include "coin.h"

// DO：RB0 = 1元、RB1 = 5元、RB2 = 10元、RB4 = 50元；偵測到硬幣時 DO = 0
#define LOCK_TICKS 10      // 硬幣離開滿 10 x 10 ms = 100 ms 才解鎖

static const unsigned char value[COIN_TYPES] = {1, 5, 10, 50};

static volatile unsigned char hit[COIN_TYPES];   // 只有 ISR 寫
static volatile unsigned char lock[COIN_TYPES] =
    {LOCK_TICKS, LOCK_TICKS, LOCK_TICKS, LOCK_TICKS};  // 開機先鎖 100 ms
static unsigned char done[COIN_TYPES];           // 只有 main 寫
static unsigned int  credit = 0;                 // 只有 main 讀寫

#define COIN_HIT(i) do {                                   \
        if (lock[i] == 0) { hit[i]++; lock[i] = LOCK_TICKS; } \
    } while (0)

#define COIN_UNLOCK(i, pin) do {                           \
        if (lock[i]) {                                     \
            if ((pin) == 0) lock[i] = LOCK_TICKS;          \
            else lock[i]--;                                \
        }                                                  \
    } while (0)

void coin_init(void) {
    volatile unsigned char dummy;

    TRISBbits.TRISB0 = 1;
    TRISBbits.TRISB1 = 1;
    TRISBbits.TRISB2 = 1;
    TRISBbits.TRISB4 = 1;
    INTCON2bits.RBPU = 0;          // PORTB 弱上拉：鬆脫或空接的腳不會亂跳

    INTCON2bits.INTEDG0 = 0;       // 下降緣
    INTCON2bits.INTEDG1 = 0;
    INTCON2bits.INTEDG2 = 0;

    INTCONbits.INT0IF  = 0;
    INTCON3bits.INT1IF = 0;
    INTCON3bits.INT2IF = 0;
    dummy = PORTB;                 // 先讀 PORTB，RBIF 才清得掉
    (void)dummy;
    INTCONbits.RBIF = 0;

    INTCONbits.INT0IE  = 1;
    INTCON3bits.INT1IE = 1;
    INTCON3bits.INT2IE = 1;
    INTCONbits.RBIE    = 1;
}

void coin_isr(void) {
    if (INTCONbits.INT0IE && INTCONbits.INT0IF) {
        INTCONbits.INT0IF = 0;
        COIN_HIT(0);
    }
    if (INTCON3bits.INT1IE && INTCON3bits.INT1IF) {
        INTCON3bits.INT1IF = 0;
        COIN_HIT(1);
    }
    if (INTCON3bits.INT2IE && INTCON3bits.INT2IF) {
        INTCON3bits.INT2IF = 0;
        COIN_HIT(2);
    }
    if (INTCONbits.RBIE && INTCONbits.RBIF) {
        unsigned char b = PORTB;   // 讀 PORTB 解除 mismatch
        INTCONbits.RBIF = 0;
        if ((b & 0x10) == 0) COIN_HIT(3);   // 上升、下降都會進來，只算 RB4 = 0
    }
}

void coin_tick(void) {
    COIN_UNLOCK(0, PORTBbits.RB0);
    COIN_UNLOCK(1, PORTBbits.RB1);
    COIN_UNLOCK(2, PORTBbits.RB2);
    COIN_UNLOCK(3, PORTBbits.RB4);
}

void coin_task(void) {
    unsigned char i;
    for (i = 0; i < COIN_TYPES; i++) {
        while (done[i] != hit[i]) {    // ISR 記到、main 還沒入帳的硬幣
            done[i]++;
            credit += value[i];
        }
    }
}

unsigned int coin_get_credit(void) { return credit; }

unsigned char coin_get_count(unsigned char i) { return done[i]; }

void coin_set_credit(unsigned int v) { credit = v; }

unsigned char coin_spend(unsigned int price) {
    if (credit < price) return 0;
    credit -= price;
    return 1;
}
