#include <xc.h>
#include "board.h"
#include "xy.h"
#include "settings.h"      // cfg_step_ms：最快每步間隔（預設 XY_STEP_MS）

/*
 * XY 平台：由 01_xy_platform/xy_plateform.X/test.c 搬過來
 * 移動、加速、長按判斷都照原本的寫法，差別只有：
 *   - 主迴圈拆成 xy_update()，一次走一步，讓 main 可以同時處理投幣與倒數
 *   - 回原點 (h) 也改成一次走一步，倒數時間到可以馬上停
 *   - 不再自己印 UART，畫面交給 ui.c
 *
 * 座標：原點 (0,0) = 出口洞口上方（左前）；X 往右 +、Y 往裡面 +
 * 待機位置 (PARK_X, PARK_Y) = 最裡面靠左，開機時假設平台就停在這裡
 * 一局流程：待機位置出發 → 夾取 → xy_home() 到洞口丟球 → xy_park() 回待機位置
 */

/* ===== 速度參數 ===== */
#define START_MS    10     // 起步間隔
#define RAMP_EVERY  4      // 每走幾步間隔減 1 ms
#define HOLD_FIRST  600    // 第一次按下後持續走多久（ms），蓋過鍵盤連發前的空檔
#define HOLD_REPEAT 150    // 連發期間每收到一次按鍵延長多久（ms）

/* ===== 待機位置（從洞口量過去的步數，實測後填） =====
 * 量法：把平台推到洞口上方 → 開一局按 Z 設原點 → 開到最裡面靠左 → 看畫面上的 POS
 */
#define PARK_X      0      // 洞口往右幾步（洞口就在最左邊的話填 0）
#define PARK_Y      -7873      // 洞口往裡面幾步  ← 量完填這裡

/* ===== 方向定義 ===== */
#define Y_UP     (+1)
#define Y_DOWN   (-1)
#define X_LEFT   (+1)
#define X_RIGHT  (-1)

static const unsigned char seq[4]  = {0b0011, 0b0110, 0b1100, 0b1001};
static const unsigned char seqR[4] = {0b1100, 0b0110, 0b0011, 0b1001};
static unsigned char xi = 0, yi = 0;
static int x_pos = 0, y_pos = 0;        // 相對原點走了幾步

static signed char xdir = 0, ydir = 0;
static unsigned int xhold = 0, yhold = 0;
static unsigned char cur_ms = START_MS, ramp_cnt = 0;
static unsigned char was_moving = 0;

static unsigned char homing = 0;        // 1 = 正在走向目標點（洞口或待機位置）
static int tx = 0, ty = 0;              // 目標點
static unsigned char home_ms = START_MS, home_cnt = 0;

/* ===== 馬達 ===== */
static void x_step(signed char dir) {           // X：RA0~RA3
    xi = (xi + dir) & 3;
    LATA = (LATA & 0xF0) | seq[xi];
}
static void y_step(signed char dir) {           // Y：RD0~3 / RD4~7（B 馬達反向）
    yi = (yi + dir) & 3;
    LATD = seq[yi] | (seqR[yi] << 4);
}
static void x_off(void) { LATA &= 0xF0; }
static void y_off(void) { LATD = 0x00; }
static void motors_off(void) { x_off(); y_off(); }

static void wait_ms(unsigned char ms) { while (ms--) __delay_ms(1); }

static unsigned int dec_hold(unsigned int h, unsigned char ms) { return (h > ms) ? (h - ms) : 0; }

/* ===== 按鍵 ===== */
static void press_x(signed char d) {
    if (xdir == d && xhold) xhold = HOLD_REPEAT;
    else { xdir = d; xhold = HOLD_FIRST; cur_ms = START_MS; }
}
static void press_y(signed char d) {
    if (ydir == d && yhold) yhold = HOLD_REPEAT;
    else { ydir = d; yhold = HOLD_FIRST; cur_ms = START_MS; }
}
static void stop_all(void) { xhold = yhold = 0; xdir = ydir = 0; }

