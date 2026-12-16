#include <xc.h>
#include "board.h"
#include "settings.h"
#include "admin.h"
#include "coin.h"
#include "buzzer.h"
#include "uart.h"
#include "ui.h"

/*
 * 隱藏的管理者頁面
 *
 *  1. 大廳輸入 admin + Enter（畫面不顯示）→ 登入畫面，輸入密碼（顯示成 *）
 *     密碼錯 3 次、或什麼都沒打直接按 Enter → 回大廳
 *  2. 管理頁面：
 *
 *  +==========================================+
 *  |          * A D M I N   M O D E *         |
 *  +==========================================+
 *  |                                          |
 *  |  > PRICE / PLAY    NT$   10              |   ← 目前選到的那列反白
 *  |    CREDIT          NT$   20              |
 *  |    GAME TIME           30 s              |
 *  |    FREE PLAY          OFF                |
 *  |    XY SPEED             2 ms/step ...    |
 *  |    Z TRAVEL           7.0 s              |
 *  |    SOUND               ON                |
 *  |    XMAS MODE           ON                |
 *  |    CHANGE PASSWORD                       |
 *  |                                          |
 *  |    << BACK TO LOBBY                      |
 *  +==========================================+
 *     W/S or arrows : select     A/D : - / +
 *     0~9 + ENTER : set value    BACKSPACE : clear
 *
 *     input : 25_
 *
 *  密碼存在 PIC 內建 EEPROM（斷電不會不見）：
 *    位址 0     密碼長度（0xFF = 還沒設過 → 用預設密碼 DEFAULT_PASS）
 *    位址 1~8   密碼字元
 *  其他參數斷電後回到 board.h 的預設值
 */

#define DEFAULT_PASS  "1234"
#define PASS_MAX      8
#define PASS_TRIES    3
#define EE_PASS_LEN   0
#define EE_PASS       1

/* ===== 參數本體（預設值在 board.h） ===== */
unsigned char cfg_price    = GAME_PRICE;
unsigned char cfg_time     = GAME_TIME;
unsigned char cfg_free     = 0;
unsigned char cfg_step_ms  = XY_STEP_MS;
unsigned int  cfg_z_travel = Z_TRAVEL_10MS;
unsigned char cfg_sound    = 1;
unsigned char cfg_xmas     = XMAS_MODE;

/* ===== 項目 ===== */
enum { IT_PRICE, IT_CREDIT, IT_TIME, IT_FREE, IT_SPEED, IT_Z, IT_SOUND, IT_XMAS, IT_PASS, IT_BACK, IT_COUNT };

typedef struct {
    const char  *label;
    unsigned int min, max, step;    // IT_Z 的單位是 0.1 秒
} Item_t;

static const Item_t items[IT_COUNT] = {
    { "PRICE / PLAY",     1,  250,  1 },
    { "CREDIT",           0, 9999, 10 },
    { "GAME TIME",        5,   99,  1 },
    { "FREE PLAY",        0,    1,  1 },
    { "XY SPEED",         1,   10,  1 },
    { "Z TRAVEL",        10,  150,  1 },
    { "SOUND",            0,    1,  1 },
    { "XMAS MODE",        0,    1,  1 },
    { "CHANGE PASSWORD",  0,    0,  0 },
    { "<< BACK TO LOBBY", 0,    0,  0 },
};

#define A_TITLE    2
#define A_FIRST    5            // 第一個項目在第 5 列，CHANGE PASSWORD 在第 13 列
#define A_BACK     15           // BACK TO LOBBY
#define A_BOTTOM   17           // 框的下緣
#define A_HELP     18
#define A_INPUT    21
#define W          42           // 框內寬度（跟 ui.c 一樣）
#define LABEL_W    16

#define P_ROW      7            // 登入畫面輸入密碼那一列
#define P_MSG      9

