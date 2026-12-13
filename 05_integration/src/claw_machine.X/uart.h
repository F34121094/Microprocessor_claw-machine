#ifndef UART_H
#define UART_H

/*
 * UART：收、送都用中斷 + 環形緩衝區
 * 送字元只是放進緩衝區，不會卡住主迴圈，步進馬達轉動時更新畫面也不會頓
 * （緩衝區滿了才會等，只有一次畫整個畫面時才會發生，那時馬達是停的）
 */
void uart_init(void);                   // 9600 bps @ 4 MHz，GIE/PEIE 由 main 開
void uart_isr(void);                    // 在唯一的 ISR 裡呼叫

int  uart_get(void);                    // 沒資料回傳 -1
void uart_flush_rx(void);               // 丟掉還沒讀的輸入

void uart_putc(char c);
void uart_puts(const char *s);
void uart_putu(unsigned int v, unsigned char width);   // 靠右對齊，前面補空白蓋掉舊值
void uart_repeat(char c, unsigned char n);

/* ANSI 終端機控制（PuTTY / Tera Term 等都支援） */
void ansi_goto(unsigned char row, unsigned char col);
void ansi_clear(void);                  // 清整個畫面、游標回左上
void ansi_clear_line(void);             // 清掉游標到行尾
void ansi_color(const char *code);      // 例如 "33"、"1;31"；"0" 恢復預設
void ansi_cursor(unsigned char show);   // 0 = 隱藏游標

#endif
