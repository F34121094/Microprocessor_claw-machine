/*
 * 夾娃娃機整合版：投幣機 + XY 平台
 *
 *  流程
 *    LOBBY  投幣大廳：顯示各面額枚數與總額，按 S 扣 GAME_PRICE 元開始
 *    READY  開場 3、2、1、GO!（不能操作）
 *    PLAY   倒數 GAME_TIME 秒，可以用 WASD / 方向鍵移動 XY 平台
 *    OVER   時間到：馬達停止斷電、顯示 GAME OVER，2 秒後回大廳
 *
 *  Timer0 每 10 ms 中斷一次：投幣防重複計算、遊戲倒數、畫面計時都靠它，
 *  所以就算主迴圈在等步進馬達，倒數也是準的
 */
#include <xc.h>
#include "board.h"
#include "coin.h"
#include "tm1637.h"
#include "uart.h"
#include "xy.h"
#include "ui.h"

#pragma config OSC = INTIO67
#pragma config WDT = OFF
#pragma config LVP = OFF
#pragma config MCLRE = OFF
#pragma config PBADEN = OFF

// Tcy = 4 / 4 MHz = 1 us；10 ms / 1 us = 10000；65536 - 10000 = 55536
#define TICK_PRELOAD ((unsigned int)(65536UL - (_XTAL_FREQ / 4 / 100)))

#define READY_STEP  50      // 開場倒數每個數字 0.5 秒（單位 10 ms）
#define OVER_WAIT   200     // GAME OVER 畫面停 2 秒
#define BLINK_STEP  50      // 開始提示每 0.5 秒閃一次

enum { ST_LOBBY, ST_READY, ST_PLAY, ST_OVER };

/* ===== ISR 與 main 共用（都是 8 位元，讀寫不會被切一半） ===== */
static volatile unsigned char wait10 = 0;   // 通用計時器：main 設定，ISR 每 10 ms 減 1
static volatile unsigned char game_on = 0;  // 1 = 正在倒數
static volatile unsigned char game_sec = 0; // 剩幾秒
static volatile unsigned char game_sub = 0; // 1 秒裡的第幾個 10 ms

void __interrupt() isr(void) {
    coin_isr();
    uart_isr();

    if (INTCONbits.TMR0IE && INTCONbits.TMR0IF) {
        TMR0H = TICK_PRELOAD >> 8;      // 先 H 後 L
        TMR0L = TICK_PRELOAD & 0xFF;
        INTCONbits.TMR0IF = 0;

        coin_tick();
        if (wait10) wait10--;
        if (game_on && ++game_sub >= 100) {
            game_sub = 0;
            if (game_sec) game_sec--;
        }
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

void main(void) {
    unsigned char state = ST_LOBBY;
    unsigned char ready_n = 0;          // 開場倒數到幾
    unsigned char shown_sec = 0;
    unsigned char shown_dir = 0xFF;
    unsigned int  shown_credit = 0;
    int c;

    OSCCON = 0b01100010;        // 內部振盪器 4 MHz
    ADCON1 = 0x0F;              // 全部數位

    xy_init();
    uart_init();
    __delay_ms(200);            // 等感測器通電穩定
    tm1637_init();
    tm1637_show_number(0);
    coin_init();
    timer0_init();

    RCONbits.IPEN = 0;          // 不分優先權
    INTCONbits.PEIE = 1;        // UART 中斷需要
    INTCONbits.GIE = 1;         // 最後才開

    ui_lobby_draw();

    while (1) {
        coin_task();            // 遊戲中投幣也照樣入帳

        switch (state) {

        /* ---------- 投幣大廳 ---------- */
        case ST_LOBBY:
            if (coin_get_credit() != shown_credit) {
                shown_credit = coin_get_credit();
                tm1637_show_number(shown_credit);
                ui_lobby_update();
            }
            if (wait10 == 0) {
                wait10 = BLINK_STEP;
                ui_lobby_blink();
            }
            while ((c = uart_get()) >= 0) {
                if (c == 'S' || c == 's') {
                    if (coin_spend(GAME_PRICE)) {
                        shown_credit = coin_get_credit();
                        ui_game_draw();
                        ui_game_time(GAME_TIME);
                        ui_game_dir(DIR_IDLE);
                        ready_n = 3;
                        ui_game_ready(ready_n);
                        tm1637_show_number(ready_n);
                        wait10 = READY_STEP;
                        state = ST_READY;
                        break;
                    }
                    ui_lobby_not_enough();
                } else if (c == 'R' || c == 'r') {
                    ui_lobby_draw();
                }
            }
            break;

        /* ---------- 開場 3、2、1、GO! ---------- */
        case ST_READY:
            uart_flush_rx();                    // 這段時間按鍵不算
            if (wait10 == 0) {
                if (ready_n) {
                    ready_n--;
                    ui_game_ready(ready_n);     // 0 = GO!
                    tm1637_show_number(ready_n ? ready_n : GAME_TIME);
                    wait10 = READY_STEP;
                }
                if (ready_n == 0) {             // GO! 一出現就開始計時
                    shown_sec = GAME_TIME;
                    shown_dir = DIR_IDLE;
                    game_sub = 0;
                    game_sec = GAME_TIME;
                    game_on = 1;
                    state = ST_PLAY;
                }
            }
            break;

        /* ---------- 遊戲中 ---------- */
        case ST_PLAY:
            while ((c = uart_get()) >= 0) xy_key((unsigned char)c);
            xy_update();                        // 最多走一步

            if (game_sec != shown_sec) {
                shown_sec = game_sec;
                ui_game_time(shown_sec);
                tm1637_show_number(shown_sec);
            }
            if (xy_dir() != shown_dir) {
                shown_dir = xy_dir();
                ui_game_dir(shown_dir);
            }
            if (game_sec == 0) {                // 時間到：立刻停，不能再操作
                game_on = 0;
                xy_stop();
                ui_game_over();
                wait10 = OVER_WAIT;
                state = ST_OVER;
            }
            break;

        /* ---------- GAME OVER ---------- */
        case ST_OVER:
            uart_flush_rx();                    // 丟掉還在連發的按鍵，避免 's' 直接開下一局
            if (wait10 == 0) {
                uart_flush_rx();
                shown_credit = coin_get_credit();
                tm1637_show_number(shown_credit);
                ui_lobby_draw();
                wait10 = BLINK_STEP;
                state = ST_LOBBY;
            }
            break;
        }
    }
}