/* 頁面狀態 */
enum { M_LOGIN, M_MENU, M_NEW, M_CONFIRM };
static unsigned char mode = M_LOGIN;
static unsigned char tries = 0;

static unsigned char sel = 0;
static unsigned int  in_val = 0;     // 正在打的數字
static unsigned char in_len = 0;     // 打了幾位數（0 = 沒在打）
static unsigned int  shown_credit;

static char pw[PASS_MAX];            // 正在打的密碼
static unsigned char pw_len = 0;
static char pw_new[PASS_MAX];        // 改密碼時第一次打的
static unsigned char pw_new_len = 0;

/* ================= EEPROM ================= */
static unsigned char ee_read(unsigned char addr) {
    EEADR = addr;
    EECON1bits.EEPGD = 0;            // 資料 EEPROM
    EECON1bits.CFGS  = 0;
    EECON1bits.RD    = 1;
    return EEDATA;
}

static void ee_write(unsigned char addr, unsigned char val) {
    unsigned char gie;
    if (ee_read(addr) == val) return;    // 一樣就不寫，省 EEPROM 壽命
    EEADR  = addr;
    EEDATA = val;
    EECON1bits.EEPGD = 0;
    EECON1bits.CFGS  = 0;
    EECON1bits.WREN  = 1;
    gie = INTCONbits.GIE;
    INTCONbits.GIE = 0;              // 解鎖序列中間不能被中斷
    EECON2 = 0x55;
    EECON2 = 0xAA;
    EECON1bits.WR = 1;
    INTCONbits.GIE = gie;
    while (EECON1bits.WR);           // 一個 byte 約 4 ms
    EECON1bits.WREN = 0;
}

static unsigned char pass_check(void) {
    unsigned char n = ee_read(EE_PASS_LEN);
    unsigned char i;

    if (n == 0 || n > PASS_MAX) {    // 還沒設過：比對預設密碼
        const char *d = DEFAULT_PASS;
        for (i = 0; i < pw_len; i++) if (d[i] != pw[i]) return 0;
        return d[pw_len] == 0;
    }
    if (n != pw_len) return 0;
    for (i = 0; i < n; i++) if (ee_read(EE_PASS + i) != (unsigned char)pw[i]) return 0;
    return 1;
}

static void pass_save(void) {
    unsigned char i;
    for (i = 0; i < pw_new_len; i++) ee_write(EE_PASS + i, (unsigned char)pw_new[i]);
    ee_write(EE_PASS_LEN, pw_new_len);       // 長度最後寫，寫到一半斷電頂多還是舊密碼長度
}

/* ================= 數值讀寫 ================= */
static unsigned int item_get(unsigned char i) {
    switch (i) {
        case IT_PRICE:  return cfg_price;
        case IT_CREDIT: return coin_get_credit();
        case IT_TIME:   return cfg_time;
        case IT_FREE:   return cfg_free;
        case IT_SPEED:  return cfg_step_ms;
        case IT_Z:      return cfg_z_travel / 10;
        case IT_SOUND:  return cfg_sound;
        case IT_XMAS:   return cfg_xmas;
    }
    return 0;
}

static void item_set(unsigned char i, unsigned int v) {
    if (v < items[i].min) v = items[i].min;
    if (v > items[i].max) v = items[i].max;
    switch (i) {
        case IT_PRICE:  cfg_price = (unsigned char)v;   break;
        case IT_CREDIT: coin_set_credit(v);              break;
        case IT_TIME:   cfg_time = (unsigned char)v;    break;
        case IT_FREE:   cfg_free = (unsigned char)v;    break;
        case IT_SPEED:  cfg_step_ms = (unsigned char)v; break;
        case IT_Z:                                       // ISR 會讀，16 位元要關中斷再寫
            INTCONbits.TMR0IE = 0;
            cfg_z_travel = v * 10;
            INTCONbits.TMR0IE = 1;
            break;
        case IT_SOUND:
            cfg_sound = (unsigned char)v;
            if (!cfg_sound) buzzer_stop();
            break;
        case IT_XMAS:   cfg_xmas = (unsigned char)v;    break;
    }
}

