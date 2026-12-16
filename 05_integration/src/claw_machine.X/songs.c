#include "notes.h"
#include "buzzer.h"

/*
 * 曲目（由「蜂鳴器_程式碼」搬過來，內容沒改）
 * 新增曲子：照格式寫一個陣列、最後放 SONG_END，再到 buzzer.h 加 extern
 */

// 投幣音效（短促上升雙音）
const Note_t SONG_COIN[] = {
    { B5, MS(80)  },
    { E6, MS(220) },
    SONG_END
};

// Tem Shop (Undertale) 右手單音旋律 (m.1 ~ m.12，含 m.5-8 反覆)
const Note_t SONG_BGM[] = {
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

// 放娃娃音效
const Note_t SONG_WIN[] = {
    { C5, MS(120) }, { E5, MS(120) }, { G5, MS(120) }, { C6, MS(400) },
    SONG_END
};

// Jingle Bells 副歌（聖誕節模式的背景音樂）
#define J_DQ  (BEAT_4 + BEAT_8)     // 附點四分
#define J_W   (BEAT_2 * 2)          // 全音符
const Note_t SONG_XMAS[] = {
    // Jin-gle bells, jin-gle bells, jin-gle all the way
    { E5, BEAT_4 }, { E5, BEAT_4 }, { E5, BEAT_2 },
    { E5, BEAT_4 }, { E5, BEAT_4 }, { E5, BEAT_2 },
    { E5, BEAT_4 }, { G5, BEAT_4 }, { C5, J_DQ },   { D5, BEAT_8 },
    { E5, J_W },
    // Oh what fun it is to ride in a one-horse o-pen sleigh, hey!
    { F5, BEAT_4 }, { F5, BEAT_4 }, { F5, J_DQ },   { F5, BEAT_8 },
    { F5, BEAT_4 }, { E5, BEAT_4 }, { E5, BEAT_4 }, { E5, BEAT_8 }, { E5, BEAT_8 },
    { E5, BEAT_4 }, { D5, BEAT_4 }, { D5, BEAT_4 }, { E5, BEAT_4 },
    { D5, BEAT_2 }, { G5, BEAT_2 },
    // Jin-gle bells, jin-gle bells, jin-gle all the way
    { E5, BEAT_4 }, { E5, BEAT_4 }, { E5, BEAT_2 },
    { E5, BEAT_4 }, { E5, BEAT_4 }, { E5, BEAT_2 },
    { E5, BEAT_4 }, { G5, BEAT_4 }, { C5, J_DQ },   { D5, BEAT_8 },
    { E5, J_W },
    // Oh what fun it is to ride in a one-horse o-pen sleigh
    { F5, BEAT_4 }, { F5, BEAT_4 }, { F5, J_DQ },   { F5, BEAT_8 },
    { F5, BEAT_4 }, { E5, BEAT_4 }, { E5, BEAT_4 }, { E5, BEAT_8 }, { E5, BEAT_8 },
    { G5, BEAT_4 }, { G5, BEAT_4 }, { F5, BEAT_4 }, { D5, BEAT_4 },
    { C5, J_W },
    { REST, BEAT_2 },
    SONG_END
};

// 大廳待機音樂：Tem Shop 新版編曲（由 樂譜範本.txt 搬過來，m.8 的 AB7 改成 AB6）
const Note_t SONG_IDLE[] = {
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
    { REST, BEAT_8 }, { EB6, BEAT_8 }, { REST, BEAT_16 }, { EB6, BEAT_8 },
    { REST, BEAT_16 }, { EB6, BEAT_8 }, { GB6, BEAT_16 }, { F6, BEAT_8 }, { EB6, BEAT_16 }, { DB6, BEAT_16 }, { EB6, BEAT_16 },
    // m.6
    { REST, BEAT_8 }, { BB5, BEAT_8 }, { REST, BEAT_16 }, { BB5, BEAT_8 },
    { REST, BEAT_16 }, { AB5, BEAT_8 }, { BB5, BEAT_16 },  { CB6, BEAT_8 },{ BB5, BEAT_16 }, { AB5, BEAT_8 },
    // m.7
    { REST, BEAT_8 }, { EB6, BEAT_8 }, { REST, BEAT_16 }, { EB6, BEAT_8 },
    { REST, BEAT_16 }, { EB6, BEAT_8 }, { GB6, BEAT_16 }, { F6, BEAT_8 }, { EB6, BEAT_16 }, { DB6, BEAT_16 },{ EB6, BEAT_16 },
    // m.8
    { REST, BEAT_8 }, { F6,  BEAT_8 }, { REST, BEAT_16 }, { DB6, BEAT_8 },
    { REST, BEAT_16 }, { F6,  BEAT_8 }, { AB6, BEAT_16 },  { GB6, BEAT_8 }, { REST, BEAT_16 }, { F6,  BEAT_8 }, 

    // --- m.5 ~ m.8 (原八度，第 2 次反覆 |: ... :|) ---
    { REST, BEAT_8 }, { EB6, BEAT_8 }, { REST, BEAT_16 }, { EB6, BEAT_8 },
    { REST, BEAT_16 }, { EB6, BEAT_8 }, { GB6, BEAT_16 }, { F6, BEAT_8 }, { EB6, BEAT_16 }, { DB6, BEAT_16 }, { EB6, BEAT_16 },
    // m.6
    { REST, BEAT_8 }, { BB5, BEAT_8 }, { REST, BEAT_16 }, { BB5, BEAT_8 },
    { REST, BEAT_16 }, { AB5, BEAT_8 }, { BB5, BEAT_16 },  { CB6, BEAT_8 },{ BB5, BEAT_16 }, { AB5, BEAT_8 },
    // m.7
    { REST, BEAT_8 }, { EB6, BEAT_8 }, { REST, BEAT_16 }, { EB6, BEAT_8 },
    { REST, BEAT_16 }, { EB6, BEAT_8 }, { GB6, BEAT_16 }, { F6, BEAT_8 }, { EB6, BEAT_16 }, { DB6, BEAT_16 },{ EB6, BEAT_16 },
    // m.8
    { REST, BEAT_8 }, { F6,  BEAT_8 }, { REST, BEAT_16 }, { DB6, BEAT_8 },
    { REST, BEAT_16 }, { F6,  BEAT_8 }, { AB6, BEAT_16 },  { GB6, BEAT_8 }, { REST, BEAT_16 }, { F6,  BEAT_8 }, 

    // --- m.9 (8va，dim.) ---
    { REST, BEAT_8 }, { DB6, BEAT_8 }, { REST, BEAT_16 }, { BB5, BEAT_8 },
    { REST, BEAT_16 }, { GB5, BEAT_8 }, { AB5, BEAT_16 }, { GB5, BEAT_8 }, { DB5, BEAT_16 }, { EB5, BEAT_16 },{ GB5, BEAT_16 },

    // --- m.10 (8va) ---
    { REST, BEAT_8 }, { EB5,  BEAT_8 }, { REST, BEAT_16 }, { GB5, BEAT_8 },
    { REST, BEAT_16 }, { F5,  BEAT_8 }, { GB5, BEAT_16 }, { AB5, BEAT_8 }, { REST, BEAT_16 },{ REST, BEAT_8 },

    // --- m.11 (8va) ---
    { REST, BEAT_8 }, { DB6, BEAT_8 }, { REST, BEAT_16 }, { BB5, BEAT_8 },
    { REST, BEAT_16 }, { GB5, BEAT_8 }, { AB5, BEAT_16 }, { GB5, BEAT_8 }, { DB5, BEAT_16 }, { EB5, BEAT_16 },{ GB5, BEAT_16 },

    // --- m.12 (8va，結束) ---
    { CB6, BEAT_16 }, { BB5, BEAT_16 }, { AB5, BEAT_16 }, { REST, BEAT_16 },
    { AB5, BEAT_8 }, { GB5, BEAT_16 }, { F5, BEAT_16 }, { REST, BEAT_16 },
    { EB5,  BEAT_8 }, { GB5, BEAT_8 },  { GB5, BEAT_8 },  { REST, BEAT_8 },

    SONG_END
};
