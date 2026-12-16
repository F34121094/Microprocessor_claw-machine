#ifndef SNOW_H
#define SNOW_H

/*
 * 聖誕節模式的下雪動畫（UART 終端機）
 *   雪下在大廳框的右邊：第 SNOW_COL0 ~ SNOW_COL0+SNOW_COLS-1 欄、第 1 ~ SNOW_ROWS 列
 *   近的雪 '*' 掉得快、遠的雪 '.' 掉得慢，會稍微左右飄
 */
#define SNOW_STEP  25       // 幾個 10 ms 動一次（25 = 0.25 秒）

void snow_start(void);      // 畫地面、把雪花撒在隨機位置（大廳重畫後呼叫）
void snow_tick(void);       // 每 SNOW_STEP 呼叫一次：雪花往下掉一格

#endif