static unsigned char is_value(unsigned char i) { return i < IT_PASS; }
static unsigned char is_toggle(unsigned char i) { return is_value(i) && items[i].max == 1; }

/* ================= 畫面 ================= */
static unsigned char str_len(const char *s) {
    unsigned char n = 0;
    while (*s++) n++;
    return n;
}

static unsigned char put_value(unsigned char i) {    // 回傳印了幾個字
    unsigned int v = item_get(i);
    switch (i) {
        case IT_PRICE:
        case IT_CREDIT:
            uart_puts("NT$");
            uart_putu(v, 5);
            return 8;
        case IT_TIME:
            uart_putu(v, 6);
            uart_puts(" s");
            return 8;
        case IT_SPEED:
            uart_putu(v, 6);
            uart_puts(" ms/step");
            return 14;
        case IT_Z:
            uart_putu(v / 10, 4);
            uart_putc('.');
            uart_putc((char)('0' + v % 10));
            uart_puts(" s");
            return 8;
        case IT_FREE:
        case IT_SOUND:
        case IT_XMAS:
            uart_puts(v ? "      ON" : "     OFF");
            return 8;
    }
    return 0;
}

static unsigned char item_row(unsigned char i) {
    if (i == IT_BACK) return A_BACK;
    return A_FIRST + i;
}

static void draw_item(unsigned char i) {
    unsigned char n;
    ansi_goto(item_row(i), 1);
    uart_putc('|');
    uart_puts(i == sel ? "  > " : "    ");
    if (i == sel) ansi_color(i == IT_BACK ? "1;7;33" : "1;7;36");
    uart_puts(items[i].label);
    n = str_len(items[i].label);
    if (is_value(i)) {
        uart_repeat(' ', LABEL_W - n);
        n = LABEL_W + put_value(i);
    }
    ansi_color("0");
    uart_repeat(' ', W - 4 - n);
    uart_putc('|');
}

static void put_stars(unsigned char n) {
    ansi_color("1;33");
    uart_repeat('*', n);
    uart_putc('_');
    ansi_color("0");
}

static void draw_input(void) {
    ansi_goto(A_INPUT, 1);
    ansi_clear_line();
    if (mode == M_NEW) {
        uart_puts("     new password : ");
        put_stars(pw_len);
        uart_puts("   (ENTER = next)");
    } else if (mode == M_CONFIRM) {
        uart_puts("     type again   : ");
        put_stars(pw_len);
    } else if (in_len) {
        uart_puts("     input : ");
        ansi_color("1;33");
        uart_putu(in_val, 0);
        uart_putc('_');
        ansi_color("0");
        if (sel == IT_Z) uart_puts("   (unit 0.1 s, 70 = 7.0 s)");
    } else if (sel == IT_Z) {
        ansi_color("90");
        uart_puts("     how long the claw goes down / up");
        ansi_color("0");
    } else if (sel == IT_SPEED) {
        ansi_color("90");
        uart_puts("     smaller = faster (too small may skip steps)");
        ansi_color("0");
    } else if (sel == IT_XMAS) {
        ansi_color("90");
        uart_puts("     snow + tree in lobby, Jingle Bells BGM");
        ansi_color("0");
    } else if (sel == IT_PASS) {
        ansi_color("90");
        uart_puts("     press ENTER to change (saved in EEPROM)");
        ansi_color("0");
    }
}

static void show_msg(const char *s, const char *color) {    // 輸入列下一列的提示
    ansi_goto(A_INPUT + 1, 1);
    ansi_clear_line();
    if (!s) return;
    ansi_color(color);
    uart_puts("     ");
    uart_puts(s);
    ansi_color("0");
}