void xy_key(unsigned char c) {
    static unsigned char esc = 0;     // 方向鍵 = ESC [ A/B/C/D

    if (homing) {                     // 回原點時只接受空白鍵取消
        if (c == ' ') { homing = 0; motors_off(); }
        return;
    }
    if (esc == 1) { esc = (c == '[' || c == 'O') ? 2 : 0; return; }
    if (esc == 2) {
        esc = 0;
        switch (c) {
            case 'A': press_y(Y_UP);    break;
            case 'B': press_y(Y_DOWN);  break;
            case 'C': press_x(X_RIGHT); break;
            case 'D': press_x(X_LEFT);  break;
        }
        return;
    }
    switch (c) {
        case 0x1B: esc = 1; break;
        case 'w': case 'W': press_y(Y_UP);    break;
        case 's': case 'S': press_y(Y_DOWN);  break;
        case 'd': case 'D': press_x(X_RIGHT); break;
        case 'a': case 'A': press_x(X_LEFT);  break;
        case ' ': stop_all(); break;
        case 'h': case 'H': xy_home(); break;
        case 'z': case 'Z': x_pos = y_pos = 0; break;
    }
}

/* ===== 對外介面 ===== */
void xy_init(void) {
    TRISA = 0xF0; LATA = 0;
    TRISD = 0x00; LATD = 0;
    x_pos = PARK_X; y_pos = PARK_Y;     // 開機時平台停在待機位置
}

void xy_stop(void) {
    stop_all();
    homing = 0;
    motors_off();
    was_moving = 0;
    cur_ms = START_MS; ramp_cnt = 0;
}

static void go_to(int x, int y) {
    stop_all();
    tx = x; ty = y;
    homing = 1; home_ms = START_MS; home_cnt = 0;
}

void xy_home(void) { go_to(0, 0); }
void xy_park(void) { go_to(PARK_X, PARK_Y); }

int xy_x(void) { return x_pos; }
int xy_y(void) { return y_pos; }

unsigned char xy_is_homing(void) { return homing; }

unsigned char xy_dir(void) {
    unsigned char d = DIR_IDLE;
    if (homing) return DIR_HOME;
    if (xhold) d |= (xdir == X_RIGHT) ? DIR_RIGHT : DIR_LEFT;
    if (yhold) d |= (ydir == Y_UP)    ? DIR_UP    : DIR_DOWN;
    return d;
}

void xy_update(void) {
    /* 走向目標點：X、Y 同時走，一樣有加速 */
    if (homing) {
        if (x_pos == tx && y_pos == ty) { homing = 0; motors_off(); return; }
        if (x_pos > tx)      { x_step(X_LEFT);  x_pos--; }
        else if (x_pos < tx) { x_step(X_RIGHT); x_pos++; }
        if (y_pos > ty)      { y_step(Y_DOWN);  y_pos--; }
        else if (y_pos < ty) { y_step(Y_UP);    y_pos++; }
        wait_ms(home_ms);
        if (++home_cnt >= RAMP_EVERY) { home_cnt = 0; if (home_ms > cfg_step_ms) home_ms--; }
        return;
    }

    unsigned char moved = 0;
    if (xhold) { x_step(xdir); x_pos += (xdir == X_RIGHT) ? 1 : -1; moved = 1; }
    if (yhold) { y_step(ydir); y_pos += (ydir == Y_UP)    ? 1 : -1; moved = 1; }

    if (moved) {
        wait_ms(cur_ms);
        xhold = dec_hold(xhold, cur_ms);
        yhold = dec_hold(yhold, cur_ms);
        if (!xhold) { xdir = 0; x_off(); }
        if (!yhold) { ydir = 0; y_off(); }
        if (++ramp_cnt >= RAMP_EVERY) { ramp_cnt = 0; if (cur_ms > cfg_step_ms) cur_ms--; }
        was_moving = 1;
    } else {
        if (was_moving) { motors_off(); was_moving = 0; }
        xdir = ydir = 0;
        cur_ms = START_MS; ramp_cnt = 0;
        __delay_ms(1);
    }
}
