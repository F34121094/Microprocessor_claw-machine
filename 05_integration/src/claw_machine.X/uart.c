#include <xc.h>
#include "board.h"
#include "uart.h"

#define RX_SIZE 16          // 必須是 2 的次方
#define TX_SIZE 256         // 遊戲中每秒更新約 100 字元，放得下就不會卡住馬達

static volatile unsigned char rxbuf[RX_SIZE];
static volatile unsigned char rx_head = 0, rx_tail = 0;
static volatile unsigned char txbuf[TX_SIZE];
static volatile unsigned char tx_head = 0, tx_tail = 0;

void uart_init(void) {
    TRISCbits.TRISC6 = 1;      // EUSART 會自己接管 TX/RX，TRIS 都設 1
    TRISCbits.TRISC7 = 1;
    TXSTAbits.SYNC = 0;
    TXSTAbits.BRGH = 1;
    BAUDCONbits.BRG16 = 1;
    SPBRGH = 0;
    SPBRG  = 207;              // 8 MHz / (4 x 9600) - 1 = 207.3
    RCSTAbits.SPEN = 1;
    TXSTAbits.TXEN = 1;
    RCSTAbits.CREN = 1;

    PIE1bits.RCIE = 1;
    PIE1bits.TXIE = 0;         // 有東西要送時才開
}

void uart_isr(void) {
    if (PIE1bits.RCIE && PIR1bits.RCIF) {
        if (RCSTAbits.OERR) { RCSTAbits.CREN = 0; RCSTAbits.CREN = 1; }
        unsigned char c = RCREG;
        unsigned char n = (rx_head + 1) & (RX_SIZE - 1);
        if (n != rx_tail) { rxbuf[rx_head] = c; rx_head = n; }
    }
    if (PIE1bits.TXIE && PIR1bits.TXIF) {
        if (tx_head == tx_tail) {
            PIE1bits.TXIE = 0;                 // 送完了
        } else {
            TXREG = txbuf[tx_tail];
            tx_tail = (tx_tail + 1) & (TX_SIZE - 1);
        }
    }
}

int uart_get(void) {
    if (rx_head == rx_tail) return -1;
    unsigned char c = rxbuf[rx_tail];
    rx_tail = (rx_tail + 1) & (RX_SIZE - 1);
    return c;
}

void uart_flush_rx(void) {
    while (uart_get() >= 0);
}

void uart_putc(char c) {
    unsigned char n = (tx_head + 1) & (TX_SIZE - 1);
    while (n == tx_tail);      // 緩衝區滿了就等 ISR 送出去
    txbuf[tx_head] = (unsigned char)c;
    tx_head = n;
    PIE1bits.TXIE = 1;
}

void uart_puts(const char *s) {
    while (*s) uart_putc(*s++);
}

void uart_putu(unsigned int v, unsigned char width) {
    char b[5];
    unsigned char i = 0;
    do { b[i++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (width > i) { uart_putc(' '); width--; }
    while (i) uart_putc(b[--i]);
}

void uart_repeat(char c, unsigned char n) {
    while (n--) uart_putc(c);
}

void ansi_goto(unsigned char row, unsigned char col) {
    uart_puts("\x1b[");
    uart_putu(row, 0);
    uart_putc(';');
    uart_putu(col, 0);
    uart_putc('H');
}

void ansi_clear(void)      { uart_puts("\x1b[2J\x1b[H"); }
void ansi_clear_line(void) { uart_puts("\x1b[K"); }

void ansi_color(const char *code) {
    uart_puts("\x1b[");
    uart_puts(code);
    uart_putc('m');
}

void ansi_cursor(unsigned char show) {
    uart_puts(show ? "\x1b[?25h" : "\x1b[?25l");
}
