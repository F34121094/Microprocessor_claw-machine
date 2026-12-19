#include <xc.h>
#include "board.h"
#include "uart.h"
#include "coin.h"
#include "xy.h"
#include "ui.h"
#include "settings.h"
#include "snow.h"

/*
 * 畫面寬 44 欄：第 1 欄 '|'、第 2~43 欄內容、第 44 欄 '|'
 *
 *  投幣大廳                                  遊戲畫面
 *  +==========================================+  +==========================================+
 *  |      * C L A W   M A C H I N E *         |  |               GAME  ON !                 |
 *  +==========================================+  +==========================================+
 *  |                                          |  |                                          |
 *  |     NT$ 1    x   2    << +1 !            |  |   TIME LEFT :  27 s                      |
 *  |     NT$ 5    x   0                       |  |   [###########################...]       |
 *  |     NT$10    x   1                       |  |                                          |
 *  |     NT$50    x   0                       |  |   DIRECTION :  ^> UP-RIGHT               |
 *  |     ---------------------                |  |                                          |
 *  |     TOTAL   NT$  12                      |  +==========================================+
 *  |                                          |     W A S D / arrow keys : move   Q E Z C : diagonal
 *  +==========================================+     G / ENTER : grab !
 *                                                   SPACE : stop   H : home   O : set origin
 *          >> [ press "P" to start! ] <<
 *               ready! 1 play(s) left
 */

#define W 42                    // 框內寬度

/* ---- 大廳的位置 ---- */
#define L_TITLE     2
#define L_COIN      5           // 第 5~8 列：1、5、10、50 元
#define L_TOTAL     10
#define L_PROMPT    14
#define L_HINT      15
#define L_VAL_COL   18          // 數值從第 18 欄開始
#define L_MARK_COL  24          // "<< +10 !" 的位置
#define L_MARK_W    10

/* ---- 遊戲畫面的位置 ---- */
#define G_TITLE     2
#define G_TIME      5
#define G_BAR       6
#define G_DIR       8
#define G_POS       9
#define G_VAL_COL   17
#define G_BAR_COL   5           // '[' 的位置
#define G_DIR_W     16
#define BAR_W       30          // 進度條格數
#define G_MSG       15

static const unsigned char coin_value[COIN_TYPES] = {1, 5, 10, 50};

static unsigned char shown_cnt[COIN_TYPES];
static unsigned int  shown_credit;
static signed char   marked_row = -1;   // 目前哪一列有 "<< +N !"
static unsigned char blink = 0;

/* ================= 小工具 ================= */

static unsigned char str_len(const char *s) {
    unsigned char n = 0;
    while (*s++) n++;
    return n;
}

static void box_border(unsigned char row) {
    ansi_goto(row, 1);
    uart_putc('+');
    uart_repeat('=', W);
    uart_putc('+');
}

static void box_row(unsigned char row, const char *s) {        // 靠左
    ansi_goto(row, 1);
    uart_putc('|');
    uart_puts(s);
    uart_repeat(' ', W - str_len(s));
    uart_putc('|');
}

static void box_center(unsigned char row, const char *s, const char *color) {   // 置中
    unsigned char n = str_len(s);
    unsigned char left = (W - n) / 2;
    ansi_goto(row, 1);
    uart_putc('|');
    uart_repeat(' ', left);
    ansi_color(color);
    uart_puts(s);
    ansi_color("0");
    uart_repeat(' ', W - n - left);
    uart_putc('|');
}

void ui_box_border(unsigned char row) { box_border(row); }
void ui_box_row(unsigned char row, const char *s) { box_row(row, s); }
void ui_box_center(unsigned char row, const char *s, const char *color) { box_center(row, s, color); }

static unsigned char can_play(void) { return cfg_free || coin_get_credit() >= cfg_price; }

/* ================= 投幣大廳 ================= */

static void lobby_count(unsigned char i) {
    ansi_goto(L_COIN + i, L_VAL_COL);
    ansi_color("1;36");
    uart_putu(coin_get_count(i), 3);
    ansi_color("0");
}

static void lobby_mark(signed char i, unsigned char add) {
    if (marked_row >= 0) {                       // 先擦掉上一個提示
        ansi_goto(L_COIN + marked_row, L_MARK_COL);
        uart_repeat(' ', L_MARK_W);
    }
    marked_row = i;
    if (i < 0) return;
    ansi_goto(L_COIN + i, L_MARK_COL);
    ansi_color("1;35");
    uart_puts("<< +");
    uart_putu(add, 0);
    uart_puts(" !");
    ansi_color("0");
}

static void lobby_total(void) {
    ansi_goto(L_TOTAL, L_VAL_COL);
    ansi_color("1;32");
    uart_putu(coin_get_credit(), 4);
    ansi_color("0");
}