static void input_clear(void) { in_val = 0; in_len = 0; draw_input(); }

static void draw_login(void) {
    ansi_cursor(0);
    ansi_color("0");
    ansi_clear();
    ui_box_border(1);
    ui_box_center(A_TITLE, "* A D M I N   L O G I N *", "1;31");
    ui_box_border(3);
    ui_box_row(4, "");
    ui_box_row(5, "");
    ui_box_row(6, "");
    ui_box_row(P_ROW, "     password :");
    ui_box_row(8, "");
    ui_box_row(P_MSG, "");
    ui_box_row(10, "");
    ui_box_border(11);
    ansi_goto(12, 1);
    ansi_color("90");
    uart_puts("     ENTER : login    (empty ENTER = cancel)");
    ansi_color("0");
}

static void login_field(void) {
    ansi_goto(P_ROW, 17);
    put_stars(pw_len);
    uart_repeat(' ', PASS_MAX - pw_len + 1);
}

static void draw_menu(void) {
    unsigned char i;

    sel = 0;
    in_val = 0; in_len = 0;
    shown_credit = coin_get_credit();

    ansi_cursor(0);
    ansi_color("0");
    ansi_clear();
    ui_box_border(1);
    ui_box_center(A_TITLE, "* A D M I N   M O D E *", "1;31");
    ui_box_border(3);
    for (i = 4; i < A_BOTTOM; i++) ui_box_row(i, "");
    ui_box_border(A_BOTTOM);
    for (i = 0; i < IT_COUNT; i++) draw_item(i);

    ansi_goto(A_HELP, 1);
    uart_puts("     W/S or arrows : select     A/D : - / +     M : music on/off");
    ansi_goto(A_HELP + 1, 1);
    uart_puts("     0~9 + ENTER : set value    BACKSPACE : clear");
    ansi_goto(A_HELP + 2, 1);
    ansi_color("90");
    uart_puts("     settings (not password) reset after power off");
    ansi_color("0");
    draw_input();
}

static void select_item(unsigned char i) {
    unsigned char old = sel;
    sel = i;
    draw_item(old);
    draw_item(sel);
    input_clear();
    show_msg(0, "0");
}

static void adjust(signed char dir) {
    unsigned int v, step;
    if (!is_value(sel)) return;
    v = item_get(sel);
    step = items[sel].step;
    if (is_toggle(sel)) v = !v;                                   // 開關：左右都是切換
    else if (dir > 0) v = (v + step > items[sel].max) ? items[sel].max : v + step;
    else              v = (v < items[sel].min + step) ? items[sel].min : v - step;
    item_set(sel, v);
    draw_item(sel);
    input_clear();
}

/* 打密碼共用：可見字元加進去、Backspace 刪一個；回傳 1 = 按了 Enter */
static unsigned char pass_typing(int c) {
    if (c == '\r') return 1;
    if ((c == 0x08 || c == 0x7F) && pw_len) pw_len--;
    else if (c > ' ' && c < 0x7F && pw_len < PASS_MAX) pw[pw_len++] = (char)c;
    return 0;
}

/* ================= 對外介面 ================= */
unsigned char admin_secret(int c) {
    static const char code[] = "admin";
    static unsigned char idx = 0;

    if (idx == 5) {
        idx = 0;
        if (c == '\r' || c == '\n') return 1;
    }
    if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    if (c == code[idx]) { idx++; return 2; }        // 2 = 這個字是 admin 的一部分
    else idx = (c == 'a') ? 1 : 0;
    return (idx == 1) ? 2 : 0;
}

void admin_enter(void) {
    mode = M_LOGIN;
    tries = 0;
    pw_len = 0;
    draw_login();
    login_field();
}

