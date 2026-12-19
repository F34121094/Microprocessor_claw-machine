#pragma config OSC = INTIO67, WDT = OFF, LVP = OFF, PBADEN = OFF, MCLRE = OFF
#include <xc.h>
#define _XTAL_FREQ 4000000

/* ===== ???? ===== */
#define STEP_MS     3      // ??????? ms?
#define START_MS    10     // ????
#define RAMP_EVERY  4      // ?????? 1 ms
#define HOLD_FIRST  600    // ???????????(ms)
#define HOLD_REPEAT 150    // ??????????????????(ms)

/* ===== ???? ===== */
#define Y_UP     (+1)
#define Y_DOWN   (-1)
#define X_LEFT   (+1)
#define X_RIGHT  (-1)

const unsigned char seq[4]  = {0b0011, 0b0110, 0b1100, 0b1001};
const unsigned char seqR[4] = {0b1100, 0b0110, 0b0011, 0b1001};
unsigned char xi = 0, yi = 0;
int x_pos = 0, y_pos = 0;          // ??????? / ????

/* ===== ?? ===== */
void x_step(signed char dir) {                 // X?RA0~RA3
    xi = (xi + dir) & 3;
    LATA = (LATA & 0xF0) | seq[xi];
}
void y_step(signed char dir) {                 // Y?RD0~3 / RD4~7?B ???
    yi = (yi + dir) & 3;
    LATD = seq[yi] | (seqR[yi] << 4);
}
void x_off(void) { LATA &= 0xF0; }
void y_off(void) { LATD = 0x00; }
void motors_off(void) { x_off(); y_off(); }

void wait_ms(unsigned char ms) { while (ms--) __delay_ms(1); }

/* ===== UART????? + ????? ===== */
volatile unsigned char rxbuf[16];
volatile unsigned char rx_head = 0, rx_tail = 0;

void __interrupt() isr(void) {
    if (PIR1bits.RCIF) {
        if (RCSTAbits.OERR) { RCSTAbits.CREN = 0; RCSTAbits.CREN = 1; }
        unsigned char c = RCREG;
        unsigned char n = (rx_head + 1) & 15;
        if (n != rx_tail) { rxbuf[rx_head] = c; rx_head = n; }
    }
}

int uart_get(void) {
    if (rx_head == rx_tail) return -1;
    unsigned char c = rxbuf[rx_tail];
    rx_tail = (rx_tail + 1) & 15;
    return c;
}
void uart_putc(char c) { while (!TXSTAbits.TRMT); TXREG = c; }
void uart_puts(const char *s) { while (*s) uart_putc(*s++); }
void uart_puti(int v) {
    char b[6]; unsigned char i = 0;
    unsigned int u;
    if (v < 0) { uart_putc('-'); u = (unsigned int)(-v); } else u = (unsigned int)v;
    do { b[i++] = '0' + u % 10; u /= 10; } while (u);
    while (i) uart_putc(b[--i]);
}
void print_pos(void) {
    uart_puts("X="); uart_puti(x_pos);
    uart_puts(" Y="); uart_puti(y_pos);
    uart_puts("\r\n");
}
void print_help(void) {
    uart_puts("[Claw XY] Arrow/WASD: move  Space: stop  h: home  z: set origin  ?: help\r\n");
    print_pos();
}

void uart_init(void) {
    TRISCbits.TRISC6 = 0;      // TX
    TRISCbits.TRISC7 = 1;      // RX
    BAUDCONbits.BRG16 = 1;
    TXSTAbits.BRGH = 1;
    SPBRGH = 0;
    SPBRG  = 103;              // 4 MHz ? 9600 baud
    TXSTAbits.SYNC = 0;
    RCSTAbits.SPEN = 1;
    TXSTAbits.TXEN = 1;
    RCSTAbits.CREN = 1;

    RCONbits.IPEN = 0;
    PIE1bits.RCIE = 1;
    INTCONbits.PEIE = 1;
    INTCONbits.GIE = 1;
}

/* ===== ???? ===== */
signed char xdir = 0, ydir = 0;
unsigned int xhold = 0, yhold = 0;
unsigned char cur_ms = START_MS, ramp_cnt = 0;
unsigned char home_req = 0;

