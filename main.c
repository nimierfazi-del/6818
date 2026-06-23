#include <stdio.h>
#include "./src/picture.h"
#include "./src/lcd.h"
#include "./src/touch.h"
#include "./src/music.h"
#include "./src/login.h"
#include "./src/paint.h"
#include "./src/camera.h"
#include "./src/play_video.h"
#include "./src/intelligent_voice.h"
#include "./src/music_player.h"
#include "./src/gobang.h"
#include "./src/DCMI.h"
#include "./inc/font.h"
#include "./src/note.h"
#include "./src/play_video.h"
#include "./src/file_manager.h"

#define Open_video 1
//gcc *.c 
int App_ID=0;

void App_Run()
{   
    while (1)
    {
        App_ID = desktop_touch();
        
        switch (App_ID)
        {
            case PhotoAlbum:/* 电子音乐相册 */
                eMusic_albums();
                show_bmp("Desktop_bmp.bmp",0,0,1);
                break;
            case Monitor:/* 监控 */
                camera_Run();
                show_bmp("Desktop_bmp.bmp",0,0,1);
                break;
            case DrawingBoard:/* 画板 */
                InitCanve();
                PaintRun();
                show_bmp("Desktop_bmp.bmp",0,0,1);
                break;
            case Vdieo:/* 视频 */
                InitVideo();
                VideoRun();
                show_bmp("Desktop_bmp.bmp",0,0,1);
                break;
            case intelligent_voice:/* 语音通讯 */
                Voice_ClientRun("192.168.1.240","8888");
                show_bmp("Desktop_bmp.bmp",0,0,1);
                break;
            case MusicPlayer :     /*音乐播放器*/
                InitMusicPlayer();
                MusicPlayerRun();
                show_bmp("Desktop_bmp.bmp",0,0,1);
                break;
            case Gobang: /*五子棋*/
                GobangRun();
                show_bmp("Desktop_bmp.bmp",0,0,1);
                break;
            case DCMI:
                photo_run();
                show_bmp("Desktop_bmp.bmp",0,0,1);
                break;
            case Note:
                note_app();
                show_bmp("Desktop_bmp.bmp",0,0,1);
                break;
            case FileManager:
                file_manager_app();
                show_bmp("Desktop_bmp.bmp",0,0,1);
                break;
            default:
                
                break;
        }
    }
}

void login_run()
{
    while(1)
    {
        TouchPoint touch_pos=Get_TouchPosition();//获取触摸位置
        int result = show_hua(touch_pos.x*800/1024);
        if (result == 1)
        {
            printf("解锁完成,请你在显示屏处输入正确的密码\n");
            break;
        }
    }
    
}

void password_run()
{
    while (1)
    {
        if(unlock_passward())  //密码输入界面****
        {
            printf("密码正确,可以开始使用APP了\n");
            break;
        }
    }
}

int Font_Init_()
{
    if(Init_Font() != 0) {
        printf("Font init failed\n");
        lcd_close();
        Close_Touchfd();
        return -1;
    }
    else
    {printf("Font init success\n");}
}

// 播放开机动画
void play_boot_animation()
{
    // 预留视频选择功能，默认播放 boot_animation.mp4
    // 后续可以通过配置文件或用户选择来更改视频
    char *boot_video = "boot_animation.mp4";
    printf("正在播放开机动画: %s\n", boot_video);
    
    // 调用视频播放功能
    // 这里使用系统命令播放视频，实际项目中可以使用更复杂的播放方式
    char command[100];
    snprintf(command, sizeof(command), "mplayer -fs %s", boot_video);
    system(command);
}

int main()
{
    lcd_open();//lcd 初始化
    touch_evntInit();//触摸事件初始化
    if(Open_video)
    {
        play_boot_animation(); // 开机动画
    }
    Font_Init_(); // 字体库初始化
    TouchPoint point;
    show_bmp("lockx.bmp",0,0,1);//背景图片居中显示解锁前的界面
    login_run();
    password_run();
    while(1)
    {
        show_bmp("Desktop_bmp.bmp",0,0,1);
        App_Run();
    }
    lcd_close();
    Close_Touchfd();
    return 0;
}