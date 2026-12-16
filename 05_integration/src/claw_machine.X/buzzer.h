#ifndef BUZZER_H
#define BUZZER_H

#include <stdint.h>
#include <stdbool.h>

/*
 * 蜂鳴器背景播放器：RC5 → NPN 電晶體 → 無源蜂鳴器
 *   Timer2 中斷翻轉 RC5 產生音高，Timer0 的 10 ms 節拍數音長
 */
typedef struct {
    uint8_t  pr2;       // 音高（notes.h 的音名或 REST）
    uint16_t len_10ms;  // 音長（單位 10 ms，0 代表樂譜結束）
} Note_t;

#define SONG_END  { 0, 0 }

/* songs.c 裡的曲子 */
extern const Note_t SONG_COIN[];    // 投幣音效
extern const Note_t SONG_BGM[];     // 遊戲中背景音樂（Tem Shop）
extern const Note_t SONG_WIN[];     // 放娃娃時的音效
extern const Note_t SONG_IDLE[];    // 大廳待機音樂（Tem Shop 新版編曲）
extern const Note_t SONG_XMAS[];    // 聖誕節模式的背景音樂（Jingle Bells）

void buzzer_init(void);             // RC5 輸出、Timer2 設定
void buzzer_isr(void);              // 在唯一的 ISR 裡呼叫（Timer2）
void buzzer_tick(void);             // 在 ISR 裡每 10 ms 呼叫一次

void buzzer_play(const Note_t *song, bool loop);
void buzzer_stop(void);
bool buzzer_is_playing(void);
void buzzer_toggle_mute(void);      // M 鍵：每個畫面都能靜音 / 取消靜音

#endif
