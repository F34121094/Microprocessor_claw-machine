/*
 * 夾娃娃機整合版：投幣機 + XY 平台 + Z 軸 + 爪子 + 蜂鳴器（全部在同一顆 PIC18F4520）
 *
 *  流程
 *    LOBBY   投幣大廳：顯示各面額枚數與總額，按 P 扣 cfg_price 元開始（S 在遊戲中是往下，所以開始鍵用 P）
 *            （Q/E、O/C 可以手動測試 Z 軸與爪子）
 *    READY   開場 3、2、1、GO!（不能操作）
 *    PLAY    倒數 cfg_time 秒，WASD / 方向鍵移動 XY，G 或 Enter 夾取；時間到自動夾取
 *    GRAB    自動夾取：爪子張開 → 下降 → 合起 → 上升
 *    RETURN  XY 回到原點（出口上方）
 *    DROP    爪子張開放娃娃 → 合起
 *    PARK    XY 回待機位置（最裡面靠左），下一局從這裡開始
 *    OVER    顯示 GAME OVER，2 秒後回大廳
 *    ADMIN   隱藏的管理者頁面：大廳輸入 admin + Enter，再輸入密碼（見 admin.c）
 *
 *  M 鍵在每個畫面都能靜音 / 取消靜音（打密碼的時候除外，那時 M 是密碼字元）
 *
 *  Timer0 每 10 ms 中斷一次：投幣防重複計算、遊戲倒數、畫面計時、爪子流程、音符長度都靠它，
 *  所以就算主迴圈在等步進馬達，這些也都是準的
 */
#include <xc.h>
#include "board.h"
#include "coin.h"
#include "tm1637.h"
#include "uart.h"
#include "xy.h"
#include "ui.h"
#include "claw.h"
#include "servo.h"
#include "buzzer.h"
#include "settings.h"
#include "admin.h"
#include "snow.h"

#pragma config OSC = INTIO67
#pragma config WDT = OFF
#pragma config LVP = OFF
#pragma config MCLRE = OFF
#pragma config PBADEN = OFF
#pragma config CCP2MX = PORTBE      // CCP2（爪子）從 RB3 輸出，RC1 留給 TM1637

// Tcy = 4 / 8 MHz = 0.5 us；10 ms / 0.5 us = 20000；65536 - 20000 = 45536
#define TICK_PRELOAD ((unsigned int)(65536UL - (_XTAL_FREQ / 4 / 100)))

#define READY_STEP  50      // 開場倒數每個數字 0.5 秒（單位 10 ms）
#define OVER_WAIT   200     // GAME OVER 畫面停 2 秒
#define BLINK_STEP  50      // 開始提示每 0.5 秒閃一次

enum { ST_LOBBY, ST_READY, ST_PLAY, ST_GRAB, ST_RETURN, ST_DROP, ST_PARK, ST_OVER, ST_ADMIN };

/* ===== ISR 與 main 共用（都是 8 位元，讀寫不會被切一半） ===== */
static volatile unsigned char wait10 = 0;   // 通用計時器：main 設定，ISR 每 10 ms 減 1
static volatile unsigned char snow10 = 0;   // 下雪動畫計時
static volatile unsigned char game_on = 0;  // 1 = 正在倒數
static volatile unsigned char game_sec = 0; // 剩幾秒
static volatile unsigned char game_sub = 0; // 1 秒裡的第幾個 10 ms

