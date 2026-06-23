#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <string.h>
#include <dirent.h>
#include "lcd.h"
#include "ts.h"
#include "DCMI.h"

extern int App_ID;

#define MAX_PHOTOS      1024
#define ROWS            3
#define COLS            4
#define PER_PAGE        (ROWS * COLS)

// 触摸操作类型定义
#define TOUCH_UP        2
#define TOUCH_DOWN      1
#define TOUCH_RIGHT     3
#define TOUCH_LEFT      4
#define TOUCH_CLICK     5

// 文件类型
#define TYPE_IMG        0   // 图片
#define TYPE_VIDEO      1   // 视频

// 媒体文件结构体
typedef struct {
    char path[256];
    int type; // 0=图片 1=视频
} MediaFile;

static MediaFile media_list[MAX_PHOTOS];
static int total_files = 0;
static int current_page = 0;
static int in_fullscreen = 0;
static int last_page = 0;
static int current_file_idx = -1;

/**
 * @brief  扫描 ./shot 目录下的 jpg 和 avi 文件
 * @return 无
 */
void scan_media_files(void)
{
    DIR *dir = opendir("./shot");
    struct dirent *entry;
    total_files = 0;

    if (!dir) {
        mkdir("./shot", 0777);
        return;
    }

    while ((entry = readdir(dir)) != NULL) {
        if (strstr(entry->d_name, ".jpg")) {
            snprintf(media_list[total_files].path, 256, "./shot/%s", entry->d_name);
            media_list[total_files].type = TYPE_IMG;
            total_files++;
        } else if (strstr(entry->d_name, ".avi")) {
            snprintf(media_list[total_files].path, 256, "./shot/%s", entry->d_name);
            media_list[total_files].type = TYPE_VIDEO;
            total_files++;
        }
    }
    closedir(dir);
}

/**
 * @brief  显示一页缩略图
 * @param  page: 页码
 * @return 无
 */
void show_media_page(int page)
{
    lcd_draw_jpg(0, 0, 800, 480, "./DCMI_bg.jpg");

    int start = page * PER_PAGE;
    int tw = 180;
    int th = 130;
    int pad_x = (800 - COLS * tw) / (COLS + 1);
    int pad_y = (480 - ROWS * th) / (ROWS + 1);

    for (int i = 0; i < PER_PAGE; i++) {
        int idx = start + i;
        if (idx >= total_files) break;

        int row = i / COLS;
        int col = i % COLS;
        int x = pad_x + col * (tw + pad_x);
        int y = pad_y + row * (th + pad_y);

        if (media_list[idx].type == TYPE_IMG) {
            lcd_draw_jpg(x, y, tw, th, media_list[idx].path);
        } else {
            lcd_draw_jpg(x, y, tw, th, "./empty_video.jpg");
        }
    }
}

/**
 * @brief  播放 AVI 视频
 * @param  path: 视频路径
 * @return 无
 */
void play_video(const char *path)
{
    char cmd[256];
    printf("[PHOTO] Start video: %s\n", path);

    sprintf(cmd, "mplayer -zoom -x 800 -y 480 -fs %s &", path);
    system(cmd);
}

/**
 * @brief  停止所有视频播放
 * @return 无
 */
void stop_all_video(void)
{
    system("killall -9 mplayer > /dev/null 2>&1");
    usleep(300000);
}

/**
 * @brief  显示当前媒体文件（自动判断图片/视频）
 * @param  idx: 文件索引
 * @return 无
 */
void show_media(int idx)
{
    if (idx < 0 || idx >= total_files) return;

    stop_all_video();

    if (media_list[idx].type == TYPE_IMG) {
        lcd_clear();
        lcd_draw_jpg(0, 0, 800, 480, media_list[idx].path);
    } else {
        play_video(media_list[idx].path);
    }
}

/**
 * @brief  删除文件
 * @param  idx: 文件索引
 * @return 无
 */
void delete_media_file(int idx)
{
    if (idx < 0 || idx >= total_files) return;

    stop_all_video();
    remove(media_list[idx].path);
    scan_media_files();

    int total_pages = (total_files + PER_PAGE - 1) / PER_PAGE;
    if (current_page >= total_pages && current_page > 0)
        current_page--;
}

/**
 * @brief  获取点击的文件索引
 * @param  x, y: 触摸坐标
 * @return 文件索引
 */
int get_clicked_file_index(int x, int y)
{
    int tw = 180, th = 130;
    int pad_x = (800 - COLS * tw) / (COLS + 1);
    int pad_y = (480 - ROWS * th) / (ROWS + 1);

    for (int i = 0; i < PER_PAGE; i++) {
        int row = i / COLS;
        int col = i % COLS;
        int cx = pad_x + col * (tw + pad_x);
        int cy = pad_y + row * (th + pad_y);

        if (x >= cx && x <= cx + tw && y >= cy && y <= cy + th) {
            int idx = current_page * PER_PAGE + i;
            if (idx < total_files) return idx;
        }
    }
    return -1;
}

/**
 * @brief  多媒体相册主运行函数
 * @return 无
 */
void photo_run(void)
{
    scan_media_files();
    show_media_page(current_page);

    int x, y;

    while (1) {
        int cmd = get_xy(&x, &y);

        switch (cmd) {
            case TOUCH_UP:    printf("[PHOTO] Touch event: UP\n");    break;
            case TOUCH_DOWN:  printf("[PHOTO] Touch event: DOWN\n");  break;
            case TOUCH_LEFT:  printf("[PHOTO] Touch event: LEFT\n");  break;
            case TOUCH_RIGHT: printf("[PHOTO] Touch event: RIGHT\n"); break;
            case TOUCH_CLICK: printf("[PHOTO] Touch event: CLICK\n"); break;
        }

        if (!in_fullscreen) {
            if (cmd == TOUCH_UP) {
                printf("[PHOTO] Exit photo viewer\n");
                break;
            } else if (cmd == TOUCH_LEFT) {
                if ((current_page + 1) * PER_PAGE < total_files)
                    current_page++;
                show_media_page(current_page);
            } else if (cmd == TOUCH_RIGHT) {
                if (current_page > 0) current_page--;
                show_media_page(current_page);
            } else if (cmd == TOUCH_CLICK) {
                current_file_idx = get_clicked_file_index(x, y);
                if (current_file_idx >= 0) {
                    in_fullscreen = 1;
                    last_page = current_page;
                    show_media(current_file_idx);
                }
            }
        } else {
            // ====================== 全屏模式：统一滑动逻辑 ======================
            if (cmd == TOUCH_UP) {
                stop_all_video();
                in_fullscreen = 0;
                current_page = last_page;
                show_media_page(current_page);
                App_ID = 0;
                printf("[PHOTO] Exit fullscreen\n");
            }
            else if (cmd == TOUCH_DOWN) {
                delete_media_file(current_file_idx);
                in_fullscreen = 0;
                current_page = last_page;
                show_media_page(current_page);
                printf("[PHOTO] File deleted\n");
            }
            else if (cmd == TOUCH_LEFT) {
                // 下一个
                if (current_file_idx < total_files - 1) {
                    current_file_idx++;
                    show_media(current_file_idx);
                    printf("[PHOTO] Switch to next media\n");
                }
            }
            else if (cmd == TOUCH_RIGHT) {
                // 上一个
                if (current_file_idx > 0) {
                    current_file_idx--;
                    show_media(current_file_idx);
                    printf("[PHOTO] Switch to prev media\n");
                }
            }
        }
        usleep(10000);
    }

    stop_all_video();
}