static void lobby_hint(void) {
    unsigned int c = coin_get_credit();
    ansi_goto(L_HINT, 1);
    ansi_clear_line();
    if (cfg_free) {
        ansi_color("1;35");
        uart_puts("         ~ FREE PLAY ~");
        ansi_color("0");
    } else if (c < cfg_price) {
        uart_puts("         insert NT$");
        uart_putu(cfg_price - c, 0);
        uart_puts(" more to play");
    } else {
        uart_puts("         ready! ");
        uart_putu(c / cfg_price, 0);
        uart_puts(" play(s) left");
    }
}

static void lobby_prompt(void) {
    ansi_goto(L_PROMPT, 1);
    ansi_clear_line();
    uart_repeat(' ', 8);
    if (!can_play()) {                           // 錢不夠：灰色、不閃
        ansi_color("90");
        uart_puts("   [ press \"P\" to start! ]   ");
    } else if (blink) {
        ansi_color("1;33");
        uart_puts(">> [ press \"P\" to start! ] <<");
    } else {
        ansi_color("33");
        uart_puts("   [ press \"P\" to start! ]   ");
    }
    ansi_color("0");
}

/* 聖誕樹：畫在大廳框裡右邊空的地方（第 4~8 列、第 36~42 欄） */
#define TREE_ROW  4
#define TREE_COL  36
static void xmas_tree(void) {
    static const char * const tree[5] = {
        "   *   ",
        "  /o\\  ",
        " /o*o\\ ",
        "/*o*o*\\",
        "  |_|  ",
    };
    unsigned char r;
    const char *p;
    for (r = 0; r < 5; r++) {
        ansi_goto(TREE_ROW + r, TREE_COL);
        for (p = tree[r]; *p; p++) {
            if (r == 0 || *p == '*') ansi_color("1;33");          // 星星、亮片
            else if (*p == 'o')      ansi_color("1;31");          // 紅色吊飾
            else if (r == 4)         ansi_color("33");            // 樹幹
            else                     ansi_color("1;32");          // 樹
            uart_putc(*p);
        }
    }
    ansi_color("0");
}

void ui_lobby_draw(void) {
    unsigned char i;

    ansi_cursor(0);
    ansi_color("0");
    ansi_clear();
    box_border(1);
    if (cfg_xmas) box_center(L_TITLE, "* M E R R Y   X M A S *", "1;31");
    else          box_center(L_TITLE, "* C L A W   M A C H I N E *", "1;33");
    box_border(3);
    box_row(4, "");
    box_row(L_COIN + 0, "     NT$ 1    x");
    box_row(L_COIN + 1, "     NT$ 5    x");
    box_row(L_COIN + 2, "     NT$10    x");
    box_row(L_COIN + 3, "     NT$50    x");
    box_row(9,          "     ---------------------");
    box_row(L_TOTAL,    "     TOTAL   NT$");
    box_row(11, "");
    box_border(12);
    ansi_goto(L_PROMPT + 2, 1);
    if (cfg_free) {
        uart_puts("    FREE PLAY");
    } else {
        uart_puts("    1 play = NT$");
        uart_putu(cfg_price, 0);
    }
    uart_puts(" / ");
    uart_putu(cfg_time, 0);
    uart_puts(" sec   R : redraw   M : music on/off");
    ansi_goto(L_PROMPT + 3, 1);
    ansi_color("90");
    uart_puts("    test : Q/E Z down/up   O/C claw open/close");
    ansi_color("0");

    for (i = 0; i < COIN_TYPES; i++) {
        shown_cnt[i] = coin_get_count(i);
        lobby_count(i);
    }
    shown_credit = coin_get_credit();
    marked_row = -1;
    lobby_total();
    lobby_prompt();
    lobby_hint();

    if (cfg_xmas) {
        xmas_tree();
        snow_start();
    }
}

void ui_lobby_update(void) {
    unsigned char i;
    signed char last = -1;
    unsigned char add = 0;

    for (i = 0; i < COIN_TYPES; i++) {
        unsigned char n = coin_get_count(i);
        if (n != shown_cnt[i]) {
            shown_cnt[i] = n;
            lobby_count(i);
            last = (signed char)i;
            add = coin_value[i];
        }
    }
    if (last >= 0) lobby_mark(last, add);

    if (coin_get_credit() != shown_credit) {
        if (shown_credit < cfg_price && coin_get_credit() >= cfg_price)
            uart_putc('\a');                     // 夠玩了，叮一聲
        shown_credit = coin_get_credit();
        lobby_total();
        lobby_prompt();
        lobby_hint();
    }
}

void ui_lobby_blink(void) {
    blink = !blink;
    if (can_play()) lobby_prompt();
}

void ui_lobby_not_enough(void) {
    ansi_goto(L_HINT, 1);
    ansi_clear_line();
    ansi_color("1;31");
    uart_puts("      not enough money! insert NT$");
    uart_putu(cfg_price - coin_get_credit(), 0);
    uart_puts(" more");
    ansi_color("0");
    uart_putc('\a');
}

/* ================= 遊戲畫面 ================= */

