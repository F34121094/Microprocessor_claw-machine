#ifndef NOTES_H
#define NOTES_H

#include <stdint.h>
#include "board.h"

/*
 * 音高表：Timer2 預除 1:16、後除 1:1，中斷裡翻轉蜂鳴器腳位
 *   方波頻率 f = FCY / 16 / (PR2 + 1) / 2  →  PR2 = FCY / 16 / (2f) - 1（四捨五入）
 *   8 MHz 時 FCY = 2 MHz，PR2 只有 8 位元，最低只能到 B3（約 247 Hz），所以只保留 B3 以上
 */
#define FCY             (_XTAL_FREQ / 4UL)
#define TMR2_PRESCALER  16UL
#define TONE(freq)      ((uint8_t)(((FCY / TMR2_PRESCALER) + (uint32_t)(freq)) / (2UL * (uint32_t)(freq)) - 1UL))

#define REST    0                 // 休止符

#define B3      TONE(247)
#define CB4     B3

// 第 4 八度
#define C4      TONE(262)
#define BS3     C4
#define CS4     TONE(277)
#define DB4     CS4
#define D4      TONE(294)
#define DS4     TONE(311)
#define EB4     DS4
#define E4      TONE(330)
#define FB4     E4
#define F4      TONE(349)
#define ES4     F4
#define FS4     TONE(370)
#define GB4     FS4
#define G4      TONE(392)
#define GS4     TONE(415)
#define AB4     GS4
#define A4      TONE(440)
#define AS4     TONE(466)
#define BB4     AS4
#define B4      TONE(494)
#define CB5     B4

// 第 5 八度
#define C5      TONE(523)
#define BS4     C5
#define CS5     TONE(554)
#define DB5     CS5
#define D5      TONE(587)
#define DS5     TONE(622)
#define EB5     DS5
#define E5      TONE(659)
#define FB5     E5
#define F5      TONE(698)
#define ES5     F5
#define FS5     TONE(740)
#define GB5     FS5
#define G5      TONE(784)
#define GS5     TONE(831)
#define AB5     GS5
#define A5      TONE(880)
#define AS5     TONE(932)
#define BB5     AS5
#define B5      TONE(988)
#define CB6     B5

// 第 6 八度
#define C6      TONE(1047)
#define BS5     C6
#define CS6     TONE(1109)
#define DB6     CS6
#define D6      TONE(1175)
#define DS6     TONE(1245)
#define EB6     DS6
#define E6      TONE(1319)
#define FB6     E6
#define F6      TONE(1397)
#define ES6     F6
#define FS6     TONE(1480)
#define GB6     FS6
#define G6      TONE(1568)
#define GS6     TONE(1661)
#define AB6     GS6
#define A6      TONE(1760)
#define AS6     TONE(1865)
#define BB6     AS6
#define B6      TONE(1976)
#define CB7     B6

// 第 7 八度
#define C7      TONE(2093)
#define BS6     C7
#define CS7     TONE(2217)
#define DB7     CS7
#define D7      TONE(2349)
#define DS7     TONE(2489)
#define EB7     DS7
#define E7      TONE(2637)
#define FB7     E7
#define F7      TONE(2794)
#define ES7     F7
#define FS7     TONE(2960)
#define GB7     FS7
#define G7      TONE(3136)
#define GS7     TONE(3322)
#define AB7     GS7
#define A7      TONE(3520)
#define AS7     TONE(3729)
#define BB7     AS7
#define B7      TONE(3951)

// 節拍（單位 10 ms；BPM = 96，一拍 = 625 ms）
#define MS(x)   ((uint16_t)((x) / 10U))
#define BEAT_16 16                // 十六分音符 (~156ms)
#define BEAT_8  31                // 八分音符   (~312ms)
#define BEAT_8D 47                // 附點八分   (~469ms)
#define BEAT_4  63                // 四分音符   (~625ms)
#define BEAT_2  125               // 二分音符   (~1250ms)

#endif
