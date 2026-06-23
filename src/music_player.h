#ifndef __MUSIC_PLAYER_H
#define __MUSIC_PLAYER_H

// 状态（保留格式）
#define MUSIC_STOPPED   0
#define MUSIC_PLAYING   1
#define MUSIC_PAUSED    2

// 你的背景图
#define MUSIC_BG_PIC    "./music_page.jpg"

// 按钮坐标（你的）
#define BTN_PREV_X      117
#define BTN_PREV_Y      390
#define BTN_PREV_W      99
#define BTN_PREV_H      34

#define BTN_PLAY_X      236
#define BTN_PLAY_Y      375
#define BTN_PLAY_W      72
#define BTN_PLAY_H      67

#define BTN_NEXT_X      326
#define BTN_NEXT_Y      390
#define BTN_NEXT_W      41
#define BTN_NEXT_H      32

#define BTN_EXIT_X      470
#define BTN_EXIT_Y      391
#define BTN_EXIT_W      34
#define BTN_EXIT_H      33

// 函数名和同学完全一致
void InitMusicPlayer(void);
void PlayMusic(void);
void PauseMusic(void);
void StopMusic(void);
void PrevMusic(void);
void NextMusic(void);
int MusicPlayerRun(void);

#endif