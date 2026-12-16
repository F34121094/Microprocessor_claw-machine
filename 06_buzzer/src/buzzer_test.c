#include <xc.h>
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

// =========================================================
// 1. PIC18F4520 組態位元 (Configuration Bits)
// =========================================================
#pragma config OSC    = INTIO67   // 使用內部震盪器 (8MHz)，RA6/RA7 留空當一般 I/O
#pragma config WDT    = OFF       // 關閉看門狗
#pragma config LVP    = OFF       // 關閉低電壓燒錄
#pragma config PBADEN = OFF       // PORTB 開機預設為數位 I/O (方便投幣感測與伺服)
#pragma config CCP2MX = PORTBE    // CCP2 從 RB3 (Pin 36) 輸出，RC1 留給 TM1637

// =========================================================
// 2. 時脈與計時器自動換算巨集
// =========================================================
#define _XTAL_FREQ      8000000UL // 若改用外部晶振，請同步修改此頻率與 OSCCON
#define FCY             (_XTAL_FREQ / 4UL)

// Timer0: 16-bit 模式、預除 1:8，計算 10ms 重載值
#define TMR0_PRESCALER  8UL
#define TMR0_10MS_TICKS (FCY / TMR0_PRESCALER / 100UL)
#define TMR0_RELOAD     ((uint16_t)(65536UL - TMR0_10MS_TICKS))

// Timer2: 預除 1:16、後除 1:1，將目標頻率 (Hz) 自動換算成 PR2 (四捨五入)
#define TMR2_PRESCALER  16UL
#define TMR2_POSTSCALER 1UL
#define TONE(freq)      ((uint8_t)(((FCY / (TMR2_PRESCALER * TMR2_POSTSCALER)) + (uint32_t)(freq)) / (2UL * (uint32_t)(freq)) - 1UL))

// 蜂鳴器腳位與音符間隔
#define BUZZER_TRIS     TRISCbits.TRISC5
#define BUZZER_LAT      LATCbits.LATC5
#define NOTE_GAP_10MS   2         // 每個音結尾留 20ms 靜音，讓連續同音與 16 分音符有彈性

// =========================================================
// 3. 音高表 (補齊 Tem Shop G♭ 大調所需降記號)
// =========================================================
#define REST    0                 // 休止符 (關閉 Timer2)
// 第 2 八度 (C2 ~ B2，含完整升降記號；需將 Timer2 後除改為 1:4 才不會溢位)
#define C2      TONE(65)
#define CS2     TONE(69)
#define DB2     CS2
#define D2      TONE(73)
#define DS2     TONE(78)
#define EB2     DS2
#define E2      TONE(82)
#define FB2     E2
#define F2      TONE(87)
#define ES2     F2
#define FS2     TONE(92)
#define GB2     FS2
#define G2      TONE(98)
#define GS2     TONE(104)
#define AB2     GS2
#define A2      TONE(110)
#define AS2     TONE(117)
#define BB2     AS2
#define B2      TONE(123)
#define CB3     B2

// 第 3 八度 (C3 ~ B3，含完整升降記號；C3 ~ A#3 需將 Timer2 後除改為 1:2 以上)
#define C3      TONE(131)
#define BS2     C3
#define CS3     TONE(139)
#define DB3     CS3
#define D3      TONE(147)
#define DS3     TONE(156)
#define EB3     DS3
#define E3      TONE(165)
#define FB3     E3
#define F3      TONE(175)
#define ES3     F3
#define FS3     TONE(185)
#define GB3     FS3
#define G3      TONE(196)
#define GS3     TONE(208)
#define AB3     GS3
#define A3      TONE(220)
#define AS3     TONE(233)
#define BB3     AS3
#define B3      TONE(247)
#define CB4     B3

// 第 4 八度 (C4 ~ B4，含完整升降記號)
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
// 第 4 八度
#define C4      TONE(262)
#define D4      TONE(294)
#define E4      TONE(330)
#define F4      TONE(349)
#define G4      TONE(392)
#define A4      TONE(440)
#define BB4     TONE(466)         // bSi4
#define B4      TONE(494)

