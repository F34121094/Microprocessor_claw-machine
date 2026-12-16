#include <xc.h>
#include <stdint.h>
#include "board.h"
#include "servo.h"
#include "claw.h"
#include "settings.h"

/*
 * 由「z方向_爪子開合」的程式搬過來，參數照原本的值
 * 原本 claw_open / claw_close / auto_grab 是用 __delay_ms 一路等完，
 * 整合時改成在 10 ms 節拍裡跑的狀態機，夾取時倒數、投幣、音樂都不會停
 */

/* ================= 可以調的參數 ================= */
#define Z_STOP_US        1500   // 360 伺服停止（會慢慢飄就微調這個）
#define Z_DOWN_US        1200   // 下降
#define Z_UP_US          1800   // 上升
#define Z_PAUSE_10MS     30     // 降到底後停一下再合爪（300 ms）
#define Z_HOLD_10MS      50     // 手動 Q/E：放開按鍵後再動 0.5 秒

#define CLAW_OPEN_DUTY   60     // 張開（單位 DUTY_UNIT_US）
#define CLAW_CLOSE_DUTY  79     // 合起
#define DUTY_UNIT_US     32
#define CLAW_STEP_10MS   5      // 爪子每 50 ms 動一格（越大越慢）
#define CLAW_SETTLE_10MS 10     // attach 後先在原位置送 100 ms 脈波，伺服不會突然跳
#define OPEN_WAIT_10MS   100    // 張開後再撐 1 秒才放鬆
#define CLOSE_WAIT_10MS  50     // 合起後再撐 0.5 秒才放鬆

/* ================= 爪子單一動作 ================= */
enum { CL_IDLE, CL_SETTLE, CL_RAMP, CL_HOLD };
static volatile uint8_t claw_phase = CL_IDLE;
static uint8_t claw_duty = CLAW_CLOSE_DUTY;
static uint8_t claw_target = CLAW_CLOSE_DUTY;
static uint8_t claw_cnt = 0;
static uint8_t claw_hold = 0;

static void claw_set_duty(uint8_t duty) {
    servo_set_us(CH_CLAW, (uint16_t)duty * DUTY_UNIT_US);
}

static void claw_move(uint8_t target, uint8_t hold) {   // 只在 Timer0 中斷關閉時呼叫
    claw_target = target;
    claw_hold = hold;
    claw_set_duty(claw_duty);
    if (claw_phase == CL_IDLE) {                         // 原本放鬆的話先 attach
        servo_claw_attach();
        claw_cnt = CLAW_SETTLE_10MS;
        claw_phase = CL_SETTLE;
    } else {
        claw_cnt = 0;
        claw_phase = CL_RAMP;
    }
}

static void claw_step(void) {
    switch (claw_phase) {
    case CL_SETTLE:
        if (--claw_cnt == 0) claw_phase = CL_RAMP;
        break;
    case CL_RAMP:
        if (claw_duty == claw_target) {
            claw_cnt = claw_hold;
            claw_phase = CL_HOLD;
        } else if (++claw_cnt >= CLAW_STEP_10MS) {
            claw_cnt = 0;
            if (claw_duty < claw_target) claw_duty++; else claw_duty--;
            claw_set_duty(claw_duty);
        }
        break;
    case CL_HOLD:
        if (claw_cnt) claw_cnt--;
        if (claw_cnt == 0) {
            servo_claw_release();
            claw_phase = CL_IDLE;
        }
        break;
    }
}

/* ================= 夾取 / 放開流程 ================= */
enum { SQ_IDLE, SQ_OPEN, SQ_DOWN, SQ_PAUSE, SQ_CLOSE, SQ_UP, SQ_DROP_OPEN, SQ_DROP_CLOSE };
static volatile uint8_t seq = SQ_IDLE;
static uint16_t seq_cnt = 0;
static uint8_t  z_hold = 0;

static void seq_step(void) {
    switch (seq) {
    case SQ_OPEN:                               // 等爪子張開
        if (claw_phase == CL_IDLE) {
            servo_set_us(CH_Z, Z_DOWN_US);
            seq_cnt = cfg_z_travel;   // 預設 Z_TRAVEL_10MS（board.h）
            seq = SQ_DOWN;
        }
        break;
    case SQ_DOWN:
        if (--seq_cnt == 0) {
            servo_set_us(CH_Z, Z_STOP_US);
            seq_cnt = Z_PAUSE_10MS;
            seq = SQ_PAUSE;
        }
        break;
    case SQ_PAUSE:
        if (--seq_cnt == 0) {
            claw_move(CLAW_CLOSE_DUTY, CLOSE_WAIT_10MS);
            seq = SQ_CLOSE;
        }
        break;
    case SQ_CLOSE:                              // 等爪子合起
        if (claw_phase == CL_IDLE) {
            servo_set_us(CH_Z, Z_UP_US);
            seq_cnt = cfg_z_travel;   // 預設 Z_TRAVEL_10MS（board.h）
            seq = SQ_UP;
        }
        break;
    case SQ_UP:
        if (--seq_cnt == 0) {
            servo_set_us(CH_Z, Z_STOP_US);
            seq = SQ_IDLE;
        }
        break;
    case SQ_DROP_OPEN:
        if (claw_phase == CL_IDLE) {
            claw_move(CLAW_CLOSE_DUTY, CLOSE_WAIT_10MS);
            seq = SQ_DROP_CLOSE;
        }
        break;
    case SQ_DROP_CLOSE:
        if (claw_phase == CL_IDLE) seq = SQ_IDLE;
        break;
    }
}

/* ================= 對外介面 ================= */
void claw_tick(void) {
    claw_step();
    seq_step();
    if (z_hold && --z_hold == 0) servo_set_us(CH_Z, Z_STOP_US);   // 手動 Q/E 放開
}

void claw_init(void) {
    servo_init();
    servo_set_us(CH_Z, Z_STOP_US);
    claw_duty = CLAW_CLOSE_DUTY;
    claw_move(CLAW_CLOSE_DUTY, OPEN_WAIT_10MS);  // 開機先合起來撐 1 秒，再放鬆
}

void claw_grab(void) {
    INTCONbits.TMR0IE = 0;
    z_hold = 0;
    claw_move(CLAW_OPEN_DUTY, OPEN_WAIT_10MS);
    seq = SQ_OPEN;
    INTCONbits.TMR0IE = 1;
}

void claw_drop(void) {
    INTCONbits.TMR0IE = 0;
    z_hold = 0;
    servo_set_us(CH_Z, Z_STOP_US);
    claw_move(CLAW_OPEN_DUTY, OPEN_WAIT_10MS);
    seq = SQ_DROP_OPEN;
    INTCONbits.TMR0IE = 1;
}

unsigned char claw_busy(void) {
    return seq != SQ_IDLE;
}

void claw_z_manual(signed char dir) {
    if (seq != SQ_IDLE) return;
    INTCONbits.TMR0IE = 0;
    servo_set_us(CH_Z, dir > 0 ? Z_UP_US : Z_DOWN_US);
    z_hold = Z_HOLD_10MS;
    INTCONbits.TMR0IE = 1;
}

void claw_open(void) {
    if (seq != SQ_IDLE) return;
    INTCONbits.TMR0IE = 0;
    claw_move(CLAW_OPEN_DUTY, OPEN_WAIT_10MS);
    INTCONbits.TMR0IE = 1;
}

void claw_close(void) {
    if (seq != SQ_IDLE) return;
    INTCONbits.TMR0IE = 0;
    claw_move(CLAW_CLOSE_DUTY, CLOSE_WAIT_10MS);
    INTCONbits.TMR0IE = 1;
}
