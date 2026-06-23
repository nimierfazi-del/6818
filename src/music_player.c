#include "music_player.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <pthread.h>
#include <string.h>
#include <sys/ioctl.h>
#include <linux/input.h>
#include "dir.h"
#include "lcd.h"
#include "ts.h"

extern int touch_fd;

// 你的全局变量
static int fd_fifo = -1;
static int current_music = -1;
static pthread_t music_thread;
static int exit_flag = 0;

// 你的歌曲列表
static char *music_list[] = {
    "./kunman.mp3",
    "./GG.mp3"
};

// 发送命令到 mplayer
static void Send_Cmd(char *cmd)
{
    if (fd_fifo < 0) return;
    write(fd_fifo, cmd, strlen(cmd));
    fsync(fd_fifo);
    usleep(50000);
}

// 音乐播放线程（你的稳定版）
void *music_play_thread(void *arg)
{
    pthread_detach(pthread_self());

    system("killall -9 mplayer");
    if (access("/fifo", F_OK))
        mkfifo("/fifo", 0777);

    fd_fifo = open("/fifo", O_RDWR);
    if (fd_fifo < 0) {
        perror("open fifo failed");
        return NULL;
    }

    system("mplayer -slave -really-quiet -input file=/fifo -vo null -ao oss ./kunman.mp3 &");
    usleep(800000);

    while (!exit_flag) {
        sleep(1);
    }

    system("killall -9 mplayer");
    close(fd_fifo);
    return NULL;
}

// 初始化界面（你的背景图）
void InitMusicPlayer(void)
{
    lcd_draw_jpg(0, 0, 800, 480, MUSIC_BG_PIC);
}

// 播放音乐
void PlayMusic(void)
{
    // 默认播放第0首
    if (current_music < 0) current_music = 0;

    Send_Cmd("stop\n");
    usleep(200000);

    char cmd[256];
    sprintf(cmd, "loadfile %s\n", music_list[current_music]);
    Send_Cmd(cmd);
    printf("开始播放: %s\n", music_list[current_music]);
}

// 暂停/继续
void PauseMusic(void)
{
    Send_Cmd("pause\n");
    printf("暂停/继续\n");
}

// 停止音乐
void StopMusic(void)
{
    Send_Cmd("stop\n");
    printf("音乐已停止\n");
}

// 以下两个函数保留接口，但内部为空（你不需要）
void PrevMusic(void) {}
void NextMusic(void) {}

// 按钮点击判断
int CheckButtonClick(int x, int y, int btn_x, int btn_y, int btn_w, int btn_h)
{
    return (x >= btn_x && x <= btn_x + btn_w &&
            y >= btn_y && y <= btn_y + btn_h);
}

// 主运行逻辑（你的触摸逻辑）
int MusicPlayerRun(void)
{
    struct input_event ev;
    int ev_x = 0, ev_y = 0;
    int x, y;

    exit_flag = 0;

    // 启动线程
    pthread_create(&music_thread, NULL, music_play_thread, NULL);
    usleep(1000000);

    // 默认播放
    PlayMusic();

    while (1) {
        read(touch_fd, &ev, sizeof(ev));

        if (ev.type == EV_ABS) {
            if (ev.code == ABS_X) ev_x = ev.value;
            if (ev.code == ABS_Y) ev_y = ev.value;
        }

        // 手指抬起
        if (ev.type == EV_KEY && ev.code == BTN_TOUCH && ev.value == 0) {
            x = ev_x * 800 / 1024;
            y = ev_y * 480 / 600;

            // 歌曲 1
            if (x >= 568 && x <= 790 && y >= 11 && y <= 92) {
                usleep(200000);
                current_music = 0;
                PlayMusic();
            }
            // 歌曲 2
            else if (x >= 565 && x <= 786 && y >= 108 && y <= 190) {
                usleep(200000);
                current_music = 1;
                PlayMusic();
            }
            // 暂停/播放
            else if (x >= 236 && x <= 308 && y >= 375 && y <= 442) {
                usleep(200000);
                PauseMusic();
            }
            // 快退
            else if (x >= 117 && x <= 216 && y >= 390 && y <= 424) {
                usleep(200000);
                Send_Cmd("seek -10\n");
            }
            // 快进
            else if (x >= 326 && x <= 367 && y >= 390 && y <= 422) {
                usleep(200000);
                Send_Cmd("seek +10\n");
            }
            // 音量 +
            else if (x >= 395 && x <= 438 && y >= 390 && y <= 424) {
                usleep(200000);
                Send_Cmd("volume +10\n");
            }
            // 音量 -
            else if (x >= 102 && x <= 148 && y >= 391 && y <= 427) {
                usleep(200000);
                Send_Cmd("volume -10\n");
            }
            // 退出
            else if (x >= 470 && x <= 504 && y >= 391 && y <= 424) {
                usleep(200000);
                exit_flag = 1;
                StopMusic();
                pthread_cancel(music_thread);
                break;
            }
        }
        usleep(10000);
    }

    exit_flag = 1;
    pthread_join(music_thread, NULL);
    return 0;
}