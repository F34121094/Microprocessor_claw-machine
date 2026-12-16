#ifndef COIN_H
#define COIN_H

#define COIN_TYPES 4

void coin_init(void);                           // 設定腳位與中斷（GIE 由 main 開）
void coin_isr(void);                            // 在唯一的 ISR 裡呼叫
void coin_tick(void);                           // 在 ISR 裡每 10 ms 呼叫一次
void coin_task(void);                           // 在 main 迴圈裡一直呼叫

unsigned int  coin_get_credit(void);            // 目前金額
unsigned char coin_get_count(unsigned char i);  // 枚數：0=1元 1=5元 2=10元 3=50元
unsigned char coin_spend(unsigned int price);   // 扣款成功回傳 1，金額不足回傳 0
void coin_set_credit(unsigned int v);           // 管理者頁面直接改金額

#endif
