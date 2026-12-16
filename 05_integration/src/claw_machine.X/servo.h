#ifndef SERVO_H
#define SERVO_H

#include <stdint.h>

/*
 * 兩路伺服脈波：Timer1 + CCP 比較模式，由硬體翻轉腳位，所以中斷晚一點進來脈寬也不會抖
 *   CH_Z    = CCP1 → RC2（Z 軸 360 度伺服）
 *   CH_CLAW = CCP2 → RB3（爪子伺服，需 CCP2MX = PORTBE）
 * 週期 20 ms，脈寬單位 us
 */
#define CH_Z     1
#define CH_CLAW  2

void servo_init(void);                      // Timer1、CCP1 開始送 Z 軸脈波；爪子先不送
void servo_isr(void);                       // 在唯一的 ISR 裡呼叫
void servo_set_us(uint8_t ch, uint16_t us); // 設定脈寬（自動限制在 500~2600 us）

void servo_claw_attach(void);               // 開始送爪子脈波
void servo_claw_release(void);              // 停止送爪子脈波（伺服放鬆、不發熱不抖）

#endif
