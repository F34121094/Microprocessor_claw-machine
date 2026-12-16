#ifndef ADMIN_H
#define ADMIN_H

/*
 * 隱藏的管理者頁面
 *   在投幣大廳輸入 admin（畫面不會顯示）再按 Enter → 輸入密碼（預設 1234，存在 EEPROM）
 *   W/S 或 上下鍵 選項目、A/D 或 左右鍵 調整、直接打數字 + Enter 設定
 *   選「BACK TO LOBBY」按 Enter 回大廳
 */
unsigned char admin_secret(int c);   // 大廳收到的每個按鍵都丟進來；1 = 要進管理頁面，2 = 這個字是 admin 的一部分（不要當一般按鍵）
void admin_enter(void);              // 進入登入畫面
unsigned char admin_key(int c);      // 管理頁面的按鍵；1 = 要回大廳
void admin_task(void);               // 主迴圈呼叫：投幣讓金額變了就更新畫面

#endif
