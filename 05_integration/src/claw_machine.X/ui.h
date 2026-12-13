#ifndef UI_H
#define UI_H

/*
 * UART 終端機畫面（需要支援 ANSI 的終端機：PuTTY、Tera Term、VS Code Serial Monitor…）
 * 畫面先整個畫一次框，之後只把游標移到數值的位置，用固定寬度覆蓋掉舊的值
 */

/* 投幣大廳 */
void ui_lobby_draw(void);           // 清畫面重畫整個大廳
void ui_lobby_update(void);         // 金額 / 枚數有變時呼叫：只更新變動的值
void ui_lobby_blink(void);          // 每 0.5 秒呼叫：讓開始提示閃爍
void ui_lobby_not_enough(void);     // 按了 S 但錢不夠

/* 遊戲畫面 */
void ui_game_draw(void);            // 清畫面重畫遊戲框
void ui_game_ready(unsigned char n);   // 開場倒數 3、2、1；0 = GO!
void ui_game_time(unsigned char sec);  // 剩餘秒數 + 進度條
void ui_game_dir(unsigned char dir);   // 目前方向（xy.h 的 DIR_*）
void ui_game_over(void);

#endif
