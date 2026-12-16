#ifndef CLAW_H
#define CLAW_H

/*
 * Z 軸（360 度伺服，用時間控制上下）+ 爪子開合（一般伺服）
 * 所有動作都在 Timer0 的 10 ms 節拍裡一步一步做，不會卡住主迴圈
 */
void claw_init(void);           // 伺服初始化：Z 停止、爪子合起來後放鬆
void claw_tick(void);           // 在 ISR 裡每 10 ms 呼叫一次

void claw_grab(void);           // 自動夾取：張開 → 下降 → 合起 → 上升
void claw_drop(void);           // 放娃娃：張開 → 合起
unsigned char claw_busy(void);  // 1 = 夾取 / 放開流程還沒做完

/* 測試 / 校正用（大廳按鍵） */
void claw_z_manual(signed char dir);   // +1 上升、-1 下降；長按連續動，放開 0.5 秒後停
void claw_open(void);
void claw_close(void);

#endif
