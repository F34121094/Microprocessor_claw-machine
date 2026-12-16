#ifndef BOARD_H
#define BOARD_H

/*
 * 整合版共用設定：PIC18F4520，內部振盪器 8 MHz
 * （Z 軸 / 爪子伺服與蜂鳴器原本就是用 8 MHz 調的；XY 用 __delay_ms，換時脈速度不變）
 *
 *  腳位總表
 *    RA0~RA3  X 軸步進馬達
 *    RD0~RD7  Y 軸兩顆步進馬達（RD0~3 正轉、RD4~7 反轉）
 *    RB0      1 元感測器  (INT0)
 *    RB1      5 元感測器  (INT1)
 *    RB2      10 元感測器 (INT2)
 *    RB3      爪子伺服    (CCP2，CCP2MX = PORTBE)
 *    RB4      50 元感測器 (RBIF)
 *    RC0/RC1  TM1637 CLK / DIO
 *    RC2      Z 軸 360 度伺服 (CCP1)
 *    RC5      蜂鳴器（經 NPN 電晶體）
 *    RC6/RC7  UART TX / RX（9600 bps，接電腦終端機）
 *
 *  計時器
 *    Timer0   10 ms 系統節拍（投幣、倒數、爪子流程、音符長度）
 *    Timer1   伺服脈波時基，0.5 us 一格（CCP1 / CCP2 比較模式）
 *    Timer2   蜂鳴器音高（中斷裡翻轉 RC5）
 */
#define _XTAL_FREQ  8000000UL

/* 以下是開機預設值，遊戲中用的是 settings.h 的 cfg_*（可以在管理者頁面調） */
#define GAME_PRICE     10      // 一局多少錢
#define GAME_TIME      30      // 一局幾秒
#define XY_STEP_MS     2       // XY 最快每步間隔（ms）
#define Z_TRAVEL_10MS  700     // 自動夾取時 Z 軸下降 / 上升各幾個 10 ms（700 = 7 秒）
#define XMAS_MODE      1       // 聖誕節模式：大廳下雪 + 聖誕樹 + Jingle Bells（0 = 關）

#endif
