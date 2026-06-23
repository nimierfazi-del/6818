#include "camera.h"
#include "lcd.h"
#include "ts.h"
#include "yuyv.h"
#include <pthread.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <time.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>

// 全局标志位
int camera_flag = 0;    // 0=关闭 1=预览 2=拍照 3=录像
int shot_mode = 0;      // 0=相机模式  1=视频模式
int pic_cnt = 0;
int is_recording = 0;

// 摄像头预览线程
void *camera_thread(void *arg)
{
    struct jpg_data video_buf;
    linux_v4l2_yuyv_init("/dev/video7");
    linux_v4l2_start_yuyv_capturing();

    char path[256];

    // 设置线程取消状态和类型
    pthread_setcancelstate(PTHREAD_CANCEL_ENABLE, NULL);
    pthread_setcanceltype(PTHREAD_CANCEL_DEFERRED, NULL);

    while (1)
    {
        // 检查取消点
        pthread_testcancel();
        
        linux_v4l2_get_yuyv_data(&video_buf);
        lcd_draw_camera(0, 0, 616, 480, video_buf.jpg_data, video_buf.jpg_size);

        // 拍照
        if (camera_flag == 2)
        {
            time_t t = time(NULL);
            struct tm *lt = localtime(&t);
            sprintf(path, "./shot/%04d%02d%02d_%02d%02d%02d.jpg",
                lt->tm_year+1900, lt->tm_mon+1, lt->tm_mday,
                lt->tm_hour, lt->tm_min, lt->tm_sec);

            int fd = open(path, O_RDWR | O_CREAT | O_TRUNC, 0666);
            if (fd >= 0)
            {
                write(fd, video_buf.jpg_data, video_buf.jpg_size);
                close(fd);
                lcd_draw_jpg(688, 394, 61, 60, path);
            }
            camera_flag = 1;
            printf("Photo captured\n");
        }

        // 录像帧保存
        if (camera_flag == 3)
        {
            sprintf(path, "./shot_cache/%03d.jpg", pic_cnt++);
            int fd = open(path, O_RDWR | O_CREAT | O_TRUNC, 0666);
            if (fd >= 0)
            {
                write(fd, video_buf.jpg_data, video_buf.jpg_size);
                close(fd);
            }
        }
    }

    return NULL;
}

// 唯一保留的函数名：camera_Run()
// 内部 = 你的完整摄像头逻辑
void camera_Run()
{
    lcd_open();
    lcd_clear();

    system("mkdir -p ./shot");
    system("mkdir -p ./shot_cache");

    // 默认：相机模式
    shot_mode = 0;
    camera_flag = 1;
    lcd_draw_jpg(0, 0, 800, 480, "./shot_page.jpg");

    pthread_t tid;
    pthread_create(&tid, NULL, camera_thread, NULL);

    int x, y;

    while (1)
    {
        get_xy(&x, &y);

        // 选择相机：拍照模式
        if (x >= 624 && x <= 656 && y >= 248 && y <= 316)
        {
            usleep(200000);
            shot_mode = 0;
            is_recording = 0;
            camera_flag = 1;
            lcd_draw_jpg(0, 0, 800, 480, "./shot_page.jpg");
            printf("Switched to: CAMERA MODE\n");
        }

        // 选择视频：录像模式
        else if (x >= 623 && x <= 656 && y >= 167 && y <= 241)
        {
            usleep(200000);
            shot_mode = 1;
            is_recording = 0;
            camera_flag = 1;
            lcd_draw_jpg(0, 0, 800, 480, "./shot_page2.jpg");
            printf("Switched to: VIDEO MODE\n");
        }

        // 拍照/录像 共用按键
        else if (x >= 674 && x <= 767 && y >= 195 && y <= 289)
        {
            usleep(200000);

            // 相机模式 → 拍照
            if (shot_mode == 0)
            {
                camera_flag = 2;
            }
            // 视频模式 → 录像/停止
            else if (shot_mode == 1)
            {
                if (!is_recording)
                {
                    is_recording = 1;
                    camera_flag = 3;
                    pic_cnt = 0;
                    // system("rm -rf ./shot_cache/*");
                    printf("Recording started\n");
                }
                else
                {
                    is_recording = 0;
                    camera_flag = 1;
                    system("ffmpeg -f image2 -i ./shot_cache/%03d.jpg -r 25 ./shot/video.avi");
                    printf("Recording stopped. Video saved.\n");
                }
            }
        }

        // 退出
        else if (x >= 688 && x <= 762 && y >= 26 && y <= 89)
        {
            usleep(200000);
            camera_flag = 0;
            pthread_cancel(tid);
            // 等待线程结束，确保资源被释放
            pthread_join(tid, NULL);
            // 清理资源
            linux_v4l2_yuyv_quit();
            printf("Exit\n");
            break;
        }
    }
}