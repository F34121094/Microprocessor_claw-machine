#include <xc.h>
#include "uart.h"
#include "snow.h"

/*
 * 9600 bps 一秒只能送約 960 個字，每移動一片雪要送約 18 個字（移游標 + 擦掉 + 移游標 + 畫）
 * 10 片、一半慢速，每 0.25 秒平均動 7~8 片 → 約一半的頻寬，大廳其他畫面更新不會卡
 */
#define SNOW_COL0   47      // 下雪區最左欄（大廳框在第 1~44 欄）
#define SNOW_COLS   30
#define SNOW_ROWS   12      // 第 1~12 列下雪（第 14、15 列是大廳提示，會被整行清掉）
#define GROUND_ROW  13
#define N_FLAKE     10

static unsigned char f_row[N_FLAKE];
static unsigned char f_col[N_FLAKE];
static unsigned char f_slow[N_FLAKE];   // 1 = 遠的雪：每兩次才動一格
static unsigned char frame = 0;
static unsigned int  rnd = 0xACE1;

static unsigned char rand8(void) {      // xorshift，夠亂就好
    rnd ^= rnd << 7;
    rnd ^= rnd >> 9;
    rnd ^= rnd << 8;
    return (unsigned char)rnd;
}

static unsigned char rand_col(void) { return SNOW_COL0 + rand8() % SNOW_COLS; }

static void draw_flake(unsigned char i, char ch) {
    ansi_goto(f_row[i], f_col[i]);
    uart_putc(ch);
}

static char flake_char(unsigned char i) { return f_slow[i] ? '.' : '*'; }

void snow_start(void) {
    unsigned char i;

    rnd ^= TMR0L;                       // 每次開始的樣子不一樣
    if (rnd == 0) rnd = 0xACE1;

    ansi_goto(GROUND_ROW, SNOW_COL0);   // 積雪
    ansi_color("1;37");
    uart_repeat('~', SNOW_COLS);

    for (i = 0; i < N_FLAKE; i++) {
        f_row[i]  = 1 + rand8() % SNOW_ROWS;
        f_col[i]  = rand_col();
        f_slow[i] = i & 1;
        draw_flake(i, flake_char(i));
    }
    ansi_color("0");
}

void snow_tick(void) {
    unsigned char i, r;

    frame++;
    ansi_color("1;37");
    for (i = 0; i < N_FLAKE; i++) {
        if (f_slow[i] && (frame & 1)) continue;

        draw_flake(i, ' ');                             // 擦掉舊的
        if (++f_row[i] > SNOW_ROWS) {                   // 掉到地上：從最上面重新出現
            f_row[i] = 1;
            f_col[i] = rand_col();
        } else {
            r = rand8() & 7;                            // 偶爾左右飄一格
            if (r == 0 && f_col[i] > SNOW_COL0) f_col[i]--;
            else if (r == 1 && f_col[i] < SNOW_COL0 + SNOW_COLS - 1) f_col[i]++;
        }
        draw_flake(i, flake_char(i));
    }
    ansi_color("0");
}
