#ifndef BOARD_H
#define BOARD_H

/*
 * 整合版共用設定：PIC18F4520，內部振盪器 4 MHz（XY 步進馬達的時序以 4 MHz 調好）
 *
 *  腳位總表
 *    RA0~RA3  X 軸步進馬達
 *    RD0~RD7  Y 軸兩顆步進馬達（RD0~3 正轉、RD4~7 反轉）
 *    RB0      1 元感測器  (INT0)
 *    RB1      5 元感測器  (INT1)
 *    RB2      10 元感測器 (INT2)
 *    RB4      50 元感測器 (RBIF)
 *    RC0/RC1  TM1637 CLK / DIO
 *    RC6/RC7  UART TX / RX（9600 bps，接電腦終端機）
 */
#define _XTAL_FREQ  4000000UL

#define GAME_PRICE  10      // 一局多少錢
#define GAME_TIME   30      // 一局幾秒

#endif
