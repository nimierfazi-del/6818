#include "menu.h"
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

//选择模式函数
int Select_Mode(const char *pathname1)
{
    //打印游戏封面
    // Show_pictures(0, 0, "wuziqi_1.bmp");
    lcd_draw_jpg(0, 0, 800, 480, "./wuziqi_start.jpg");

    //调用Game_interface函数，当点击玩家对战返回1，退出游戏返回0
    return Game_interface();
}