// 第 5 八度 (C5 ~ B5，含完整升降記號)
#define C5      TONE(523)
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

// 第 6 八度 (C6 ~ B6，含完整升降記號)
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

// 第 7 八度 (C7 ~ B7，含完整升降記號)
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

// 節拍換算輔助巨集 (單位：10ms；依譜面 BPM = 96 換算，一拍 = 625ms)
#define MS(x)   ((uint16_t)((x) / 10U))
#define BEAT_16 16                // 十六分音符 (~156ms)
#define BEAT_8  31                // 八分音符   (~312ms)
#define BEAT_8D 47                // 附點八分   (~469ms，m.2/m.10 尾端 16分+8分休止)
#define BEAT_4  63                // 四分音符   (~625ms，一拍)
#define BEAT_2  125               // 二分音符   (~1250ms，兩拍)

// =========================================================
// 4. 樂譜資料結構與曲目 (Tem Shop - 右手高音部)
// =========================================================
typedef struct {
    uint8_t  pr2;       // 音高 (填音名或 REST)
    uint16_t len_10ms;  // 音長 (單位：10ms，0 代表樂譜結束)
} Note_t;

#define SONG_END  { REST, 0 }

// 範例 1：投幣音效 (短促上升雙音)
static const Note_t SONG_COIN[] = {
    { B5, MS(80)  },
    { E6, MS(220) },
    SONG_END
};

