#ifndef SETTINGS_H
#define SETTINGS_H

/*
 * 可以在管理者頁面（大廳輸入 admin + Enter）調整的參數
 * 預設值在 board.h；斷電後會回到預設值（沒有存 EEPROM）
 */
extern unsigned char cfg_price;      // 一局多少錢            1 ~ 250
extern unsigned char cfg_time;       // 一局幾秒              5 ~ 99
extern unsigned char cfg_free;       // 1 = 免費遊玩（按 P 不扣錢）
extern unsigned char cfg_step_ms;    // XY 最快每步間隔（ms）  1 ~ 10，越小越快
extern unsigned int  cfg_z_travel;   // Z 軸下降 / 上升各幾個 10 ms   100 ~ 1500（1.0 ~ 15.0 秒）
extern unsigned char cfg_sound;      // 1 = 蜂鳴器有聲音
extern unsigned char cfg_xmas;       // 1 = 聖誕節模式

#endif
