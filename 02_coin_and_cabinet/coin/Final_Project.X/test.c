#include <xc.h>

#pragma config OSC = INTIO67    // 內部振盪器
#pragma config WDT = OFF        // 關閉看門狗
#pragma config PBADEN = OFF     // RB0~RB4 開機為數位腳
#pragma config LVP = OFF        // 關閉低電壓燒錄
#pragma config MCLRE = OFF      // 關閉外部 reset

#define _XTAL_FREQ 500000
// 每 10 ms 一個 tick：Timer0 16-bit、不分頻，Tcy = 8 us → 數 1250 下
#define TICK_PRELOAD  (unsigned int)(65536UL - (_XTAL_FREQ / 4 / 100))

/*
 * TCRT5000 投幣計數測試
 *   接線：模組 VCC → 5V、GND → PIC 的 GND（共地）、DO → RB0（INT0）
 *   LED：RD0~RD3 用二進位顯示投了幾枚（最多 15，之後回到 0）
 *   模組偵測到硬幣時 DO = 0（若你的模組相反，把 COIN_PRESENT 改成 1、INTEDG0 改成 1）
 */
#define COIN_PRESENT  0

volatile unsigned char cnt  = 0;    // 投幣數
volatile unsigned char lock = 10;   // >0 時不計數；開機先鎖住 100 ms

void __interrupt() isr(void) {
    // ===== INT0：硬幣出現（下降緣）=====
    if (INTCONbits.INT0IE && INTCONbits.INT0IF) {
        INTCONbits.INT0IF = 0;
        if (lock == 0) {            // 沒鎖住 → 算一枚
            cnt++;
            LATD = cnt & 0x0F;
            lock = 10;
        }
    }

    // ===== Timer0：每 10 ms =====
    if (INTCONbits.TMR0IE && INTCONbits.TMR0IF) {
        TMR0H = TICK_PRELOAD >> 8;
        TMR0L = TICK_PRELOAD & 0xFF;
        INTCONbits.TMR0IF = 0;

        if (lock) {
            if (PORTBbits.RB0 == COIN_PRESENT) lock = 10;   // 硬幣還在範圍內 → 重新計時
            else lock--;                                   // 已離開 → 倒數 100 ms 後解鎖
        }
    }
}

void timer0_init(void) {
    T0CONbits.T08BIT = 0;       // 16-bit
    T0CONbits.T0CS   = 0;       // 內部時脈
    T0CONbits.PSA    = 1;       // 不用 prescaler
    TMR0H = TICK_PRELOAD >> 8;
    TMR0L = TICK_PRELOAD & 0xFF;
    INTCONbits.TMR0IF = 0;
    INTCONbits.TMR0IE = 1;
    T0CONbits.TMR0ON  = 1;
}

void main(void) {
    OSCCONbits.IRCF = 0b011;    // 500 kHz
    ADCON1 = 0x0F;              // 全部數位

    TRISBbits.TRISB0 = 1;       // RB0 輸入（感測器 DO）
    TRISD = 0xF0;               // RD0~RD3 輸出（LED）
    LATD  = 0x00;

    __delay_ms(200);            // 等感測器通電穩定

    timer0_init();

    INTCON2bits.INTEDG0 = 0;    // 下降緣觸發：DO 1 → 0 = 硬幣出現
    INTCONbits.INT0IF = 0;      // 清掉開機時可能殘留的旗標
    INTCONbits.INT0IE = 1;

    INTCONbits.GIE = 1;         // 最後才開總開關

    while (1) {
        // 全部交給中斷處理
    }
}