// 範例 2：Tem Shop (Undertale) 右手單音旋律 (m.1 ~ m.12，含 m.5-8 反覆)
static const Note_t SONG_BGM[] = {
    // --- m.1 (8va) ---
    { REST, BEAT_8 }, { DB6, BEAT_8 }, { REST, BEAT_16 }, { BB5, BEAT_8 },
    { REST, BEAT_16 }, { GB5, BEAT_8 }, { AB5, BEAT_16 }, { GB5, BEAT_8 }, { DB5, BEAT_16 }, { EB5, BEAT_16 }, { F5, BEAT_16 },

    // --- m.2 (8va) ---
    { REST, BEAT_8 }, { EB5,  BEAT_8 }, { REST, BEAT_16 }, { GB5, BEAT_8 },
    { REST, BEAT_16 }, { F5,  BEAT_8 }, { GB5, BEAT_16 }, { AB5, BEAT_8 }, { REST, BEAT_16 },{ REST, BEAT_8 },

    // --- m.3 (8va) ---
    { REST, BEAT_8 }, { DB6, BEAT_8 }, { REST, BEAT_16 }, { BB5, BEAT_8 },
    { REST, BEAT_16 }, { GB5, BEAT_8 }, { AB5, BEAT_16 }, { GB5, BEAT_8 }, { DB5, BEAT_16 }, { EB5, BEAT_16 }, { F5, BEAT_16 },

    // --- m.4 (8va) ---
    { CB6, BEAT_16 }, { BB5, BEAT_16 }, { AB5, BEAT_16 },{ REST, BEAT_16 },
    { AB5, BEAT_8 }, { GB5, BEAT_16 }, { F5, BEAT_16 },{ REST, BEAT_16 },
    { E5,  BEAT_8 }, { GB5, BEAT_8 },  { GB5, BEAT_8 },  { REST, BEAT_8 },

    // --- m.5 ~ m.8 (原八度，第 1 次) ---
    // m.5
    { REST, BEAT_8 }, { EB5, BEAT_8 }, { REST, BEAT_8 }, { EB5, BEAT_8 },
    { REST, BEAT_8 }, { EB5, BEAT_8 }, { GB5, BEAT_16 }, { F5, BEAT_16 }, { EB5, BEAT_16 }, { DB5, BEAT_16 },
    // m.6
    { REST, BEAT_8 }, { DB5, BEAT_8 }, { REST, BEAT_8 }, { DB5, BEAT_8 },
    { REST, BEAT_8 }, { BB4, BEAT_8 }, { DB5, BEAT_8 },  { EB5, BEAT_8 },
    // m.7
    { REST, BEAT_8 }, { EB5, BEAT_8 }, { REST, BEAT_8 }, { EB5, BEAT_8 },
    { REST, BEAT_8 }, { EB5, BEAT_8 }, { GB5, BEAT_16 }, { F5, BEAT_16 }, { EB5, BEAT_16 }, { DB5, BEAT_16 },
    // m.8
    { REST, BEAT_8 }, { F5,  BEAT_8 }, { REST, BEAT_8 }, { DB5, BEAT_8 },
    { REST, BEAT_8 }, { F5,  BEAT_8 }, { AB5, BEAT_8 },  { GB5, BEAT_8 },

    // --- m.5 ~ m.8 (原八度，第 2 次反覆 |: ... :|) ---
    // m.5
    { REST, BEAT_8 }, { EB5, BEAT_8 }, { REST, BEAT_8 }, { EB5, BEAT_8 },
    { REST, BEAT_8 }, { EB5, BEAT_8 }, { GB5, BEAT_16 }, { F5, BEAT_16 }, { EB5, BEAT_16 }, { DB5, BEAT_16 },
    // m.6
    { REST, BEAT_8 }, { DB5, BEAT_8 }, { REST, BEAT_8 }, { DB5, BEAT_8 },
    { REST, BEAT_8 }, { BB4, BEAT_8 }, { DB5, BEAT_8 },  { EB5, BEAT_8 },
    // m.7
    { REST, BEAT_8 }, { EB5, BEAT_8 }, { REST, BEAT_8 }, { EB5, BEAT_8 },
    { REST, BEAT_8 }, { EB5, BEAT_8 }, { GB5, BEAT_16 }, { F5, BEAT_16 }, { EB5, BEAT_16 }, { DB5, BEAT_16 },
    // m.8
    { REST, BEAT_8 }, { F5,  BEAT_8 }, { REST, BEAT_8 }, { DB5, BEAT_8 },
    { REST, BEAT_8 }, { F5,  BEAT_8 }, { AB5, BEAT_8 },  { GB5, BEAT_8 },

    // --- m.9 (8va，dim.) ---
    { REST, BEAT_8 }, { DB6, BEAT_8 }, { REST, BEAT_8 }, { BB5, BEAT_8 },
    { REST, BEAT_8 }, { BB5, BEAT_8 }, { BB5, BEAT_16 }, { GB5, BEAT_16 }, { AB5, BEAT_16 }, { BB5, BEAT_16 },

    // --- m.10 (8va) ---
    { REST, BEAT_8 }, { F5,  BEAT_8 }, { REST, BEAT_8 }, { AB5, BEAT_8 },
    { REST, BEAT_8 }, { F5,  BEAT_16 }, { AB5, BEAT_16 }, { BB5, BEAT_16 }, { REST, BEAT_8D },

    // --- m.11 (8va) ---
    { REST, BEAT_8 }, { DB6, BEAT_8 }, { REST, BEAT_8 }, { BB5, BEAT_8 },
    { REST, BEAT_8 }, { BB5, BEAT_8 }, { BB5, BEAT_16 }, { GB5, BEAT_16 }, { AB5, BEAT_16 }, { BB5, BEAT_16 },

    // --- m.12 (8va，結束) ---
    { CB6, BEAT_8 }, { BB5, BEAT_16 }, { AB5, BEAT_16 },
    { BB5, BEAT_8 }, { AB5, BEAT_16 }, { GB5, BEAT_16 },
    { F5,  BEAT_8 }, { GB5, BEAT_8 },  { GB5, BEAT_8 },  { REST, BEAT_8 },

    SONG_END
};

// 範例 3：夾到娃娃中獎音效
static const Note_t SONG_WIN[] = {
    { C5, MS(120) }, { E5, MS(120) }, { G5, MS(120) }, { C6, MS(400) },
    SONG_END
};

// =========================================================
// 5. 蜂鳴器播放器核心 (狀態機 + 控制 API)
// =========================================================
static const Note_t * volatile current_song = NULL;
static volatile uint16_t note_idx   = 0;
static volatile uint16_t note_timer = 0;
static volatile bool     is_playing = false;
static volatile bool     is_looping = false;

