#include <xc.h>
#include <stddef.h>
#include "board.h"
#include "notes.h"
#include "buzzer.h"
#include "settings.h"

/*
 * 由「蜂鳴器_程式碼」搬過來，播放邏輯不變：
 *   - Timer0 改成用 main 的 10 ms 節拍（buzzer_tick），不再自己設定 Timer0
 *   - Buzzer_Play / Stop 等改成小寫命名，跟其他模組一致
 */
#define BUZZER_TRIS     TRISCbits.TRISC5
#define BUZZER_LAT      LATCbits.LATC5
#define NOTE_GAP_10MS   2         // 每個音結尾留 20 ms 靜音，連續同音才聽得出來

static const Note_t * volatile current_song = NULL;
static volatile uint16_t note_idx   = 0;
static volatile uint16_t note_timer = 0;
static volatile bool     is_playing = false;
static volatile bool     is_looping = false;
static volatile bool     is_muted   = false;   // M 鍵靜音：曲子照走，只是不出聲

static void set_pr2(uint8_t pr2) {
    if (pr2 == REST || is_muted) {
        T2CONbits.TMR2ON = 0;       // 休止符：關閉 Timer2
        BUZZER_LAT = 0;             // 拉低 RC5，避免 NPN 電晶體一直導通發熱
    } else {
        PR2 = pr2;
        if (TMR2 >= pr2) TMR2 = 0;  // 換音時計數器超過新 PR2 就歸零，避免雜音
        T2CONbits.TMR2ON = 1;
    }
}

void buzzer_init(void) {
    BUZZER_TRIS = 0;
    BUZZER_LAT  = 0;

    T2CON = 0b00000010;             // 預除 1:16、後除 1:1、先不啟動
    TMR2  = 0;
    PR2   = 255;
    PIR1bits.TMR2IF = 0;
    PIE1bits.TMR2IE = 1;
}

void buzzer_isr(void) {
    if (PIE1bits.TMR2IE && PIR1bits.TMR2IF) {
        PIR1bits.TMR2IF = 0;
        BUZZER_LAT ^= 1;
    }
}

void buzzer_play(const Note_t *song, bool loop) {
    if (!cfg_sound) song = NULL;    // 管理者頁面把音效關掉了
    INTCONbits.TMR0IE = 0;
    if (song == NULL || song[0].len_10ms == 0) {
        is_playing = false;
        set_pr2(REST);
    } else {
        current_song = song;
        note_idx     = 0;
        is_looping   = loop;
        is_playing   = true;
        note_timer   = song[0].len_10ms;
        set_pr2(song[0].pr2);
    }
    INTCONbits.TMR0IE = 1;
}

void buzzer_stop(void) {
    INTCONbits.TMR0IE = 0;
    is_playing = false;
    set_pr2(REST);
    INTCONbits.TMR0IE = 1;
}

/* M 鍵：靜音 / 取消靜音。取消時從目前播到的地方接著出聲 */
void buzzer_toggle_mute(void) {
    INTCONbits.TMR0IE = 0;
    is_muted = !is_muted;
    if (is_muted || !is_playing || current_song == NULL) {
        set_pr2(REST);
    } else if (note_timer > NOTE_GAP_10MS) {      // 音尾的空隙本來就是安靜的
        set_pr2(current_song[note_idx].pr2);
    }
    INTCONbits.TMR0IE = 1;
}

bool buzzer_is_playing(void) {
    return is_playing;
}

void buzzer_tick(void) {
    if (!is_playing || current_song == NULL) return;

    if (note_timer > 0) {
        note_timer--;
        if (NOTE_GAP_10MS > 0 && note_timer == NOTE_GAP_10MS) set_pr2(REST);
    }

    if (note_timer == 0) {
        note_idx++;
        if (current_song[note_idx].len_10ms == 0) {
            if (is_looping) {
                note_idx = 0;
            } else {
                is_playing = false;
                set_pr2(REST);
                return;
            }
        }
        note_timer = current_song[note_idx].len_10ms;
        set_pr2(current_song[note_idx].pr2);
    }
}
