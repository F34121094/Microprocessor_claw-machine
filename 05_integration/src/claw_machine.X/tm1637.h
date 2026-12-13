#ifndef TM1637_H
#define TM1637_H

void tm1637_init(void);                     // CLK = RC0、DIO = RC1
void tm1637_show_number(unsigned int n);    // 顯示 0~9999，靠右、前面不補 0

#endif