static void Buzzer_SetPR2(uint8_t pr2) {
    if (pr2 == REST) {
        T2CONbits.TMR2ON = 0;   // 休止符：關閉 Timer2
        BUZZER_LAT = 0;         // 務必拉低 RC5，避免 NPN 電晶體持續導通發熱
    } else {
        PR2 = pr2;
        if (TMR2 >= pr2) {
            TMR2 = 0;           // 換音時若計數器超過新 PR2，歸零避免雜音
        }
        T2CONbits.TMR2ON = 1;   // 開啟 Timer2 開始發聲
    }
}

void Buzzer_Play(const Note_t *song, bool loop) {
    INTCONbits.TMR0IE = 0;

    if (song == NULL || song[0].len_10ms == 0) {
        is_playing = false;
        Buzzer_SetPR2(REST);
    } else {
        current_song = song;
        note_idx     = 0;
        is_looping   = loop;
        is_playing   = true;
        note_timer   = song[0].len_10ms;
        Buzzer_SetPR2(song[0].pr2);
    }

    INTCONbits.TMR0IE = 1;
}

void Buzzer_Stop(void) {
    INTCONbits.TMR0IE = 0;
    is_playing = false;
    Buzzer_SetPR2(REST);
    INTCONbits.TMR0IE = 1;
}

bool Buzzer_IsPlaying(void) {
    return is_playing;
}

static void Buzzer_Tick10ms(void) {
    if (!is_playing || current_song == NULL) return;

    if (note_timer > 0) {
        note_timer--;
        if (NOTE_GAP_10MS > 0 && note_timer == NOTE_GAP_10MS) {
            Buzzer_SetPR2(REST);
        }
    }

    if (note_timer == 0) {
        note_idx++;
        if (current_song[note_idx].len_10ms == 0) {
            if (is_looping) {
                note_idx = 0;
            } else {
                is_playing = false;
                Buzzer_SetPR2(REST);
                return;
            }
        }
        note_timer = current_song[note_idx].len_10ms;
        Buzzer_SetPR2(current_song[note_idx].pr2);
    }
}

// =========================================================
// 6. 硬體初始化與中斷服務常式 (ISR)
// =========================================================
void System_Init(void) {
    OSCCONbits.IRCF = 0b111;

    BUZZER_TRIS = 0;
    BUZZER_LAT  = 0;

    // Timer2: Prescaler = 1:16, Postscaler = 1:1
    T2CON = 0b00000010;
    TMR2  = 0;
    PR2   = 255;
    PIR1bits.TMR2IF = 0;
    PIE1bits.TMR2IE = 1;

    // Timer0: 16-bit, Prescaler = 1:8 (每 10ms 中斷)
    T0CON = 0b10000010;
    TMR0H = (uint8_t)(TMR0_RELOAD >> 8);
    TMR0L = (uint8_t)(TMR0_RELOAD & 0xFFU);
    INTCONbits.TMR0IF = 0;
    INTCONbits.TMR0IE = 1;

    INTCONbits.PEIE = 1;
    INTCONbits.GIE  = 1;
}

void __interrupt() ISR(void) {
    if (PIE1bits.TMR2IE && PIR1bits.TMR2IF) {
        PIR1bits.TMR2IF = 0;
        BUZZER_LAT ^= 1;
    }

    if (INTCONbits.TMR0IE && INTCONbits.TMR0IF) {
        INTCONbits.TMR0IF = 0;
        TMR0H = (uint8_t)(TMR0_RELOAD >> 8);
        TMR0L = (uint8_t)(TMR0_RELOAD & 0xFFU);

        Buzzer_Tick10ms();
    }
}

// =========================================================
// 7. 主程式
// =========================================================
void main(void) {
    System_Init();

    // 開機先播一次投幣音效
    

    // 循環播放 Tem Shop
    Buzzer_Play(SONG_BGM, true);

    while (1) {
        // 背景播放中
    }
}