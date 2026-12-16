#include <xc.h>
#include "board.h"
#include "tm1637.h"

/*
 * TM1637 四位數 7 段顯示器（軟體模擬 2 線通訊，LSB 先送）
 * CLK = RC0（pin 15）、DIO = RC1（pin 16），模組上已有上拉電阻
 * 用 TRIS 模擬開汲極：LAT 固定為 0
 *   TRIS = 0 → 輸出 0（拉低）
 *   TRIS = 1 → 放開，由上拉電阻變成 1
 * 這樣 TM1637 回 ACK 拉低 DIO 時，PIC 不會跟它搶線
 */
/*
 * 整合版改成 8 MHz（原本 500 kHz），一個指令只要 0.5 us，太快了：
 * TM1637 最高約 250 kHz，模組上的 RC 也要時間上升，所以每次切換後等 5 us
 */
#define TM_DELAY()  __delay_us(5)
#define CLK_LOW()   do { TRISCbits.TRISC0 = 0; TM_DELAY(); } while (0)
#define CLK_HIGH()  do { TRISCbits.TRISC0 = 1; TM_DELAY(); } while (0)
#define DIO_LOW()   do { TRISCbits.TRISC1 = 0; TM_DELAY(); } while (0)
#define DIO_HIGH()  do { TRISCbits.TRISC1 = 1; TM_DELAY(); } while (0)

#define BRIGHTNESS  4       // 0~7

//                              0     1     2     3     4     5     6     7     8     9
static const unsigned char seg[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};

static void tm_start(void) {        // CLK = 1 時 DIO 1 → 0
    CLK_HIGH();
    DIO_HIGH();
    DIO_LOW();
    CLK_LOW();
}

static void tm_stop(void) {         // CLK = 1 時 DIO 0 → 1
    CLK_LOW();
    DIO_LOW();
    CLK_HIGH();
    DIO_HIGH();
}

static void tm_write(unsigned char b) {
    unsigned char i;
    for (i = 0; i < 8; i++) {       // CLK = 0 時換資料，CLK = 1 時 TM1637 讀取
        CLK_LOW();
        if (b & 0x01) DIO_HIGH();
        else          DIO_LOW();
        CLK_HIGH();
        b >>= 1;
    }
    CLK_LOW();                      // 第 9 個 clock：ACK（放開 DIO，不檢查）
    DIO_HIGH();
    CLK_HIGH();
    CLK_LOW();
}

void tm1637_init(void) {
    LATCbits.LATC0 = 0;
    LATCbits.LATC1 = 0;
    CLK_HIGH();
    DIO_HIGH();
}

void tm1637_show_number(unsigned int n) {
    unsigned char d[4];
    signed char i;

    if (n > 9999) n = 9999;
    for (i = 3; i >= 0; i--) {      // 從個位數往左填，最高位的 0 不顯示
        d[i] = (n != 0 || i == 3) ? seg[n % 10] : 0x00;
        n /= 10;
    }

    tm_start(); tm_write(0x40); tm_stop();          // 寫入資料、位址自動 +1
    tm_start(); tm_write(0xC0);                     // 從第 0 位開始
    for (i = 0; i < 4; i++) tm_write(d[i]);
    tm_stop();
    tm_start(); tm_write(0x88 | BRIGHTNESS); tm_stop();   // 開顯示 + 亮度
}
