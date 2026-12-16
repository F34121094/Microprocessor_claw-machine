#ifndef UI_H
#define UI_H

/*
 * UART 終端機畫面（需要支援 ANSI 的終端機：PuTTY、Tera Term、VS Code Serial Monitor…）
 * 畫面先整個畫一次框，之後只把游標移到數值的位置，用固定寬度覆蓋掉舊的值
 */

/* 畫框小工具（admin.c 也會用） */
void ui_box_border(unsigned char row);
void ui_box_row(unsigned char row, const char *s);
void ui_box_center(unsigned char row, const char *s, const char *color);

/* 投幣大廳 */
void ui_lobby_draw(void);           // 清畫面重畫整個大廳
void ui_lobby_update(void);         // 金額 / 枚數有變時呼叫：只更新變動的值
void ui_lobby_blink(void);          // 每 0.5 秒呼叫：讓開始提示閃爍
void ui_lobby_not_enough(void);     // 按了 P 但錢不夠

/* 遊戲畫面 */
void ui_game_draw(void);            // 清畫面重畫遊戲框
void ui_game_ready(unsigned char n);   // 開場倒數 3、2、1；0 = GO!
void ui_game_time(unsigned char sec);  // 剩餘秒數 + 進度條
void ui_game_dir(unsigned char dir);   // 目前方向（xy.h 的 DIR_*）
void ui_game_grab(unsigned char timeup);  // 開始夾取（1 = 時間到自動夾）
void ui_game_return(void);                // 夾完送回出口
void ui_game_park(void);                  // 丟完回待機位置
void ui_game_pos(int x, int y);           // 目前位置（量待機位置用）
void ui_game_over(void);

#endif