void ui_game_draw(void) {
    ansi_cursor(0);
    ansi_color("0");
    ansi_clear();
    box_border(1);
    box_center(G_TITLE, "", "0");
    box_border(3);
    box_row(4, "");
    box_row(G_TIME, "   TIME LEFT :");
    box_row(G_BAR, "");
    box_row(7, "");
    box_row(G_DIR, "   DIRECTION :");
    box_row(G_POS, "   POS (X,Y) :");
    box_border(10);
    ansi_goto(11, 1);
    uart_puts("     W A S D / arrow keys : move   Q E Z C : diagonal");
    ansi_goto(12, 1);
    uart_puts("     G / ENTER : grab !");
    ansi_goto(13, 1);
    uart_puts("     SPACE : stop   H : home   O : set origin");
    ansi_goto(14, 1);
    uart_puts("     M : music on/off");
}

void ui_game_ready(unsigned char n) {
    if (n) {
        char s[] = "GET READY ...  ?";
        s[15] = (char)('0' + n);
        box_center(G_TITLE, s, "1;33");
    } else {
        box_center(G_TITLE, "G O  !  !  !", "1;32");
    }
}

void ui_game_time(unsigned char sec) {
    const char *color = (sec > 10) ? "1;32" : (sec > 5) ? "1;33" : "1;31";
    unsigned char i;

    if (sec == cfg_time - 1) box_center(G_TITLE, "GAME  ON !", "1;36");    // GO! 只停留一秒

    ansi_goto(G_TIME, G_VAL_COL);
    ansi_color(color);
    uart_putu(sec, 3);
    ansi_color("0");
    uart_puts(" s");

    ansi_goto(G_BAR, G_BAR_COL);
    uart_putc('[');
    ansi_color(color);
    for (i = 0; i < BAR_W; i++)                  // 不管一局幾秒，進度條都是 BAR_W 格
        uart_putc((unsigned int)i * cfg_time < (unsigned int)sec * BAR_W ? '#' : '.');
    ansi_color("0");
    uart_putc(']');

    if (sec <= 5 && sec) uart_putc('\a');        // 最後 5 秒每秒叮一聲
}

void ui_game_dir(unsigned char dir) {
    const char *s;
    switch (dir) {
        case DIR_UP:               s = "^  UP";        break;
        case DIR_DOWN:             s = "v  DOWN";      break;
        case DIR_LEFT:             s = "<  LEFT";      break;
        case DIR_RIGHT:            s = ">  RIGHT";     break;
        case DIR_UP | DIR_LEFT:    s = "^< UP-LEFT";   break;
        case DIR_UP | DIR_RIGHT:   s = "^> UP-RIGHT";  break;
        case DIR_DOWN | DIR_LEFT:  s = "v< DOWN-LEFT"; break;
        case DIR_DOWN | DIR_RIGHT: s = "v> DOWN-RIGHT"; break;
        case DIR_HOME:             s = "@  HOMING..."; break;
        default:                   s = "idle";         break;
    }
    ansi_goto(G_DIR, G_VAL_COL);
    ansi_color(dir == DIR_IDLE ? "90" : "1;36");
    uart_puts(s);
    ansi_color("0");
    uart_repeat(' ', G_DIR_W - str_len(s));      // 蓋掉比較長的舊字
}

static void game_status(const char *s) {          // 方向那一列改成顯示目前動作
    ansi_goto(G_DIR, G_VAL_COL);
    ansi_color("1;35");
    uart_puts(s);
    ansi_color("0");
    uart_repeat(' ', G_DIR_W - str_len(s));
}

void ui_game_grab(unsigned char timeup) {
    if (timeup) box_center(G_TITLE, "TIME UP !  auto grab ...", "1;31");
    else        box_center(G_TITLE, "G R A B  !  !  !", "1;35");
    game_status("v  GRABBING...");
}

void ui_game_return(void) {
    box_center(G_TITLE, "RETURNING ...", "1;36");
    game_status("@  RETURNING...");
}

void ui_game_park(void) {
    box_center(G_TITLE, "BACK TO START ...", "1;36");
    game_status("@  PARKING...");
}

static void put_int(int v) {
    if (v < 0) { uart_putc('-'); v = -v; }
    uart_putu((unsigned int)v, 0);
}

void ui_game_pos(int x, int y) {
    ansi_goto(G_POS, G_VAL_COL);
    ansi_color("90");
    uart_putc('(');
    put_int(x);
    uart_puts(", ");
    put_int(y);
    uart_putc(')');
    ansi_color("0");
    uart_puts("      ");                          // 蓋掉比較長的舊值
}

void ui_game_over(void) {
    box_center(G_TITLE, "G A M E   O V E R", "1;31");
    ansi_goto(G_DIR, G_VAL_COL);
    uart_repeat(' ', G_DIR_W);
    ansi_goto(G_DIR, G_VAL_COL);
    uart_puts("--");
    ansi_goto(G_MSG, 1);
    ansi_color("1;31");
    uart_puts(cfg_xmas ? "        MERRY CHRISTMAS! thanks for playing!"
                       : "        GAME OVER - thanks for playing!");
    ansi_color("0");
    ansi_goto(G_MSG + 1, 1);
    uart_puts("        back to lobby ...");
    uart_putc('\a');
}