void press_x(signed char d) {
    if (xdir == d && xhold) xhold = HOLD_REPEAT;
    else { xdir = d; xhold = HOLD_FIRST; cur_ms = START_MS; }
}
void press_y(signed char d) {
    if (ydir == d && yhold) yhold = HOLD_REPEAT;
    else { ydir = d; yhold = HOLD_FIRST; cur_ms = START_MS; }
}
void stop_all(void) { xhold = yhold = 0; xdir = ydir = 0; }

void handle_key(unsigned char c) {
    static unsigned char esc = 0;     // ??? = ESC [ A/B/C/D
    if (esc == 1) { esc = (c == '[' || c == 'O') ? 2 : 0; return; }
    if (esc == 2) {
        esc = 0;
        switch (c) {
            case 'A': press_y(Y_UP);    break;
            case 'B': press_y(Y_DOWN);  break;
            case 'C': press_x(X_RIGHT); break;
            case 'D': press_x(X_LEFT);  break;
        }
        return;
    }
    switch (c) {
        case 0x1B: esc = 1; break;
        case 'w': case 'W': press_y(Y_UP);    break;
        case 's': case 'S': press_y(Y_DOWN);  break;
        case 'd': case 'D': press_x(X_RIGHT); break;
        case 'a': case 'A': press_x(X_LEFT);  break;
        case ' ': stop_all(); break;
        case 'h': case 'H': home_req = 1; break;
        case 'z': case 'Z': x_pos = y_pos = 0; uart_puts("Origin set\r\n"); print_pos(); break;
        case '?': print_help(); break;
    }
}

unsigned int dec_hold(unsigned int h, unsigned char ms) { return (h > ms) ? (h - ms) : 0; }

/* ??? (0,0)???????? */
void do_home(void) {
    uart_puts("Homing...\r\n");
    unsigned char ms = START_MS, cnt = 0;
    while (x_pos != 0 || y_pos != 0) {
        if (uart_get() == ' ') break;
        if (x_pos > 0)      { x_step(X_LEFT);  x_pos--; }
        else if (x_pos < 0) { x_step(X_RIGHT); x_pos++; }
        if (y_pos > 0)      { y_step(Y_DOWN);  y_pos--; }
        else if (y_pos < 0) { y_step(Y_UP);    y_pos++; }
        wait_ms(ms);
        if (++cnt >= RAMP_EVERY) { cnt = 0; if (ms > STEP_MS) ms--; }
    }
    motors_off();
    print_pos();
}

void main(void) {
    OSCCON = 0b01100010;   // 4 MHz
    ADCON1 = 0x0F;         // ???
    TRISA = 0xF0; LATA = 0;
    TRISD = 0x00; LATD = 0;

    uart_init();
    __delay_ms(300);
    uart_puts("\r\nOK\r\n");
    print_help();

    unsigned char was_moving = 0;
    while (1) {
        int c;
        while ((c = uart_get()) >= 0) handle_key((unsigned char)c);

        if (home_req) {
            home_req = 0; stop_all(); do_home();
            while (uart_get() >= 0);
            continue;
        }

        unsigned char moved = 0;
        if (xhold) { x_step(xdir); x_pos += (xdir == X_RIGHT) ? 1 : -1; moved = 1; }
        if (yhold) { y_step(ydir); y_pos += (ydir == Y_UP)    ? 1 : -1; moved = 1; }

        if (moved) {
            wait_ms(cur_ms);
            xhold = dec_hold(xhold, cur_ms);
            yhold = dec_hold(yhold, cur_ms);
            if (!xhold) { xdir = 0; x_off(); }
            if (!yhold) { ydir = 0; y_off(); }
            if (++ramp_cnt >= RAMP_EVERY) { ramp_cnt = 0; if (cur_ms > STEP_MS) cur_ms--; }
            was_moving = 1;
        } else {
            if (was_moving) { motors_off(); print_pos(); was_moving = 0; }
            xdir = ydir = 0;
            cur_ms = START_MS; ramp_cnt = 0;
            __delay_ms(1);
        }
    }
}