unsigned char admin_key(int c) {
    static unsigned char esc = 0;     // 方向鍵 = ESC [ A/B/C/D

    if (c == '\n') return 0;          // 有些終端機 Enter 會送 \r\n

    /* ----- 登入 ----- */
    if (mode == M_LOGIN) {
        if (!pass_typing(c)) { login_field(); return 0; }
        if (pw_len == 0) return 1;                        // 空的 Enter = 取消
        if (pass_check()) {
            pw_len = 0;
            mode = M_MENU;
            draw_menu();
            return 0;
        }
        pw_len = 0;
        login_field();
        if (++tries >= PASS_TRIES) return 1;              // 錯太多次，回大廳
        ansi_goto(P_MSG, 6);
        ansi_color("1;31");
        uart_puts("wrong password! ");
        uart_putu(PASS_TRIES - tries, 0);
        uart_puts(" try left ");
        ansi_color("0");
        uart_putc('\a');
        return 0;
    }

    /* ----- 改密碼 ----- */
    if (mode == M_NEW || mode == M_CONFIRM) {
        if (!pass_typing(c)) { draw_input(); return 0; }
        if (pw_len == 0) {                                // 空的 Enter = 取消
            mode = M_MENU;
            draw_input();
            show_msg("password not changed", "90");
            return 0;
        }
        if (mode == M_NEW) {
            unsigned char i;
            for (i = 0; i < pw_len; i++) pw_new[i] = pw[i];
            pw_new_len = pw_len;
            pw_len = 0;
            mode = M_CONFIRM;
            draw_input();
            return 0;
        }
        mode = M_MENU;
        if (pw_len == pw_new_len) {
            unsigned char i, same = 1;
            for (i = 0; i < pw_len; i++) if (pw[i] != pw_new[i]) same = 0;
            if (same) {
                pass_save();
                pw_len = 0;
                draw_input();
                show_msg("password saved!", "1;32");
                return 0;
            }
        }
        pw_len = 0;
        draw_input();
        show_msg("not the same, password not changed", "1;31");
        return 0;
    }

    /* ----- 選單 ----- */
    if (esc == 1) { esc = (c == '[' || c == 'O') ? 2 : 0; return 0; }
    if (esc == 2) {
        esc = 0;
        switch (c) {
            case 'A': select_item(sel ? sel - 1 : IT_COUNT - 1); break;
            case 'B': select_item(sel < IT_COUNT - 1 ? sel + 1 : 0); break;
            case 'C': adjust(+1); break;
            case 'D': adjust(-1); break;
        }
        return 0;
    }

    switch (c) {
        case 0x1B: esc = 1; break;
        case 'w': case 'W': select_item(sel ? sel - 1 : IT_COUNT - 1); break;
        case 's': case 'S': select_item(sel < IT_COUNT - 1 ? sel + 1 : 0); break;
        case 'd': case 'D': case '+': case '=': adjust(+1); break;
        case 'a': case 'A': case '-': adjust(-1); break;
        case 'm': case 'M': buzzer_toggle_mute(); break;  // 靜音（打密碼時 M 還是密碼字元）
        case 0x08: case 0x7F: input_clear(); break;      // Backspace
        case '\r':
            if (sel == IT_BACK) return 1;
            if (sel == IT_PASS) {
                show_msg(0, "0");
                pw_len = 0;
                mode = M_NEW;
                draw_input();
            } else if (in_len) {
                item_set(sel, in_val);
                draw_item(sel);
                input_clear();
            } else if (is_toggle(sel)) {
                adjust(+1);                               // 開關項目按 Enter 也能切換
            }
            break;
        default:
            if (c >= '0' && c <= '9' && is_value(sel) && in_len < 4) {
                in_val = in_val * 10 + (unsigned char)(c - '0');
                in_len++;
                draw_input();
            }
            break;
    }
    return 0;
}

void admin_task(void) {
    if (mode != M_MENU) return;
    if (coin_get_credit() != shown_credit) {      // 管理頁面裡投幣也照樣入帳
        shown_credit = coin_get_credit();
        draw_item(IT_CREDIT);
    }
}
