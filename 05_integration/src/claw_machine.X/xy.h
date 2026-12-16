#ifndef XY_H
#define XY_H

/* xy_dir() 回傳的方向旗標，可以同時有 X、Y 兩個方向（斜走） */
#define DIR_IDLE   0x00
#define DIR_UP     0x01
#define DIR_DOWN   0x02
#define DIR_LEFT   0x04
#define DIR_RIGHT  0x08
#define DIR_HOME   0x10

void xy_init(void);                 // RA0~3、RD0~7 設成輸出，馬達斷電
void xy_key(unsigned char c);       // 遊戲中收到的按鍵交給它
void xy_update(void);               // 主迴圈每圈呼叫一次：最多走一步（會等 3~10 ms）
void xy_stop(void);                 // 立刻停止並讓馬達斷電（時間到時呼叫）
unsigned char xy_dir(void);         // 目前的移動方向
void xy_home(void);                 // 開始回原點 = 洞口上方（夾完娃娃後送去丟）
void xy_park(void);                 // 開始回待機位置（最裡面靠左）
unsigned char xy_is_homing(void);   // 1 = 還在走（回原點或回待機位置）
int xy_x(void);                     // 目前位置（步數，原點 = 洞口）
int xy_y(void);

#endif