void __interrupt() isr(void) {
    buzzer_isr();                       // 最頻繁（每秒上千次），放最前面
    servo_isr();
    coin_isr();
    uart_isr();

    if (INTCONbits.TMR0IE && INTCONbits.TMR0IF) {
        TMR0H = TICK_PRELOAD >> 8;      // 先 H 後 L
        TMR0L = TICK_PRELOAD & 0xFF;
        INTCONbits.TMR0IF = 0;

        coin_tick();
        claw_tick();
        buzzer_tick();
        if (wait10) wait10--;
        if (snow10) snow10--;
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

static unsigned char is_mute_key(int c) { return c == 'M' || c == 'm'; }

/* 丟掉不能操作時收到的按鍵，但 M（靜音）在每個畫面都有效 */
static void flush_keys(void) {
    int c;
    while ((c = uart_get()) >= 0)
        if (is_mute_key(c)) buzzer_toggle_mute();
}

/* 開始夾取：停止倒數與 XY，爪子開始自動流程 */
static unsigned char start_grab(unsigned char timeup) {
    game_on = 0;
    xy_stop();
    claw_grab();
    ui_game_grab(timeup);
    flush_keys();
    return ST_GRAB;
}

void main(void) {
    unsigned char state = ST_LOBBY;
    unsigned char ready_n = 0;          // 開場倒數到幾
    unsigned char shown_sec = 0;
    unsigned char shown_dir = 0xFF;
    unsigned int  shown_credit = 0;
    int shown_x = 0x7FFF, shown_y = 0x7FFF;
    int c;

    OSCCON = 0b01110010;        // 內部振盪器 8 MHz
    while (!OSCCONbits.IOFS);   // 等振盪器穩定
    ADCON1 = 0x0F;              // 全部數位

    xy_init();
    uart_init();
    buzzer_init();
    claw_init();
    __delay_ms(200);            // 等感測器通電穩定
    tm1637_init();
    tm1637_show_number(0);
    coin_init();
    timer0_init();

    RCONbits.IPEN = 0;          // 不分優先權
    INTCONbits.PEIE = 1;        // UART、CCP、Timer2 中斷需要
    INTCONbits.GIE = 1;         // 最後才開

    ui_lobby_draw();

    while (1) {
        coin_task();            // 遊戲中投幣也照樣入帳

        switch (state) {

        /* ---------- 投幣大廳 ---------- */
        case ST_LOBBY:
            if (coin_get_credit() != shown_credit) {
                if (coin_get_credit() > shown_credit) buzzer_play(SONG_COIN, false);
                shown_credit = coin_get_credit();
                tm1637_show_number(shown_credit);
                ui_lobby_update();
            }
            if (wait10 == 0) {
                wait10 = BLINK_STEP;
                ui_lobby_blink();
            }
            if (cfg_sound && !buzzer_is_playing())  // 待機音樂（投幣音效放完也會接回來）
                buzzer_play(SONG_IDLE, true);
            if (cfg_xmas && snow10 == 0) {      // 聖誕節模式：下雪
                snow10 = SNOW_STEP;
                snow_tick();
            }
            while ((c = uart_get()) >= 0) {
                unsigned char sec = admin_secret(c);
                if (sec == 1) {                 // 隱藏彩蛋：admin + Enter
                    admin_enter();
                    state = ST_ADMIN;
                    break;
                }
                if (sec != 2 && is_mute_key(c)) {   // 打 admin 時的 m 不算靜音
                    buzzer_toggle_mute();
                } else if (c == 'P' || c == 'p') {     // P = Play
                    if (cfg_free || coin_spend(cfg_price)) {
                        buzzer_stop();          // 開場倒數安靜，GO! 再放遊戲音樂
                        shown_credit = coin_get_credit();
                        ui_game_draw();
                        ui_game_time(cfg_time);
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
                } else if (c == 'Q' || c == 'q') {      // 以下為測試 / 校正用
                    claw_z_manual(-1);
                } else if (c == 'E' || c == 'e') {
                    claw_z_manual(+1);
                } else if (c == 'O' || c == 'o') {
                    claw_open();
                } else if (c == 'C' || c == 'c') {
                    claw_close();
                }
            }
            break;

        /* ---------- 開場 3、2、1、GO! ---------- */
        case ST_READY:
            flush_keys();                    // 這段時間按鍵不算
            if (wait10 == 0) {
                if (ready_n) {
                    ready_n--;
                    ui_game_ready(ready_n);     // 0 = GO!
                    tm1637_show_number(ready_n ? ready_n : cfg_time);
                    wait10 = READY_STEP;
                }
                if (ready_n == 0) {             // GO! 一出現就開始計時
                    shown_sec = cfg_time;
                    shown_dir = DIR_IDLE;
                    game_sub = 0;
                    game_sec = cfg_time;
                    game_on = 1;
                    shown_x = shown_y = 0x7FFF;  // 讓位置馬上畫一次
                    buzzer_play(cfg_xmas ? SONG_XMAS : SONG_BGM, true);
                    state = ST_PLAY;
                }
            }
            break;

        /* ---------- 遊戲中 ---------- */
        case ST_PLAY:
            while ((c = uart_get()) >= 0) {
                if (is_mute_key(c)) {
                    buzzer_toggle_mute();
                    continue;
                }
                if (c == 'G' || c == 'g' || c == '\r') {
                    state = start_grab(0);
                    break;
                }
                xy_key((unsigned char)c);
            }
            if (state != ST_PLAY) break;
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
            if (!shown_dir && (xy_x() != shown_x || xy_y() != shown_y)) {   // 停下來才更新，不拖慢馬達
                shown_x = xy_x();
                shown_y = xy_y();
                ui_game_pos(shown_x, shown_y);
            }
            if (game_sec == 0) {                // 時間到：自動夾取
                state = start_grab(1);
            }
            break;

        /* ---------- 夾取中（爪子流程在 Timer0 中斷裡跑） ---------- */
        case ST_GRAB:
            flush_keys();
            if (!claw_busy()) {
                xy_home();
                ui_game_return();
                state = ST_RETURN;
            }
            break;

        /* ---------- 送回原點 ---------- */
        case ST_RETURN:
            flush_keys();
            xy_update();                        // 回原點，一次走一步
            if (!xy_is_homing()) {
                claw_drop();
                buzzer_play(SONG_WIN, false);
                state = ST_DROP;
            }
            break;

        /* ---------- 放娃娃 ---------- */
        case ST_DROP:
            flush_keys();
            if (!claw_busy()) {
                xy_park();
                ui_game_park();
                state = ST_PARK;
            }
            break;

        /* ---------- 回待機位置（最裡面靠左） ---------- */
        case ST_PARK:
            flush_keys();
            xy_update();
            if (!xy_is_homing()) {
                ui_game_over();
                wait10 = OVER_WAIT;
                state = ST_OVER;
            }
            break;

        /* ---------- 管理者頁面 ---------- */
        case ST_ADMIN:
            admin_task();
            while ((c = uart_get()) >= 0) {
                if (admin_key(c)) {             // 選了 BACK TO LOBBY（或登入取消 / 失敗）
                    flush_keys();
                    shown_credit = coin_get_credit();
                    tm1637_show_number(shown_credit);
                    ui_lobby_draw();
                    wait10 = BLINK_STEP;
                    state = ST_LOBBY;
                    break;
                }
            }
            break;

        /* ---------- GAME OVER ---------- */
        case ST_OVER:
            flush_keys();                    // 丟掉還在連發的按鍵，避免 's' 直接開下一局
            if (wait10 == 0) {
                flush_keys();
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
